set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
cmake_minimum_required(VERSION 4.4.2)
set(CMAKE_CXX_STANDARD 23)
project(Engine)

# options
set(binary_dir "${CMAKE_SOURCE_DIR}/bin")
set(HOTRELOAD true)
set(X11 true)
set(ASAN true)
set(DEV true)

message("binary path: ${binary_dir}")
message("hotreload: ${HOTRELOAD}")
message("X11: ${X11}")
message("ASAN: ${ASAN}")
message("dev build: ${DEV}")
message("Compiler: ${CMAKE_CXX_COMPILER_ID}")
message("Linker path: ${CMAKE_LINKER}")
message("Build: ${CMAKE_BUILD_TYPE}")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${binary_dir}") # executable bin
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${binary_dir}") # static  			bin
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${binary_dir}") # dynamic output

include_directories(src)

add_compile_options(-Wunused-variable -Wuninitialized -Wno-unused-const-variable -Wno-gnu-alignof-expression -Wno-c99-designator -fno-exceptions -fno-rtti -mavx2)
add_link_options("-fuse-ld=lld" "-rdynamic")

if(ASAN)
	add_compile_definitions(BUILD_ASAN=1)
	# add_compile_options(-fsanitize=address)
	add_link_options(-fsanitize=address)
endif()

# Build
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
	add_compile_definitions(BUILD_DEBUG=1)
elseif(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
	# add_compile_options(-flto -ffast-math)
endif()

if(DEV)
	add_compile_definitions(BUILD_DEV)
else()
	add_link_options("-nostdlib++")
endif()

add_executable(exe src/main.cpp vendor/vendor_impl.cpp)
if(HOTRELOAD)
	add_compile_definitions(BUILD_HOTRELOAD=1 BUILD_X11=1)
	add_library(game SHARED src/com.cpp)
endif()

if(X11)
	target_link_libraries(exe -lxcb -lxcb-xkb -lxcb-keysyms -lxcb-xinput)
else()
	target_link_libraries(exe wayland-client.so)
endif()

	# elseif (WIN32)
	# 	set_target_properties(exe PROPERTIES WIN32_EXECUTABLE true)
	# endif()

