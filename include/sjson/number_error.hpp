#pragma once

namespace sjson {
  enum class number_error {
    none,

    empty,
    invalid_type,        // value was not json_type::number, if used from json_value
    invalid_format,      // should basically never happen if lexer did its job
    not_integer,

    negative_unsigned,   // trying to parse -1 as uint64_t
    fractional_integer,  // trying to parse 12.34 as int/uint
    exponent_integer,    // trying to parse 1e5 as int/uint, unless you later support exact exponent ints

    overflow,            // too large for target type
    underflow,           // too small for signed/floating target
    precision_loss,      // optional: exact conversion required but value would lose precision

    non_finite           // double conversion produced inf/nan or input was too large

  };
}
