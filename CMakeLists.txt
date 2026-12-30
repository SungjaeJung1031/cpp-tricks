cmake_minimum_required(VERSION 3.20)
project(cpp_tricks LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

# Each example is one .cpp file that checks its own claims and exits non-zero on failure.
function(add_example name source)
  add_executable(${name} ${source})
  target_include_directories(${name} PRIVATE ${PROJECT_SOURCE_DIR}/common)
  if(NOT MSVC)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  add_test(NAME ${name} COMMAND ${name})
endfunction()

add_example(x_macros tricks/x_macros/x_macros.cpp)
add_example(smart_pointers tricks/smart_pointers/smart_pointers.cpp)
add_example(template_metaprogramming tricks/template_metaprogramming/template_metaprogramming.cpp)
add_example(keywords tricks/keywords/keywords.cpp)
add_example(value_categories tricks/value_categories/value_categories.cpp)
