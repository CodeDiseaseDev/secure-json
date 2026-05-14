#include <sjson/json_number.hpp>

#include <charconv>
#include <cmath>
#include <system_error>

namespace {
  bool contains_decimal_or_exponent(std::string_view raw) {
    return raw.find('.') != std::string_view::npos ||
           raw.find('e') != std::string_view::npos ||
           raw.find('E') != std::string_view::npos;
  }

  // template <typename T>
  // bool parse_integer_exact(std::string_view raw, T& out) {
  //   const char* begin = raw.data();
  //   const char* end = raw.data() + raw.size();
  //
  //   auto result = std::from_chars(begin, end, out);
  //
  //   return result.ec == std::errc{} && result.ptr == end;
  // }
}

sjson::i64_result sjson::json_number::as_i64() const {
  if (raw.empty()) {
    return {
      .success = false,
      .error = number_error::empty,
      .value = 0
    };
  }

  if (contains_decimal_or_exponent(raw)) {
    return {
      .success = false,
      .error = number_error::not_integer,
      .value = 0
    };
  }

  std::int64_t value = 0;

  const char* begin = raw.data();
  const char* end = raw.data() + raw.size();

  const auto result = std::from_chars(begin, end, value);

  if (result.ec == std::errc::result_out_of_range) {
    return {
      .success = false,
      .error = number_error::overflow,
      .value = 0
    };
  }

  if (result.ec != std::errc{} || result.ptr != end) {
    return {
      .success = false,
      .error = number_error::invalid_format,
      .value = 0
    };
  }

  return {
    .success = true,
    .error = number_error::none,
    .value = value
  };
}

sjson::u64_result sjson::json_number::as_u64() const {
  if (raw.empty()) {
    return {
      .success = false,
      .error = number_error::empty,
      .value = 0
    };
  }

  if (raw.front() == '-') {
    return {
      .success = false,
      .error = number_error::negative_unsigned,
      .value = 0
    };
  }

  if (contains_decimal_or_exponent(raw)) {
    return {
      .success = false,
      .error = number_error::not_integer,
      .value = 0
    };
  }

  std::uint64_t value = 0;

  const char* begin = raw.data();
  const char* end = raw.data() + raw.size();

  const auto result = std::from_chars(begin, end, value);

  if (result.ec == std::errc::result_out_of_range) {
    return {
      .success = false,
      .error = number_error::overflow,
      .value = 0
    };
  }

  if (result.ec != std::errc{} || result.ptr != end) {
    return {
      .success = false,
      .error = number_error::invalid_format,
      .value = 0
    };
  }

  return {
    .success = true,
    .error = number_error::none,
    .value = value
  };
}

sjson::double_result sjson::json_number::as_double() const {
  if (raw.empty()) {
    return {
      .success = false,
      .error = number_error::empty,
      .value = 0.0
    };
  }

  double value = 0.0;

  const char* begin = raw.data();
  const char* end = raw.data() + raw.size();

  const auto result = std::from_chars(begin, end, value);

  if (result.ec == std::errc::result_out_of_range) {
    return {
      .success = false,
      .error = number_error::overflow,
      .value = 0.0
    };
  }

  if (result.ec != std::errc{} || result.ptr != end) {
    return {
      .success = false,
      .error = number_error::invalid_format,
      .value = 0.0
    };
  }

  if (!std::isfinite(value)) {
    return {
      .success = false,
      .error = number_error::non_finite,
      .value = 0.0
    };
  }

  return {
    .success = true,
    .error = number_error::none,
    .value = value
  };
}

sjson::number_kind sjson::json_number::kind() const {
  for (char c : raw) {
    if (c == '.') {
      return number_kind::decimal;
    }

    if (c == 'e' || c == 'E') {
      return number_kind::exponent;
    }
  }

  return number_kind::integer;
}
