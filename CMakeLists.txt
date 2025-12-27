cmake_minimum_required(VERSION 3.16)
project(TypeRacer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find required packages
find_package(Curses REQUIRED)

# Fetch nlohmann/json
include(FetchContent)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

# Source files
set(SOURCES
    src/main.cpp
    src/game.cpp
    src/race_track.cpp
    src/input_field.cpp
    src/bot.cpp
    src/race_recorder.cpp
    src/stats_manager.cpp
    src/settings_manager.cpp
    src/language_adapter.cpp
    src/english_adapter.cpp
    src/arabic_adapter.cpp
    src/menu_state.cpp
    src/race_state.cpp
    src/stats_state.cpp
    src/settings_state.cpp
    src/replay_state.cpp
    src/utils.cpp
)

# Create executable
add_executable(typeracer ${SOURCES})

# Include directories
target_include_directories(typeracer PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CURSES_INCLUDE_DIR}
)

# Link libraries
target_link_libraries(typeracer PRIVATE
    ${CURSES_LIBRARIES}
    nlohmann_json::nlohmann_json
)

# Copy resources to build directory
file(COPY ${CMAKE_SOURCE_DIR}/config DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/resources DESTINATION ${CMAKE_BINARY_DIR})

# Install target
install(TARGETS typeracer DESTINATION bin)
install(DIRECTORY config/ DESTINATION share/typeracer/config)
install(DIRECTORY resources/ DESTINATION share/typeracer/resources)
