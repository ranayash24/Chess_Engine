cmake_minimum_required(VERSION 3.16)
project(chess_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# SDL2
find_package(SDL2 REQUIRED)

# SDL2_image
find_path(SDL2_IMAGE_INCLUDE_DIR SDL_image.h
    HINTS /usr/local/include /opt/homebrew/include
    PATH_SUFFIXES SDL2)
find_library(SDL2_IMAGE_LIB SDL2_image
    HINTS /usr/local/lib /opt/homebrew/lib)
if(NOT SDL2_IMAGE_LIB)
    message(FATAL_ERROR "SDL2_image not found: brew install sdl2_image")
endif()

# SDL2_ttf
find_path(SDL2_TTF_INCLUDE_DIR SDL_ttf.h
    HINTS /usr/local/include /opt/homebrew/include
    PATH_SUFFIXES SDL2)
find_library(SDL2_TTF_LIB SDL2_ttf
    HINTS /usr/local/lib /opt/homebrew/lib)
if(NOT SDL2_TTF_LIB)
    message(FATAL_ERROR "SDL2_ttf not found: brew install sdl2_ttf")
endif()

add_executable(chess
    src/main.cpp
    src/game/board.cpp
    src/game/move_generator.cpp
    src/engine/evaluator.cpp
    src/engine/search.cpp
    src/ui/renderer.cpp
    src/ui/input_handler.cpp
)

target_include_directories(chess PRIVATE
    src
    ${SDL2_INCLUDE_DIRS}
    /opt/homebrew/include
    /usr/local/include
)

target_link_libraries(chess PRIVATE
    ${SDL2_LIBRARIES}
    ${SDL2_IMAGE_LIB}
    ${SDL2_TTF_LIB}
)

# Copy piece PNG assets next to the executable after build
add_custom_command(TARGET chess POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:chess>/assets/pieces"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/../chess_Game_engine/ui/assets/pieces"
        "$<TARGET_FILE_DIR:chess>/assets/pieces"
    COMMENT "Copying piece images..."
)
