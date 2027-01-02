cmake_minimum_required(VERSION 3.25)

project(Silica VERSION 1.0.3 LANGUAGES CXX)

# Keep the checked-in loader manifests usable without a configure step.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json" runtime_manifest)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/SilicaTest/manifest.json" demo_manifest)
string(JSON runtime_version GET "${runtime_manifest}" version)
string(JSON demo_version GET "${demo_manifest}" version)
string(JSON dependency_version GET "${demo_manifest}" dependencies 0 version)
if(NOT runtime_version STREQUAL PROJECT_VERSION OR NOT demo_version STREQUAL PROJECT_VERSION
   OR NOT dependency_version STREQUAL PROJECT_VERSION)
    message(FATAL_ERROR "Silica, SilicaTest and its Silica dependency must all use ${PROJECT_VERSION}.")
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
    message(FATAL_ERROR
        "Silica targets clang-cl (Clang with the MSVC ABI). Current compiler: "
        "${CMAKE_CXX_COMPILER_ID} (${CMAKE_CXX_SIMULATE_ID}). Configure with "
        "-DCMAKE_CXX_COMPILER=clang-cl, see README.md."
    )
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

option(SILICA_BUILD_TESTS "Build the host tests" ON)
option(SILICA_BUILD_SILICATEST "Build the SilicaTest reference mod" OFF)

set(SILICA_LEVILAMINA_DIR "" CACHE PATH "LeviLamina source checkout (contains src/ and src-client/)")
set(SILICA_LL_SDK_DIR "" CACHE PATH "LeviLamina SDK output (contains include/ and LeviLamina.lib)")
set(SILICA_XMAKE_PACKAGES_DIR "" CACHE PATH "xmake package cache root (contains e/, f/, g/, ...)")

if(NOT SILICA_LEVILAMINA_DIR)
    message(FATAL_ERROR "Set SILICA_LEVILAMINA_DIR to a LeviLamina source checkout.")
endif()
if(NOT SILICA_LL_SDK_DIR)
    message(FATAL_ERROR "Set SILICA_LL_SDK_DIR to the LeviLamina SDK output directory.")
endif()
if(NOT SILICA_XMAKE_PACKAGES_DIR)
    message(FATAL_ERROR "Set SILICA_XMAKE_PACKAGES_DIR to the xmake package cache root.")
endif()

set(SILICA_SDK_INCLUDE_DIRS
    "${SILICA_LEVILAMINA_DIR}/src"
    "${SILICA_LEVILAMINA_DIR}/src-client"
    "${SILICA_LL_SDK_DIR}/include")
foreach(dir IN LISTS SILICA_SDK_INCLUDE_DIRS)
    if(NOT IS_DIRECTORY "${dir}")
        message(FATAL_ERROR "LeviLamina include directory not found: ${dir}")
    endif()
endforeach()

# Headers from the LeviLamina SDK pull these header-only dependencies in
# transitively; locate them in the xmake package cache instead of hardcoding
# absolute paths.
set(SILICA_XMAKE_PACKAGES
    ctre
    concurrentqueue
    debug_assert
    entt
    expected-lite
    fmt
    glm
    gsl
    leveldb
    magic_enum
    nlohmann_json
    parallel-hashmap
    pcg_cpp
    pfr
    rapidjson
    stb
    type_safe)
set(SILICA_PACKAGE_INCLUDE_DIRS "")
foreach(package IN LISTS SILICA_XMAKE_PACKAGES)
    file(GLOB package_include_dirs
        LIST_DIRECTORIES true
        "${SILICA_XMAKE_PACKAGES_DIR}/*/${package}/*/*/include")
    if(NOT package_include_dirs)
        message(FATAL_ERROR
            "Package '${package}' was not found under ${SILICA_XMAKE_PACKAGES_DIR}.")
    endif()
    list(GET package_include_dirs 0 package_include_dir)
    list(APPEND SILICA_PACKAGE_INCLUDE_DIRS "${package_include_dir}")
    # The SDK includes these two by bare file name.
    if(package STREQUAL "concurrentqueue"
       AND IS_DIRECTORY "${package_include_dir}/concurrentqueue/moodycamel")
        list(APPEND SILICA_PACKAGE_INCLUDE_DIRS
            "${package_include_dir}/concurrentqueue/moodycamel")
    endif()
    if(package STREQUAL "stb" AND IS_DIRECTORY "${package_include_dir}/stb")
        list(APPEND SILICA_PACKAGE_INCLUDE_DIRS "${package_include_dir}/stb")
    endif()
