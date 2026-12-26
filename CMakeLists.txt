cmake_minimum_required(VERSION 3.24)
project(Cipher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# macOS: brew install cmake pkg-config raylib tinyxml2
find_package(raylib REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(TINYXML2 REQUIRED IMPORTED_TARGET tinyxml2)

# cLaTeXMath is downloaded on the first configure. Its own CMakeLists wants GTK or Qt,
# so only the source files are used and latex_view.cpp does the drawing with raylib.
include(FetchContent)
FetchContent_Declare(clatexmath
    # a zip of one version is a much smaller download than the whole git history
    URL https://github.com/NanoMichael/cLaTeXMath/archive/0e3707f6dafebb121d98b53c64364d16fefe481d.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR do_not_build)
FetchContent_MakeAvailable(clatexmath)

set(LATEX_SRC ${clatexmath_SOURCE_DIR}/src)
file(GLOB_RECURSE LATEX_FILES ${LATEX_SRC}/*.cpp)
list(FILTER LATEX_FILES EXCLUDE REGEX "/(platform|samples)/")

add_library(clatexmath STATIC ${LATEX_FILES})
target_include_directories(clatexmath SYSTEM PUBLIC ${LATEX_SRC})
target_link_libraries(clatexmath PUBLIC PkgConfig::TINYXML2)
target_compile_options(clatexmath PRIVATE -w) # silence warnings from the library

# stb_truetype (turns font letters into pixels) is also downloaded on the first configure
FetchContent_Declare(stb
    URL https://github.com/nothings/stb/archive/21866938dc8288aec83f31bb02e655a0d3847cd7.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(stb)

add_executable(cipher
    main.cpp
    functions/functions.cpp
    functions/gui.cpp
    externalLibraries/latex_view.cpp
    functions/save.cpp)
target_include_directories(cipher SYSTEM PRIVATE externalLibraries ${stb_SOURCE_DIR})
target_link_libraries(cipher PRIVATE clatexmath raylib)
if(APPLE)
    target_link_libraries(cipher PRIVATE "-framework OpenGL" "-framework Cocoa" "-framework IOKit" "-framework CoreVideo")
endif()
target_compile_definitions(cipher PRIVATE LATEX_RES_DIR="${clatexmath_SOURCE_DIR}/res"
    SAVE_FILE="${CMAKE_SOURCE_DIR}/cipher_save.txt"
    HISTORY_FILE="${CMAKE_SOURCE_DIR}/cipher_history.txt")
