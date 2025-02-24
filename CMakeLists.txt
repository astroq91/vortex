cmake_minimum_required(VERSION 3.20)
project(Vortex)

# Set the C++ standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)

file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB_RECURSE HEADER_FILES CONFIGURE_DEPENDS "include/*.h")
add_library(Vortex STATIC
	${SOURCE_FILES}
	${HEADER_FILES}
)

target_include_directories(Vortex PUBLIC
        "include"
        ${Vulkan_INCLUDE_DIRS}
)
target_link_libraries(Vortex PUBLIC
        ${Vulkan_LIBRARIES}
)

target_link_libraries(Vortex PRIVATE 
)

add_subdirectory("examples")
