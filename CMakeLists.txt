cmake_minimum_required(VERSION 3.20)
project(LibraryWalk VERSION 1.0.0 LANGUAGES C CXX)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Library Walk requires a 64-bit Windows MSVC toolchain.")
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 3.4 CONFIG QUIET)
if(NOT TARGET glfw)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glfw
        URL https://codeload.github.com/glfw/glfw/zip/refs/tags/3.4
        URL_HASH SHA256=a133ddc3d3c66143eba9035621db8e0bcf34dba1ee9514a9e23e96afd39fd57a
    )
    FetchContent_MakeAvailable(glfw)
endif()

add_executable(LibraryWalk
    src/main.cpp src/Furnishings.cpp src/Geometry.cpp src/HelpOverlay.cpp
    src/Laptop.cpp src/Library.cpp src/Renderer.cpp lib/glad/gl.c
)
target_compile_features(LibraryWalk PRIVATE cxx_std_17)
target_compile_options(LibraryWalk PRIVATE /utf-8)
target_compile_definitions(LibraryWalk PRIVATE
    NOMINMAX WIN32_LEAN_AND_MEAN GLFW_INCLUDE_NONE UNICODE _UNICODE
)
target_include_directories(LibraryWalk PRIVATE lib)
target_link_libraries(LibraryWalk PRIVATE glfw OpenGL::GL)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT LibraryWalk)

# Recopy changed assets on every build, even if the executable did not relink.
add_custom_target(LibraryResources ALL
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:LibraryWalk>/assets"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:LibraryWalk>/shaders"
    DEPENDS LibraryWalk
    VERBATIM
)
install(TARGETS LibraryWalk RUNTIME DESTINATION .)
install(DIRECTORY assets shaders docs DESTINATION .)
install(FILES README.md THIRD_PARTY_NOTICES.txt DESTINATION .)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME usage COMMAND LibraryWalk --help)
    set_tests_properties(usage PROPERTIES PASS_REGULAR_EXPRESSION "Library Walk")
    add_test(NAME reject_bad_view COMMAND LibraryWalk --view 14)
    set_tests_properties(reject_bad_view PROPERTIES
        PASS_REGULAR_EXPRESSION "View must be between 0 and 13")
    add_test(NAME render_rain COMMAND LibraryWalk --view 13 --weather rain
             --screenshot "${CMAKE_CURRENT_BINARY_DIR}/test/rain.bmp")
    set_tests_properties(render_rain PROPERTIES
        PASS_REGULAR_EXPRESSION "Saved rain.bmp" LABELS "graphics" TIMEOUT 90)
endif()
