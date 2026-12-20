cmake_minimum_required(VERSION 3.28)

project(MyProjects LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_executable(bmp_reader
        BMPReader/main.cpp
        BMPReader/bmp.cpp
        BMPReader/utils.cpp
)

target_sources(bmp_reader
        PRIVATE
        FILE_SET CXX_MODULES FILES
        BMPReader/errors.cppm
        BMPReader/utils.cppm
        BMPReader/image.cppm
        BMPReader/bmp.cppm
)


add_library(idx_lib STATIC
        idx_lst/lib/src/List.cpp
        idx_lst/lib/src/Index.cpp
)

target_sources(idx_lib
        PUBLIC
        FILE_SET CXX_MODULES
        BASE_DIRS idx_lst/lib/include
        FILES
        idx_lst/lib/include/List.cppm
        idx_lst/lib/include/Index.cppm
        idx_lst/lib/include/SearchResult.cppm
        PRIVATE
        FILE_SET binary_module TYPE CXX_MODULES
        BASE_DIRS idx_lst/lib/include
        FILES idx_lst/lib/include/BinaryFile.cppm
)

add_executable(list_demo idx_lst/main.cpp)
target_link_libraries(list_demo PRIVATE idx_lib)

foreach (app IN ITEMS list_builder index_builder index_search deduplicate_list)
    add_executable(${app} idx_lst/${app}.cpp)
    target_link_libraries(${app} PRIVATE idx_lib)
endforeach ()


if (MSVC)
    target_compile_options(bmp_reader PRIVATE /utf-8)
    target_compile_options(list_demo PRIVATE /utf-8)
endif ()
