cmake_minimum_required(VERSION 3.22)
project(sodium_android)

set(SODIUM_ROOT      "${CMAKE_CURRENT_LIST_DIR}/../../../../..")
set(PREFIX           "${CMAKE_CURRENT_LIST_DIR}/../../../../prebuilt")

add_library(SDL3 SHARED IMPORTED)
set_target_properties(SDL3 PROPERTIES IMPORTED_LOCATION "${PREFIX}/lib/libSDL3.so")
add_library(SDL3_image SHARED IMPORTED)
set_target_properties(SDL3_image PROPERTIES IMPORTED_LOCATION "${PREFIX}/lib/libSDL3_image.so")
add_library(SDL3_ttf SHARED IMPORTED)
set_target_properties(SDL3_ttf PROPERTIES IMPORTED_LOCATION "${PREFIX}/lib/libSDL3_ttf.so")

add_library(sodium SHARED IMPORTED)
set_target_properties(sodium PROPERTIES IMPORTED_LOCATION "${PREFIX}/lib/libsodium.so")
add_library(sodium_audio SHARED IMPORTED)
set_target_properties(sodium_audio PROPERTIES IMPORTED_LOCATION "${PREFIX}/lib/libsodium_audio.so")

add_library(main SHARED ../../../../../../examples/android_test.c)
target_include_directories(main PRIVATE "${SODIUM_ROOT}/include" "${PREFIX}/include")
target_link_libraries(main PRIVATE sodium sodium_audio SDL3 SDL3_image SDL3_ttf)

target_link_options(main PRIVATE -Wl,--undefined=SDL_main)
target_link_options(main PRIVATE -u ANativeActivity_onCreate)
