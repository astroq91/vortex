cmake_minimum_required(VERSION 3.20)
project(Ex_infinite_grid)

find_package(glfw3 REQUIRED)

set(SOURCES
        "infinite_grid.cpp"
)

set(INCLUDES
	"../vendor/glm"
)

set(LIBRARIES
	Vortex
	glfw
)

add_executable(Ex_infinite_grid ${SOURCES})
target_compile_definitions(Ex_infinite_grid PUBLIC 
    $<$<CONFIG:Debug>:DEBUG>  
)
target_link_libraries(Ex_infinite_grid PRIVATE
        ${LIBRARIES}
)
target_include_directories(Ex_infinite_grid PRIVATE
	${INCLUDES}
)

set(RESOURCES_PATH "${CMAKE_SOURCE_DIR}/examples/resources/")

target_compile_definitions(Ex_infinite_grid PRIVATE -DRESOURCES_PATH="${RESOURCES_PATH}")
