cmake_minimum_required(VERSION 3.5)
# macOS: universal binary, 11.0+ (must be set before project()). Ignored elsewhere.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
project(YSFLIGHT)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(WIN32)
set(ZLIB_LIBRARY "C:\\Users\\Violet\\vcpkg\\installed\\x64-windows\\lib\\zlib.lib")
set(ZLIB_INCLUDE_DIR "C:\\Users\\Violet\\vcpkg\\installed\\x64-windows\\include")
endif()

# R36S handheld port (therooftopprinz).  Linux only, both OFF by default; a default
# build (Windows, macOS, Linux X11/GLX) is not affected by either option.
#   YSFLIGHT_USE_SDL       SDL2 window and game-pad backend (ysce_public fssimplewindow/sdl)
#                          plus the handheld control behaviour.  Defines YSFLIGHT_USE_SDL.
#   YSFLIGHT_NATIVE_GLES2  Native EGL/GLES2 renderer for the R36S (Mali-G31).  Implies
#                          YSFLIGHT_USE_SDL.  Defines YS_USE_OPENGL_ES2 (-> YS_GL_ES2).
option(YSFLIGHT_USE_SDL "Use SDL2 window backend instead of X11/GLX (Linux only)" OFF)
option(YSFLIGHT_NATIVE_GLES2 "Build the Linux SDL GL2 renderer directly against EGL/GLES2" OFF)
if(YSFLIGHT_NATIVE_GLES2)
	if(NOT UNIX OR APPLE)
		message(FATAL_ERROR "YSFLIGHT_NATIVE_GLES2 currently supports Linux only")
	endif()
	set(YSFLIGHT_USE_SDL ON CACHE BOOL "Use SDL2 window backend instead of X11/GLX (Linux only)" FORCE)
	set(YS_OPENGL_VERSION "OpenGLES2")
	add_compile_definitions(YS_USE_OPENGL_ES2)
endif()
if(YSFLIGHT_USE_SDL)
	if(NOT UNIX OR APPLE OR ANDROID)
		message(FATAL_ERROR "YSFLIGHT_USE_SDL currently supports Linux only")
	endif()
	add_compile_definitions(YSFLIGHT_USE_SDL)
endif()

if (MSVC)
  add_compile_definitions(
    _CRT_SECURE_CPP_OVERLOAD_STANDARD_NAMES
    _CRT_SECURE_CPP_OVERLOAD_STANDARD_NAMES_COUNT
    _CRT_SECURE_NO_WARNINGS
  )
endif()

if(NOT "${CMAKE_SYSTEM_NAME}" STREQUAL "WindowsStore" AND NOT ANDROID)
	set(BUILD_YSFLIGHT_CONSOLE_SERVER 1)
endif()



if("${CMAKE_SYSTEM_NAME}" STREQUAL "WindowsStore")
	add_definitions(-DYS_IS_UNIVERSAL_WINDOWS_APP)
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /ZW")
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /ZW")
endif()
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg.json)


include_directories(${CMAKE_CURRENT_SOURCE_DIR})

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../ysce_public/src)
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ysce_public/src public)
else()
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../ysce_public/src public)
endif()

add_subdirectory(common)
add_subdirectory(config)
add_subdirectory(platform/common)
add_subdirectory(filename)
add_subdirectory(dynamics)
add_subdirectory(autopilot)
add_subdirectory(pathplanning)
add_subdirectory(externalconsole)
add_subdirectory(util)
add_subdirectory(vehicle)
add_subdirectory(scenery)
add_subdirectory(ysjoystick/src)
set(ysflight_filename_INCLUDE_DIR ${ysflight_filename_INCLUDE_DIR} PARENT_SCOPE)

add_subdirectory(graphics/common)
if(NOT YSFLIGHT_NATIVE_GLES2)
	add_subdirectory(graphics/gl)
endif()
add_subdirectory(graphics/gl2.0)
add_subdirectory(graphics/null)

if(ysd3d9_EXIST)
	add_subdirectory(graphics/d3d9)
endif()

if(MSVC)
	add_subdirectory(platform/win32)
	add_subdirectory(sounddll/win32)
	add_subdirectory(voicedll/generic)
elseif(ANDROID)
	add_subdirectory(platform/android)
elseif(APPLE)
	add_subdirectory(platform/macosx)
	add_subdirectory(sounddll/macosx)
	add_subdirectory(voicedll/generic)
elseif(UNIX)
	add_subdirectory(platform/linux)
	add_subdirectory(sounddll/linux-alsa)
	add_subdirectory(sounddll/linux-pulseaudio)
	add_subdirectory(voicedll/generic)
else()
	add_subdirectory(voicedll/generic)
endif()


if(BUILD_YSFLIGHT_CONSOLE_SERVER)
	add_subdirectory(platform/nownd)
endif()


add_subdirectory(core)
add_subdirectory(ui)
add_subdirectory(gui)

add_subdirectory(main)
if(NOT YSFLIGHT_USE_SDL)
	# Not built for the handheld port: the console server links fssimplenowindow,
	# which collides with the SDL2 fssimplewindow that platform/linux pulls in, and
	# the *_nownd libraries are not built for OpenGL ES 2.
	add_subdirectory(main_consvr)
endif()
if(NOT YSFLIGHT_NATIVE_GLES2)
	add_subdirectory(main_demoOnly)
endif()
