cmake_minimum_required(VERSION 3.20)
project(Ex_ray_marching)

find_package(glfw3 REQUIRED)

set(SOURCES
        "ray_marching.cpp"
)

set(INCLUDES
	"../vendor/glm"
)

set(LIBRARIES
	Vortex
	glfw
)

add_executable(Ex_ray_marching ${SOURCES})
target_compile_definitions(Ex_ray_marching PUBLIC 
    $<$<CONFIG:Debug>:DEBUG>  
)
target_link_libraries(Ex_ray_marching PRIVATE
        ${LIBRARIES}
)
target_include_directories(Ex_ray_marching PRIVATE
	${INCLUDES}
)

set(RESOURCES_PATH "${CMAKE_SOURCE_DIR}/examples/resources/")

target_compile_definitions(Ex_ray_marching PRIVATE -DRESOURCES_PATH="${RESOURCES_PATH}")
