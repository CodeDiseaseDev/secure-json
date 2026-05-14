#include <array>
#include <cinttypes>
#include <ostream>
#include <cstdio>
#include <iostream>
#include <iostream>
#include <filesystem>
#include <fstream>

#include <sjson/parser.hpp>
#include <sjson/lexer.hpp>

#include "sjson/arena.hpp"
#include "sjson/arena_vector.hpp"
#include "sjson/json_document.hpp"
#include "sjson/json_member.hpp"
#include "sjson/json_value.hpp"
#include "sjson/parse_error.hpp"

namespace fs = std::filesystem;

void print_indent(int depth) {
  for (int i = 0; i < depth; ++i) {
    std::cout << "  ";
  }
}


void print_recursion(const sjson::json_value* value, int depth = 0) {
  if (value == nullptr) {
    print_indent(depth);
    std::cout << "<null value pointer>\n";
    return;
  }

  switch (value->type) {
    case sjson::json_type::object: {
      std::cout << "{\n";

      for (std::uint32_t i = 0; i < value->object_value.count; ++i) {
        const auto& member = value->object_value.members[i];

        print_indent(depth + 1);
        std::cout << member.key.raw_unquoted() << ": ";

        print_recursion(&member.value, depth + 1);
      }

      print_indent(depth);
      std::cout << "}\n";
      break;
    }

    case sjson::json_type::array: {
      std::cout << "[\n";

      for (std::uint32_t i = 0; i < value->array_value.count; ++i) {
        print_indent(depth + 1);
        std::cout << "- ";

        print_recursion(&value->array_value.values[i], depth + 1);
      }

      print_indent(depth);
      std::cout << "]\n";
      break;
    }

    case sjson::json_type::null:
      std::cout << "null\n";
      break;

    case sjson::json_type::boolean:
      std::cout << (value->bool_value ? "true" : "false") << "\n";
      break;

    case sjson::json_type::number: {
      const auto kind = value->number_value.kind();
      double number_value = 0.0;

      switch (kind) {
        case sjson::number_kind::decimal:
        case sjson::number_kind::exponent: {
          auto result_double = value->number_value.as_double();
          if (result_double.success) number_value = result_double.value;
          else number_value = -1;
          break;
        }
        case sjson::number_kind::integer: {
          auto result_i64 = value->number_value.as_i64();
          if (result_i64.success) number_value = static_cast<double>(result_i64.value);
          else number_value = -1;
          break;
        }

        default:
          number_value = -1;
          break;
      }

      std::cout << number_value << "\n";
      break;
    }

    case sjson::json_type::string: {
      std::cout << '"' << value->string_value.raw_unquoted() << '"' << "\n";
      break;
    }

    default:
      std::cout << "<unknown>\n";
      break;
  }
}



sjson::parser_result parse_file(
  const std::string_view str,
  sjson::parse_options options,
  sjson::arena& memory) {


    sjson::parser parser_(str, options, memory);
    sjson::json_document document;
    sjson::parser_result result = parser_.parse(document);



    (void)document;

    return result;
}

struct test_file {
  std::string filename;
  std::string contents;
  char expectation = '?';
};

enum class expectation_result {
  pass,
  fail,
  skipped
};

expectation_result check_result(const test_file& test,
                                const sjson::parser_result& parsed) {
  if (test.expectation == 'i') {
    return expectation_result::skipped;
  }

  const bool expected_to_parse = test.expectation == 'y';

  return parsed.success == expected_to_parse
    ? expectation_result::pass
    : expectation_result::fail;
}

int main() {
  sjson::parse_options options{
    .limits = {
      .max_depth = 512,
      .max_object_members = 64,
      .max_array_items = 128,
      .max_string_bytes = 4096,
      .max_number_bytes = 1024,
    },
    .lexer = {
      .max_string_bytes = 4096,
      .max_number_bytes = 1024,
      .allow_raw_utf8 = true,
      .allow_utf8_bom = true,
    },
    .reject_duplicate_keys = false
  };



  size_t test_index = 0;
  size_t tests_passed = 0;
  size_t i_skipped = 0;

  std::array<std::byte, 1024 * 1024 * 4> buffer{};

  for (const auto& entry : fs::directory_iterator(
    "/home/code/CLionProjects/secure-json/test_json_files/")) {
    if (std::ifstream file(entry.path(), std::ios::binary); file.is_open()) {
      std::string str = std::string(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
      );

      ++test_index;

      buffer.fill(static_cast<std::byte>(0));
      sjson::arena memory(buffer.data(), buffer.size());

      sjson::parser_result parsed =
        parse_file(str, options, memory);

      const std::string filename = entry.path().filename().string();

      const char test_expectation = filename[0];
      const bool expected_to_parse = !filename.empty() && test_expectation != 'n';
      const bool is_implementation_defined = test_expectation == 'i';

      if (parsed.success == expected_to_parse) {
        ++tests_passed;
        continue;
      }

      if (is_implementation_defined) {
        std::cout << "optional test: " << filename << ", failed. (skip)\n";
        ++i_skipped;
        continue;
      }

      if (parsed.success) {
        std::cout << std::endl << filename << ": parsed when it shouldn't've\n";
      } else {
        std::cout << std::endl << filename << ": didn't parse when it should've\n";
        sjson::print_error(str, parsed, std::cout);
      }
    }
  }

  std::cout << std::endl << tests_passed + i_skipped << " (" << i_skipped <<
    " skipped) tests passed out of " << test_index << std::endl;


  return 0;
}
