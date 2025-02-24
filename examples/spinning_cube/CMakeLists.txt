cmake_minimum_required(VERSION 3.20)
project(Ex_spinning_cube)

find_package(glfw3 REQUIRED)

set(SOURCES
        "spinning_cube.cpp"
)

set(INCLUDES
	"../vendor/glm"
    "../vendor/stb_image"
)

set(LIBRARIES
	Vortex
	glfw
)

add_executable(Ex_spinning_cube ${SOURCES})
target_compile_definitions(Ex_spinning_cube PUBLIC 
    $<$<CONFIG:Debug>:DEBUG>  
)
target_link_libraries(Ex_spinning_cube PRIVATE
        ${LIBRARIES}
)
target_include_directories(Ex_spinning_cube PRIVATE
	${INCLUDES}
)

set(RESOURCES_PATH "${CMAKE_SOURCE_DIR}/examples/resources/")

target_compile_definitions(Ex_spinning_cube PRIVATE -DRESOURCES_PATH="${RESOURCES_PATH}")
