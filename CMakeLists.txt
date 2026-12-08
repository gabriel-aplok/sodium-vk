cmake_minimum_required(VERSION 3.20)
set(SODIUM_VERSION "0.1.0" CACHE STRING "sodium library version")
project(sodium VERSION ${SODIUM_VERSION} LANGUAGES C CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(SODIUM_TOP_LEVEL ON)
else()
    set(SODIUM_TOP_LEVEL OFF)
endif()
option(SODIUM_BUILD_EXAMPLES "Build the example programs" ${SODIUM_TOP_LEVEL})
option(SODIUM_BUILD_TESTS "Build the test suite" ${SODIUM_TOP_LEVEL})
option(SODIUM_RUNTIME_SHADER_COMPILER "Compile GLSL at runtime with shaderc" ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SODIUM_WINDOWS_DEPS "" CACHE PATH "MinGW dependency prefix for cross builds")
set(SODIUM_BOX3D_ROOT "$ENV{BOX3D_DIR}" CACHE PATH "box3d prefix with include/ and lib, enables the example")

function(sodium_imported_deps name)
    add_library(${name} INTERFACE IMPORTED)
    set_property(TARGET ${name} PROPERTY INTERFACE_LINK_LIBRARIES ${ARGN})
endfunction()

if(WIN32 AND SODIUM_WINDOWS_DEPS)
    list(APPEND CMAKE_FIND_ROOT_PATH "${SODIUM_WINDOWS_DEPS}")
    set(SODIUM_WINDOWS_INCLUDE "${SODIUM_WINDOWS_DEPS}/include")
    set(SODIUM_WINDOWS_LIB "${SODIUM_WINDOWS_DEPS}/lib")
    find_file(SODIUM_WINDOWS_SDL3_LIBRARY NAMES libSDL3.dll.a
        PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)
    find_file(SODIUM_WINDOWS_SDL3_IMAGE_LIBRARY NAMES libSDL3_image.dll.a
        PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)
    find_file(SODIUM_WINDOWS_SDL3_TTF_LIBRARY NAMES libSDL3_ttf.dll.a
        PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)
    find_file(SODIUM_WINDOWS_VULKAN_LIBRARY NAMES libvulkan-1.a
        PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)
    if(SODIUM_RUNTIME_SHADER_COMPILER)
        find_file(SODIUM_WINDOWS_SHADERC_LIBRARY NAMES libshaderc_shared.dll.a
            PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)
    endif()
    find_file(SODIUM_WINDOWS_VORBISFILE_LIBRARY NAMES libvorbisfile.dll.a
        PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)
    find_file(SODIUM_WINDOWS_VORBIS_LIBRARY NAMES libvorbis.dll.a
        PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)
    find_file(SODIUM_WINDOWS_OGG_LIBRARY NAMES libogg.dll.a
        PATHS "${SODIUM_WINDOWS_LIB}" NO_DEFAULT_PATH REQUIRED)

    add_library(SDL3::SDL3 UNKNOWN IMPORTED)
    set_target_properties(SDL3::SDL3 PROPERTIES
        IMPORTED_LOCATION "${SODIUM_WINDOWS_SDL3_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}"
        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}")
    add_library(SDL3_image::SDL3_image UNKNOWN IMPORTED)
    set_target_properties(SDL3_image::SDL3_image PROPERTIES
        IMPORTED_LOCATION "${SODIUM_WINDOWS_SDL3_IMAGE_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}"
        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}")
    add_library(SDL3_ttf::SDL3_ttf UNKNOWN IMPORTED)
    set_target_properties(SDL3_ttf::SDL3_ttf PROPERTIES
        IMPORTED_LOCATION "${SODIUM_WINDOWS_SDL3_TTF_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}"
        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}")
    add_library(Vulkan::Vulkan UNKNOWN IMPORTED)
    set_target_properties(Vulkan::Vulkan PROPERTIES
        IMPORTED_LOCATION "${SODIUM_WINDOWS_VULKAN_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}"
        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}")

    sodium_imported_deps(SodiumVorbisDeps
        "${SODIUM_WINDOWS_VORBISFILE_LIBRARY}"
        "${SODIUM_WINDOWS_VORBIS_LIBRARY}"
        "${SODIUM_WINDOWS_OGG_LIBRARY}")
    set_property(TARGET SodiumVorbisDeps PROPERTY
        INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}")
    set(SODIUM_VORBIS_MODE raw)

    if(SODIUM_RUNTIME_SHADER_COMPILER)
        add_library(SodiumShadercDeps UNKNOWN IMPORTED)
        set_target_properties(SodiumShadercDeps PROPERTIES
            IMPORTED_LOCATION "${SODIUM_WINDOWS_SHADERC_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_WINDOWS_INCLUDE}")
        set(SODIUM_SHADERC_MODE raw)
    endif()
    set(SODIUM_MATH_LIB "")
elseif(WIN32)
    find_package(SDL3 CONFIG REQUIRED)
    find_package(SDL3_image CONFIG REQUIRED)
    find_package(SDL3_ttf CONFIG REQUIRED)
    find_package(Vulkan REQUIRED)

    find_package(Vorbis CONFIG QUIET)
    if(TARGET Vorbis::vorbisfile)
        sodium_imported_deps(SodiumVorbisDeps Vorbis::vorbisfile Vorbis::vorbis)
        set(SODIUM_VORBIS_MODE config)
    else()
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(VORBISFILE QUIET IMPORTED_TARGET vorbisfile)
        endif()
        if(TARGET PkgConfig::VORBISFILE)
            sodium_imported_deps(SodiumVorbisDeps PkgConfig::VORBISFILE)
            set(SODIUM_VORBIS_MODE pkgconfig)
        else()
            find_path(SODIUM_VORBIS_INCLUDE_DIR NAMES vorbis/vorbisfile.h)
            find_library(SODIUM_VORBISFILE_LIBRARY NAMES vorbisfile)
            find_library(SODIUM_VORBIS_LIBRARY NAMES vorbis)
            find_library(SODIUM_OGG_LIBRARY NAMES ogg)
            if(NOT SODIUM_VORBIS_INCLUDE_DIR OR NOT SODIUM_VORBISFILE_LIBRARY OR
               NOT SODIUM_VORBIS_LIBRARY OR NOT SODIUM_OGG_LIBRARY)
                message(FATAL_ERROR
                    "Vorbis was not found. Install it with vcpkg, set Vorbis_DIR, "
                    "or set the SODIUM_VORBIS_* cache entries.")
            endif()
            sodium_imported_deps(SodiumVorbisDeps
                "${SODIUM_VORBISFILE_LIBRARY}"
                "${SODIUM_VORBIS_LIBRARY}"
                "${SODIUM_OGG_LIBRARY}")
            set_property(TARGET SodiumVorbisDeps PROPERTY
                INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_VORBIS_INCLUDE_DIR}")
            set(SODIUM_VORBIS_MODE raw)
        endif()
    endif()

    if(SODIUM_RUNTIME_SHADER_COMPILER)
        find_package(unofficial-shaderc CONFIG QUIET)
        find_package(shaderc CONFIG QUIET)
        if(TARGET unofficial::shaderc::shaderc_combined)
            sodium_imported_deps(SodiumShadercDeps unofficial::shaderc::shaderc_combined)
            set(SODIUM_SHADERC_MODE unofficial)
        elseif(TARGET unofficial::shaderc::shaderc)
            sodium_imported_deps(SodiumShadercDeps unofficial::shaderc::shaderc)
            set(SODIUM_SHADERC_MODE unofficial)
        elseif(TARGET shaderc_combined)
            sodium_imported_deps(SodiumShadercDeps shaderc_combined)
            set(SODIUM_SHADERC_MODE shaderc)
        elseif(TARGET shaderc)
            sodium_imported_deps(SodiumShadercDeps shaderc)
            set(SODIUM_SHADERC_MODE shaderc)
        else()
            find_path(SODIUM_SHADERC_INCLUDE_DIR NAMES shaderc/shaderc.h)
            find_library(SODIUM_SHADERC_SHARED_LIBRARY NAMES shaderc_shared)
            set(SODIUM_SHADERC_STATIC FALSE)
            if(SODIUM_SHADERC_SHARED_LIBRARY)
                set(SODIUM_SHADERC_LIBRARY "${SODIUM_SHADERC_SHARED_LIBRARY}")
            else()
                find_library(SODIUM_SHADERC_LIBRARY NAMES shaderc_combined shaderc)
                set(SODIUM_SHADERC_STATIC TRUE)
            endif()
            if(NOT SODIUM_SHADERC_INCLUDE_DIR OR NOT SODIUM_SHADERC_LIBRARY)
                message(FATAL_ERROR
                    "shaderc was not found. Install it with vcpkg, set shaderc_DIR, "
                    "or configure with -DSODIUM_RUNTIME_SHADER_COMPILER=OFF.")
            endif()
            add_library(SodiumShadercDeps UNKNOWN IMPORTED)
            set_target_properties(SodiumShadercDeps PROPERTIES
                IMPORTED_LOCATION "${SODIUM_SHADERC_LIBRARY}"
                INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_SHADERC_INCLUDE_DIR}")
            if(SODIUM_SHADERC_STATIC)
                set_property(TARGET SodiumShadercDeps PROPERTY
                    IMPORTED_LINK_INTERFACE_LANGUAGES CXX)
            endif()
            set(SODIUM_SHADERC_MODE raw)
        endif()
    endif()
    set(SODIUM_MATH_LIB "")
else()
    find_package(SDL3 CONFIG REQUIRED)
    find_package(SDL3_image CONFIG REQUIRED)
    find_package(SDL3_ttf CONFIG REQUIRED)
    find_package(Vulkan REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(VORBISFILE REQUIRED IMPORTED_TARGET vorbisfile)
    sodium_imported_deps(SodiumVorbisDeps PkgConfig::VORBISFILE)
    set(SODIUM_VORBIS_MODE pkgconfig)
    if(SODIUM_RUNTIME_SHADER_COMPILER)
        pkg_check_modules(SHADERC REQUIRED IMPORTED_TARGET shaderc)
        sodium_imported_deps(SodiumShadercDeps PkgConfig::SHADERC)
        set(SODIUM_SHADERC_MODE pkgconfig)
    endif()
    set(SODIUM_MATH_LIB m)
endif()
find_package(Threads REQUIRED)
find_program(SODIUM_GLSLC_EXECUTABLE NAMES glslc REQUIRED)

set(SODIUM_SHADER_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
set(SODIUM_VERTEX_SPV ${SODIUM_SHADER_DIR}/sodium.vert.spv)
set(SODIUM_FRAGMENT_SPV ${SODIUM_SHADER_DIR}/sodium.frag.spv)
set(SODIUM_VERTEX3D_SPV ${SODIUM_SHADER_DIR}/sodium3d.vert.spv)
set(SODIUM_FRAGMENT3D_SPV ${SODIUM_SHADER_DIR}/sodium3d.frag.spv)
set(SODIUM_INSTANCED_VERTEX_SPV ${SODIUM_SHADER_DIR}/sodium_instanced.vert.spv)
set(SODIUM_SPIRV_HEADER ${CMAKE_CURRENT_BINARY_DIR}/sodium_spirv.h)
file(MAKE_DIRECTORY ${SODIUM_SHADER_DIR})
add_custom_command(
    OUTPUT ${SODIUM_VERTEX_SPV}
    COMMAND ${SODIUM_GLSLC_EXECUTABLE} -O -o ${SODIUM_VERTEX_SPV}
            ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium.vert
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium.vert
    VERBATIM)
add_custom_command(
    OUTPUT ${SODIUM_FRAGMENT_SPV}
    COMMAND ${SODIUM_GLSLC_EXECUTABLE} -O -o ${SODIUM_FRAGMENT_SPV}
            ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium.frag
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium.frag
    VERBATIM)
add_custom_command(
    OUTPUT ${SODIUM_VERTEX3D_SPV}
    COMMAND ${SODIUM_GLSLC_EXECUTABLE} -O -o ${SODIUM_VERTEX3D_SPV}
            ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium3d.vert
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium3d.vert
    VERBATIM)
add_custom_command(
    OUTPUT ${SODIUM_FRAGMENT3D_SPV}
    COMMAND ${SODIUM_GLSLC_EXECUTABLE} -O -o ${SODIUM_FRAGMENT3D_SPV}
            ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium3d.frag
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium3d.frag
    VERBATIM)
add_custom_command(
    OUTPUT ${SODIUM_INSTANCED_VERTEX_SPV}
    COMMAND ${SODIUM_GLSLC_EXECUTABLE} -O -o ${SODIUM_INSTANCED_VERTEX_SPV}
            ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium_instanced.vert
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lib/shaders/sodium_instanced.vert
    VERBATIM)
add_custom_command(
    OUTPUT ${SODIUM_SPIRV_HEADER}
    COMMAND ${CMAKE_COMMAND}
            -DVERTEX_SPV=${SODIUM_VERTEX_SPV}
            -DFRAGMENT_SPV=${SODIUM_FRAGMENT_SPV}
            -DVERTEX3D_SPV=${SODIUM_VERTEX3D_SPV}
            -DFRAGMENT3D_SPV=${SODIUM_FRAGMENT3D_SPV}
            -DINSTANCED_VERTEX_SPV=${SODIUM_INSTANCED_VERTEX_SPV}
            -DOUTPUT=${SODIUM_SPIRV_HEADER}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_spirv.cmake
    DEPENDS ${SODIUM_VERTEX_SPV} ${SODIUM_FRAGMENT_SPV}
            ${SODIUM_VERTEX3D_SPV} ${SODIUM_FRAGMENT3D_SPV}
            ${SODIUM_INSTANCED_VERTEX_SPV}
            ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_spirv.cmake
    VERBATIM)

set(SODIUM_WARNINGS
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall>
    $<$<C_COMPILER_ID:GNU,Clang>:-Wextra>)

add_library(sodium lib/sodium.c lib/sodium_gameplay.c lib/sodium_math.c
    lib/sodium_camera.c lib/sodium_color.c lib/sodium_text_input.c lib/sodium_input.c
    lib/sodium_settings.c lib/sodium_assets.c ${SODIUM_SPIRV_HEADER})
add_library(sodium::sodium ALIAS sodium)
target_include_directories(sodium
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/lib)
target_link_libraries(sodium
    PUBLIC
        SDL3::SDL3
        SDL3_image::SDL3_image
        SDL3_ttf::SDL3_ttf
        Vulkan::Vulkan
        ${SODIUM_MATH_LIB})
if(SODIUM_RUNTIME_SHADER_COMPILER)
    target_link_libraries(sodium PRIVATE SodiumShadercDeps)
else()
    target_compile_definitions(sodium PUBLIC SODIUM_NO_SHADERC)
endif()
target_compile_options(sodium PRIVATE ${SODIUM_WARNINGS})
set_target_properties(sodium PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR})

add_library(sodium_audio lib/sodium_audio.c)
add_library(sodium::sodium_audio ALIAS sodium_audio)
target_include_directories(sodium_audio
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(sodium_audio
    PUBLIC
        SDL3::SDL3
        Threads::Threads
        ${SODIUM_MATH_LIB}
    PRIVATE
        SodiumVorbisDeps)
target_compile_options(sodium_audio PRIVATE ${SODIUM_WARNINGS})
set_target_properties(sodium_audio PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR})

if(WIN32)
    # C entry points carry no __declspec, so a shared Windows build needs the generated export list
    set_target_properties(sodium sodium_audio PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

if(SODIUM_BUILD_EXAMPLES OR SODIUM_BUILD_TESTS)
    add_library(sodium_imgui STATIC
        extensions/imgui/sodium_imgui.cpp
        extensions/imgui/imgui/imgui.cpp
        extensions/imgui/imgui/imgui_demo.cpp
        extensions/imgui/imgui/imgui_draw.cpp
        extensions/imgui/imgui/imgui_tables.cpp
        extensions/imgui/imgui/imgui_widgets.cpp)
    add_library(sodium::imgui ALIAS sodium_imgui)
    target_include_directories(sodium_imgui PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/extensions/imgui>)
    target_link_libraries(sodium_imgui PUBLIC sodium::sodium)
endif()

if(SODIUM_BUILD_EXAMPLES)
    foreach(example camera mesh text blend msaa effects textinput atlas window image input world3d gltf skinned space shadow)
        add_executable(${example} examples/${example}.c)
        target_link_libraries(${example} PRIVATE sodium::sodium ${SODIUM_MATH_LIB})
    endforeach()

    add_executable(imgui_example examples/imgui.cpp)
    target_link_libraries(imgui_example PRIVATE sodium::imgui ${SODIUM_MATH_LIB})

    add_executable(shapes examples/shapes.c)
    target_link_libraries(shapes PRIVATE sodium::sodium ${SODIUM_MATH_LIB})

    if(SODIUM_BOX3D_ROOT)
        find_library(SODIUM_BOX3D_LIBRARY NAMES box3d
            PATHS "${SODIUM_BOX3D_ROOT}/lib" NO_DEFAULT_PATH REQUIRED)
        add_executable(box3d examples/box3d.c)
        target_include_directories(box3d PRIVATE "${SODIUM_BOX3D_ROOT}/include")
        target_link_libraries(box3d PRIVATE sodium::sodium "${SODIUM_BOX3D_LIBRARY}"
                              ${SODIUM_MATH_LIB})
    endif()

    add_executable(game examples/game.c)
    target_link_libraries(game PRIVATE sodium::sodium)

    add_executable(demo examples/demo.c)
    target_link_libraries(demo PRIVATE sodium::sodium sodium::sodium_audio ${SODIUM_MATH_LIB})
    add_custom_command(TARGET demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/examples/assets
                $<TARGET_FILE_DIR:demo>/assets)
endif()

if(SODIUM_TOP_LEVEL)
    add_executable(bench bench/bench.c)
    target_link_libraries(bench PRIVATE sodium::sodium ${SODIUM_MATH_LIB})
endif()

if(SODIUM_BUILD_TESTS)
    enable_testing()
    find_file(SODIUM_TEST_FONT NAMES DejaVuSans.ttf
        PATHS /usr/share/fonts/truetype/dejavu NO_DEFAULT_PATH)

    add_executable(test_audio tests/test_audio.c)
    target_link_libraries(test_audio PRIVATE sodium::sodium_audio ${SODIUM_MATH_LIB})

    add_executable(test_graphics tests/test_graphics.c)
    target_link_libraries(test_graphics PRIVATE sodium::sodium ${SODIUM_MATH_LIB})

    add_executable(test_fuzz tests/test_fuzz.c)
    target_link_libraries(test_fuzz PRIVATE sodium::sodium ${SODIUM_MATH_LIB})

    add_executable(test_gameplay tests/test_gameplay.c)
    target_link_libraries(test_gameplay PRIVATE sodium::sodium ${SODIUM_MATH_LIB})

    add_executable(test_text_input tests/test_text_input.c)
    target_link_libraries(test_text_input PRIVATE sodium::sodium ${SODIUM_MATH_LIB})

    add_executable(test_input tests/test_input.c)
    target_link_libraries(test_input PRIVATE sodium::sodium ${SODIUM_MATH_LIB})

    add_executable(test_cpp tests/test_cpp.cpp)
    target_link_libraries(test_cpp PRIVATE sodium::sodium ${SODIUM_MATH_LIB})

    add_executable(test_imgui tests/test_imgui.cpp)
    target_link_libraries(test_imgui PRIVATE sodium::imgui ${SODIUM_MATH_LIB})

    if(UNIX)
        add_executable(test_oom tests/test_oom.c)
        target_link_libraries(test_oom PRIVATE sodium::sodium ${SODIUM_MATH_LIB})
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            target_link_options(test_oom PRIVATE
                "LINKER:--wrap=malloc"
                "LINKER:--wrap=calloc"
                "LINKER:--wrap=realloc")
        endif()
    endif()

    add_test(NAME audio COMMAND test_audio
        ${CMAKE_CURRENT_SOURCE_DIR}/examples/assets/music.ogg)
    if(SODIUM_TEST_FONT)
        add_test(NAME graphics COMMAND
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_test.sh $<TARGET_FILE:test_graphics>
            ${SODIUM_TEST_FONT})
    else()
        add_test(NAME graphics COMMAND
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_test.sh $<TARGET_FILE:test_graphics>)
    endif()
    add_test(NAME fuzz COMMAND
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_test.sh $<TARGET_FILE:test_fuzz>)
    add_test(NAME gameplay COMMAND test_gameplay)
    add_test(NAME text_input COMMAND test_text_input)
    add_test(NAME input COMMAND
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_test.sh $<TARGET_FILE:test_input>)
    add_test(NAME cpp COMMAND test_cpp)
    add_test(NAME imgui COMMAND
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_test.sh $<TARGET_FILE:test_imgui>)
    if(UNIX)
        add_test(NAME oom COMMAND test_oom)
    endif()
    set_tests_properties(audio PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy")
    set_tests_properties(graphics PROPERTIES
        ENVIRONMENT "SODIUM_ASSET_DIR=${CMAKE_CURRENT_SOURCE_DIR}/examples/assets")
endif()

install(TARGETS sodium sodium_audio
    EXPORT sodiumTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES include/sodium.h include/sodium.hpp include/sodium_audio.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES LICENSE README.md
    DESTINATION ${CMAKE_INSTALL_DOCDIR})

if(SODIUM_RUNTIME_SHADER_COMPILER)
    set(SODIUM_SHADERC_PC_REQUIRES "shaderc")
else()
    set(SODIUM_SHADERC_PC_REQUIRES "")
endif()
configure_file(cmake/sodium.pc.in sodium.pc @ONLY)
configure_file(cmake/sodium_audio.pc.in sodium_audio.pc @ONLY)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/sodium.pc
    ${CMAKE_CURRENT_BINARY_DIR}/sodium_audio.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/sodiumConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
configure_package_config_file(cmake/sodiumConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/sodiumConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sodium)
install(EXPORT sodiumTargets
    NAMESPACE sodium::
    FILE sodiumTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sodium)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/sodiumConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/sodiumConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sodium)

if(SODIUM_TOP_LEVEL)
    find_package(Doxygen QUIET)
    if(DOXYGEN_FOUND)
        configure_file(docs/Doxyfile.in ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)
        add_custom_target(docs
            COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "generating API documentation")
    endif()

    set(SODIUM_MAINTAINER "sodium maintainers" CACHE STRING "package maintainer")
    set(CPACK_PACKAGE_NAME "sodium")
    set(CPACK_PACKAGE_VENDOR "sodium")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "2D game library on Vulkan and SDL3")
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_FILE_NAME
        "sodium-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
    if(WIN32)
        set(CPACK_GENERATOR "ZIP")
    else()
        set(CPACK_GENERATOR "TGZ;DEB")
        set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${SODIUM_MAINTAINER}")
        set(CPACK_DEBIAN_PACKAGE_SECTION "libdevel")
        set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
        set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
        set(CPACK_DEBIAN_PACKAGE_DEPENDS
            "libsdl3-dev, libsdl3-image-dev, libsdl3-ttf-dev, libvulkan-dev, libshaderc-dev, libvorbis-dev")
        set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    endif()
    include(CPack)
endif()
