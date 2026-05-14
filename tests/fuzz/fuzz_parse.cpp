#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include <sjson/arena.hpp>
#include <sjson/json_document.hpp>
#include <sjson/parser.hpp>
#include <sjson/parse_options.hpp>

static void walk(const sjson::json_value& value) {
  switch (value.type) {
    case sjson::json_type::object:
      for (std::uint32_t i = 0; i < value.object_value.count; ++i) {
        walk(value.object_value.members[i].value);
      }
      break;

    case sjson::json_type::array:
      for (std::uint32_t i = 0; i < value.array_value.count; ++i) {
        walk(value.array_value.values[i]);
      }
      break;

    case sjson::json_type::number:
      (void)value.number_value.kind();
      (void)value.number_value.as_i64();
      (void)value.number_value.as_u64();
      (void)value.number_value.as_double();
      break;

    case sjson::json_type::string:
      (void)value.string_value.raw_unquoted();
      break;

    default:
      break;
  }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  std::string_view input(
    reinterpret_cast<const char*>(data),
    size
  );

  std::array<std::byte, 64 * 1024> buffer{};
  sjson::arena memory(buffer.data(), buffer.size());

  sjson::parse_options options{};
  options.lexer.allow_raw_utf8 = true;
  options.lexer.allow_utf8_bom = true;

  sjson::parser parser(input, options, memory);

  sjson::json_document document{};
  auto result = parser.parse(document);

  // Optional: walk the DOM on successful parses to catch bad pointers.
  (void)result;
  walk(document.root);

  return 0;
}
