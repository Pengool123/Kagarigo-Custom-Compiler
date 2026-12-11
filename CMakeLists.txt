cmake_minimum_required(VERSION 3.31)
project(kagarigo C)

set(CMAKE_C_STANDARD 11)

add_executable(kagarigo src/main.c
        src/parser.c
        src/simpleTokenizer.c
        src/parser.h
        src/simpleTokenizer.h
        src/errors.h
        src/converter.h
        src/converter.c
        src/parseTree.h
        src/tokenizer.h
        src/tokenizer.c
        src/tokenHandler.h
        src/tokenHandler.c)

if(UNIX)
    target_link_libraries(kagarigo PRIVATE m)
endif()