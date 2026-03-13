cmake_minimum_required(VERSION 3.10)
project(packet_counter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBBPF REQUIRED libbpf)
find_program(BPFTOOL_EXE bpftool REQUIRED)

set(VMLINUX_H ${CMAKE_CURRENT_BINARY_DIR}/vmlinux.h)
set(BPF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/xdp_counter.bpf.c)
set(BPF_OBJ ${CMAKE_CURRENT_BINARY_DIR}/xdp_counter.bpf.o)

add_custom_command(
    OUTPUT ${VMLINUX_H}
    COMMAND ${BPFTOOL_EXE} btf dump file /sys/kernel/btf/vmlinux format c > ${VMLINUX_H}
    COMMENT "Generating vmlinux.h for the current kernel"
    VERBATIM
)

add_custom_command(
    OUTPUT ${BPF_OBJ}
    COMMAND clang -target bpf -O2 -g -c ${BPF_SRC} -o ${BPF_OBJ} -I${CMAKE_CURRENT_BINARY_DIR}
    DEPENDS ${BPF_SRC} ${VMLINUX_H}
    COMMENT "Building BPF object: ${BPF_OBJ}"
    VERBATIM
)

add_custom_target(bpf_gen ALL DEPENDS ${BPF_OBJ})

add_executable(packet_counter src/main.cpp)
add_dependencies(packet_counter bpf_gen)

target_compile_definitions(packet_counter PRIVATE BPF_OBJ_PATH="${BPF_OBJ}")
target_include_directories(packet_counter PRIVATE ${LIBBPF_INCLUDE_DIRS})
target_link_libraries(packet_counter PRIVATE ${LIBBPF_LIBRARIES})
