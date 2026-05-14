#pragma once

namespace sjson {
    enum class parse_error_code {
        none,
        unexpected_token,
        unexpected_end,
        invalid_token,
        max_depth_exceeded,
        max_object_members_exceeded,
        max_array_items_exceeded,
        out_of_memory,
        duplicate_key,
        string_decode_failed
    };

    inline std::string_view to_string(parse_error_code code) {
        switch (code) {
            case parse_error_code::none:
                return "no error";

            case parse_error_code::unexpected_token:
                return "unexpected token";

            case parse_error_code::unexpected_end:
                return "unexpected end of input";

            case parse_error_code::invalid_token:
                return "invalid token";

            case parse_error_code::max_depth_exceeded:
                return "maximum JSON nesting depth exceeded";

            case parse_error_code::max_object_members_exceeded:
                return "maximum object member count exceeded";

            case parse_error_code::max_array_items_exceeded:
                return "maximum array item count exceeded";

            case parse_error_code::out_of_memory:
                return "out of memory";

            case parse_error_code::duplicate_key:
                return "duplicate object key";

            case parse_error_code::string_decode_failed:
                return "string decode failed";
        }

        return "unknown parse error";
    }
}