endforeach()

add_compile_definitions(
    NOMINMAX
    UNICODE
    _HAS_CXX23=1
    ENTT_PACKED_PAGE=128
    ENTT_SPARSE_PAGE=4096
    ENTT_NO_MIXIN
    FMT_USE_FULL_CACHE_DRAGONBOX=1
    WIN32_LEAN_AND_MEAN
    _AMD64_
    DLL_PLAT_C)

add_compile_options(/utf-8 /EHa)
add_compile_options(/wd4265 /wd4289 /wd4296 /wd5263 /wd4738 /wd5204 /wd4996)
add_compile_options(-Wno-invalid-offsetof -Wno-c++2b-extensions -Wno-microsoft-include)

set(SILICA_LL_LIBRARY "${SILICA_LL_SDK_DIR}/LeviLamina.lib")
if(NOT EXISTS "${SILICA_LL_LIBRARY}")
    message(FATAL_ERROR "LeviLamina.lib not found at ${SILICA_LL_LIBRARY}")
endif()
set(SILICA_FMT_LIBRARY "" CACHE FILEPATH "fmt.lib used by LeviLamina.lib")
if(NOT SILICA_FMT_LIBRARY)
    file(GLOB fmt_libraries "${SILICA_XMAKE_PACKAGES_DIR}/f/fmt/*/*/lib/fmt.lib")
    if(NOT fmt_libraries)
        message(FATAL_ERROR "fmt.lib was not found under ${SILICA_XMAKE_PACKAGES_DIR}.")
    endif()
    list(GET fmt_libraries 0 SILICA_FMT_LIBRARY)
endif()

configure_file(cmake/Version.h.in sdk/include/silica/Version.h @ONLY)
add_library(silica_headers INTERFACE)
target_include_directories(silica_headers INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_BINARY_DIR}/sdk/include"
    ${SILICA_SDK_INCLUDE_DIRS} ${SILICA_PACKAGE_INCLUDE_DIRS})
target_compile_features(silica_headers INTERFACE cxx_std_20)

# Reuse the exact exported implementation in the production DLL and a host
# test DLL. Only the former links the game and installs LL's memory operators.
add_library(silica_core OBJECT
    src/Animation.cpp
    src/Button.cpp
    src/Checkbox.cpp
    src/Container.cpp
    src/Context.cpp
    src/DataStore.cpp
    src/Dropdown.cpp
    src/Expression.cpp
    src/ForEach.cpp
    src/Handlers.cpp
    src/Image.cpp
    src/Input.cpp
    src/Label.cpp
    src/Panel.cpp
    src/Part.cpp
    src/ProgressBar.cpp
    src/Property.cpp
    src/Runtime.cpp
    src/Script.cpp
    src/ScrollView.cpp
    src/SilParser.cpp
    src/Silica.cpp
    src/Slider.cpp
    src/Style.cpp
    src/TextBox.cpp
    src/Tree.cpp
    src/UICompiler.cpp
    src/Widget.cpp
    src/WidgetFactory.cpp)
target_compile_definitions(silica_core PRIVATE SILICA_BUILDING_DLL)
target_link_libraries(silica_core PRIVATE silica_headers)

