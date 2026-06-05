cmake_minimum_required(VERSION 3.24)

project(final_project LANGUAGES CXX)

find_program(MUSCLE_NVCC nvcc)
if(MUSCLE_NVCC)
    get_filename_component(MUSCLE_CUDA_BIN_DIR "${MUSCLE_NVCC}" DIRECTORY)
    get_filename_component(MUSCLE_CUDA_ROOT "${MUSCLE_CUDA_BIN_DIR}" DIRECTORY)
    find_library(MUSCLE_CUDART_LIBRARY
        NAMES cudart
        HINTS "${MUSCLE_CUDA_ROOT}/lib/x64" "${MUSCLE_CUDA_ROOT}/lib64")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

option(MUSCLE_BUILD_CUDA "Build the CUDA-enabled executable" ON)

set(MUSCLE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(MUSCLE_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

function(configure_muscle_target target_name)
    target_include_directories(${target_name} PRIVATE "${MUSCLE_INCLUDE_DIR}")
    target_compile_features(${target_name} PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive- /EHsc)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_executable(muscle_cpu
    "${MUSCLE_SOURCE_DIR}/cpu_main.cpp"
    "${MUSCLE_SOURCE_DIR}/muscle_core.cpp"
)
configure_muscle_target(muscle_cpu)

if(MUSCLE_NVCC AND MUSCLE_CUDART_LIBRARY AND MUSCLE_BUILD_CUDA)
    set(MUSCLE_CUDA_OBJECT "${CMAKE_CURRENT_BINARY_DIR}/muscle_cuda_backend.obj")
    add_custom_command(
        OUTPUT "${MUSCLE_CUDA_OBJECT}"
        COMMAND "${MUSCLE_NVCC}"
                -std=c++20
                -O2
                --use-local-env
                --compiler-options=/MD
                -DMUSCLE_ENABLE_CUDA=1
                -I"${MUSCLE_INCLUDE_DIR}"
                -I"${MUSCLE_SOURCE_DIR}"
                -c "${MUSCLE_SOURCE_DIR}/muscle_cuda.cu"
                -o "${MUSCLE_CUDA_OBJECT}"
        DEPENDS
            "${MUSCLE_SOURCE_DIR}/muscle_cuda.cu"
            "${MUSCLE_INCLUDE_DIR}/muscle.hpp"
        COMMENT "Building CUDA backend with nvcc"
        VERBATIM
    )

    add_executable(muscle_cuda
        "${MUSCLE_SOURCE_DIR}/cuda_main.cpp"
        "${MUSCLE_SOURCE_DIR}/muscle_core.cpp"
        "${MUSCLE_CUDA_OBJECT}"
            src/muscle_cuda.cu
    )
    configure_muscle_target(muscle_cuda)
    target_compile_definitions(muscle_cuda PRIVATE MUSCLE_ENABLE_CUDA=1)
    target_link_libraries(muscle_cuda PRIVATE "${MUSCLE_CUDART_LIBRARY}")
else()
    message(STATUS "CUDA compiler not available or MUSCLE_BUILD_CUDA is OFF; building CPU executable only.")
endif()
