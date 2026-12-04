cmake_minimum_required(VERSION 4.2)
project(pycmpr C)

set(CMAKE_C_STANDARD 23)

add_executable(pycmpr main.c
        tokenize.c
        common.h
        parse.c
        gen.c
        type.c)
