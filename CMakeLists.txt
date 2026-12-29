set(PROJECT_NAME perEngine)

cmake_minimum_required(VERSION 3.5)
project(${PROJECT_NAME})

option(SHARED_TARGETS_LIBS "type compile libs for engine" ON)
option(ENGINE_BUILD_SHARED "type build engine" ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE per_sources CONFIGURE_DEPENDS src/*.cpp)
#file(GLOB_RECURSE per_modules CONFIGURE_DEPENDS src/*.cppm)

if (ENGINE_BUILD_SHARED)
    add_library(${PROJECT_NAME} SHARED ${per_sources})
else ()
    add_library(${PROJECT_NAME} STATIC ${per_sources})
endif ()

#target_sources(${PROJECT_NAME} PRIVATE FILE_SET CXX_MODULES FILES ${per_modules})

target_include_directories(${PROJECT_NAME} INTERFACE src/include)
target_include_directories(${PROJECT_NAME} PRIVATE src)

#=========================== TERMCOLOR ===========================#
target_include_directories(${PROJECT_NAME} PRIVATE libs/termcolor/include)

#=========================== STB ===========================#
target_include_directories(${PROJECT_NAME} PRIVATE libs/stb)

#=========================== VULKAN ===========================#
set(VULKAN_SDK $ENV{VULKAN_SDK} CACHE PATH "Path to the Vulkan SDK")
message(STATUS "VULKAN_SDK: ${VULKAN_SDK}")
find_package(Vulkan REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Vulkan::Vulkan)
target_include_directories(${PROJECT_NAME} PUBLIC ${Vulkan_INCLUDE_DIRS})

target_include_directories(${PROJECT_NAME} PUBLIC "${Vulkan_INCLUDE_DIRS}/slang")

if(MINGW)
    # MinGW умеет напрямую линковаться с slang.dll из папки Bin Vulkan SDK
    target_link_libraries(${PROJECT_NAME} PRIVATE "${Vulkan_INCLUDE_DIRS}/../Bin/slang.dll")
else()
    # Clang (Windows/MSVC target) и MSVC используют slang.lib из папки Lib
    target_link_libraries(${PROJECT_NAME} PRIVATE "${Vulkan_INCLUDE_DIRS}/../Lib/slang.lib")
endif()

#=========================== VMA ===========================#
target_include_directories(${PROJECT_NAME} PUBLIC libs/VulkanMemoryAllocator-Hpp/include)

#=========================== GLFW ===========================#
set(BUILD_SHARED_LIBS ${SHARED_TARGETS_LIBS})
set(GLFW_BUILD_TESTS OFF)
set(GLFW_BUILD_DOCS OFF)
set(GLFW_INSTALL OFF)
set(GLFW_VULKAN_STATIC ON)
add_subdirectory(libs/glfw)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)

#=========================== LUAJIT ===========================#
add_subdirectory(./libs/LuaJIT-2.1)
target_link_libraries(${PROJECT_NAME} PRIVATE libluajit)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/libs/LuaJIT-2.1/src)

#=========================== TOML++ ===========================#
add_subdirectory(./libs/tomlplusplus)
target_link_libraries(${PROJECT_NAME} PRIVATE tomlplusplus::tomlplusplus)
