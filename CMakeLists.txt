cmake_minimum_required(VERSION 3.16)
project(FrontWheel LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# GLFW source files for the Windows platform.
set(G vendor/GLFW/src)
add_library(glfw STATIC
    ${G}/context.c ${G}/init.c ${G}/input.c ${G}/monitor.c ${G}/platform.c
    ${G}/vulkan.c ${G}/window.c ${G}/egl_context.c ${G}/osmesa_context.c
    ${G}/null_init.c ${G}/null_joystick.c ${G}/null_monitor.c ${G}/null_window.c
    ${G}/win32_init.c ${G}/win32_joystick.c ${G}/win32_module.c
    ${G}/win32_monitor.c ${G}/win32_thread.c ${G}/win32_time.c
    ${G}/win32_window.c ${G}/wgl_context.c)
target_compile_definitions(glfw PRIVATE _GLFW_WIN32 UNICODE _UNICODE)
target_include_directories(glfw PUBLIC vendor/GLFW/include)
target_link_libraries(glfw PUBLIC gdi32 user32 shell32)
add_library(glad STATIC vendor/GLAD/src/glad.c)
target_include_directories(glad PUBLIC vendor/GLAD/include)
add_executable(FrontWheel main.cpp)
target_include_directories(FrontWheel PRIVATE vendor/GLM)
target_link_libraries(FrontWheel PRIVATE glfw glad opengl32)
if(MSVC)
    target_compile_options(FrontWheel PRIVATE /utf-8)
endif()
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT FrontWheel)
