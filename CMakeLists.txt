cmake_minimum_required(VERSION 3.20)
project(secure_json LANGUAGES CXX)

add_library(secure_json_lib
        src/parser/parser.cpp
        src/lexer/lexer_string.cpp
        src/lexer/lexer.cpp

        src/string_decoder.cpp
        src/json_object.cpp
        src/json_array.cpp
        src/json_number.cpp
        src/arena.cpp
)

target_include_directories(secure_json_lib
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(secure_json_lib
        PUBLIC
        cxx_std_20
)

add_executable(secure_json
        main.cpp
)

target_link_libraries(secure_json
        PRIVATE
        secure_json_lib
)

option(SJSON_ENABLE_FUZZING "Build sJSON fuzz targets" OFF)

if(SJSON_ENABLE_FUZZING)
    add_executable(sjson_fuzz_parse
            tests/fuzz/fuzz_parse.cpp
    )

    target_link_libraries(sjson_fuzz_parse
            PRIVATE
            secure_json_lib
    )

    target_compile_options(sjson_fuzz_parse
            PRIVATE
            -fsanitize=fuzzer,address,undefined
            -fno-omit-frame-pointer
            -g
    )

    target_link_options(sjson_fuzz_parse
            PRIVATE
            -fsanitize=fuzzer,address,undefined
    )
endif()