function(silica_client_mod target)
    target_link_libraries(${target} PRIVATE
        "${SILICA_LL_LIBRARY}" "${SILICA_FMT_LIBRARY}"
        advapi32 DbgHelp kernel32 ole32 runtimeobject shell32 user32 Version)
    target_link_options(${target} PRIVATE /INCREMENTAL:NO /IGNORE:4217)
    set_target_properties(${target} PROPERTIES
        PREFIX "" SUFFIX ".dll"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dist/${target}")
endfunction()

add_library(Silica SHARED src/Mod.cpp src/Renderer.cpp src/Texture.cpp src/ImagePack.cpp)
add_library(Silica::Silica ALIAS Silica)
target_compile_definitions(Silica PRIVATE SILICA_BUILDING_DLL)
target_link_libraries(Silica PRIVATE silica_core PUBLIC silica_headers)
silica_client_mod(Silica)
configure_file(manifest.json dist/Silica/manifest.json COPYONLY)

# Keep the SDK out of the mod directory. Silica.lib is the import library,
# not a static copy of the runtime.
set_target_properties(Silica PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/sdk/lib")
configure_file(cmake/SilicaConfig.cmake sdk/SilicaConfig.cmake COPYONLY)
include(CMakePackageConfigHelpers)
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/sdk/SilicaConfigVersion.cmake"
    COMPATIBILITY ExactVersion)
file(GLOB silica_headers_to_ship CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "include/silica/*.h")
foreach(header IN LISTS silica_headers_to_ship)
    configure_file("${header}" "sdk/${header}" COPYONLY)
endforeach()

install(TARGETS Silica
    RUNTIME DESTINATION Silica COMPONENT Runtime
    ARCHIVE DESTINATION sdk/lib COMPONENT SDK)
install(FILES manifest.json LICENSE DESTINATION Silica COMPONENT Runtime)
install(DIRECTORY include/silica DESTINATION sdk/include COMPONENT SDK FILES_MATCHING PATTERN "*.h")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/sdk/include/silica/Version.h" DESTINATION sdk/include/silica COMPONENT SDK)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/sdk/SilicaConfigVersion.cmake" DESTINATION sdk COMPONENT SDK)
install(FILES cmake/SilicaConfig.cmake README.md README.en.md LICENSE DESTINATION sdk COMPONENT SDK)

if(SILICA_BUILD_TESTS)
    enable_testing()

    # Compile-only check of the public API.
    add_library(silica_api_smoke OBJECT tests/Smoke.cpp)
    target_link_libraries(silica_api_smoke PRIVATE Silica)

    add_library(silica_host SHARED tests/RendererStubs.cpp)
    target_compile_definitions(silica_host PRIVATE SILICA_BUILDING_DLL)
    target_link_libraries(silica_host PRIVATE silica_core PUBLIC silica_headers)

    add_executable(sil_parser_test tests/ParserTest.cpp)
    target_link_libraries(sil_parser_test PRIVATE silica_host)
    add_test(NAME parser COMMAND sil_parser_test)

    add_executable(sil_progress_test tests/ProgressBarTest.cpp)
    target_link_libraries(sil_progress_test PRIVATE silica_host)
    add_test(NAME progress_bar COMMAND sil_progress_test)

    add_executable(sil_file_test tests/FileFallbackTest.cpp)
    target_link_libraries(sil_file_test PRIVATE silica_host)
    add_test(NAME file_fallback COMMAND sil_file_test)

    add_executable(sil_context_test tests/ContextTest.cpp)
    target_link_libraries(sil_context_test PRIVATE silica_host)
    add_test(NAME mod_contexts COMMAND sil_context_test)

    # The tests write and read paths relative to the repository root.
    set_tests_properties(parser file_fallback PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

if(SILICA_BUILD_SILICATEST)
    add_library(SilicaTest SHARED
        SilicaTest/src/main.cpp
        SilicaTest/src/MemoryOperators.cpp
        SilicaTest/src/TestOverlay.cpp)
    target_include_directories(SilicaTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/SilicaTest/src")
    target_link_libraries(SilicaTest PRIVATE Silica::Silica)
    silica_client_mod(SilicaTest)
    configure_file(SilicaTest/manifest.json dist/SilicaTest/manifest.json COPYONLY)
    set(ui_files SilicaTest/ui/panel.sil SilicaTest/ui/logo.png)
    foreach(asset IN LISTS ui_files)
        configure_file("${asset}" "dist/${asset}" COPYONLY)
    endforeach()
    install(TARGETS SilicaTest RUNTIME DESTINATION SilicaTest COMPONENT Demo)
    install(FILES SilicaTest/manifest.json LICENSE DESTINATION SilicaTest COMPONENT Demo)
    install(FILES ${ui_files} DESTINATION SilicaTest/ui COMPONENT Demo)
endif()

# Each component already installs into its own top-level directory.
set(CPACK_GENERATOR ZIP)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/packages/${PROJECT_VERSION}")
set(CPACK_ARCHIVE_RUNTIME_FILE_NAME "Silica-${PROJECT_VERSION}-windows-x64")
set(CPACK_ARCHIVE_SDK_FILE_NAME "Silica-SDK-${PROJECT_VERSION}-windows-x64")
set(CPACK_ARCHIVE_DEMO_FILE_NAME "SilicaTest-${PROJECT_VERSION}-windows-x64")
include(CPack)
