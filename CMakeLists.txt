cmake_minimum_required(VERSION 3.14)
project(kv LANGUAGES CXX)


add_compile_options("/utf-8")


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(PYBIND11_FINDPYTHON ON)
# pybind11 cmake 경로 자동 탐색
execute_process(
        COMMAND python -m pybind11 --cmakedir
        OUTPUT_VARIABLE PYBIND11_DIR
        OUTPUT_STRIP_TRAILING_WHITESPACE
)
set(pybind11_DIR ${PYBIND11_DIR})

find_package(pybind11 REQUIRED)

# 파이썬 모듈 생성
pybind11_add_module(kv main.cpp)