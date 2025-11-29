cmake_minimum_required(VERSION 3.10)
project(SandpileAvalanche)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SFML 3.x
find_package(SFML COMPONENTS Graphics Window System CONFIG REQUIRED)

# Add executable
add_executable(sandpile_sim
    src/main.cpp
    src/Sandpile.cpp
    src/Sandpile.h
    src/GUI.cpp
    src/GUI.h
)

# Link SFML 3.x (uses namespaced targets)
target_link_libraries(sandpile_sim PRIVATE SFML::Graphics SFML::Window SFML::System)

# Hide console window on Windows
if(WIN32)
    set_target_properties(sandpile_sim PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Include directories
target_include_directories(sandpile_sim PRIVATE ${CMAKE_SOURCE_DIR}/src)
