cmake_minimum_required(VERSION 3.20)
project(Gamma LANGUAGES C CXX)
set(GAMMA_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
option(GAMMA_BUILD_LOADER "Build the Gamma loader DLL" ON)
option(GAMMA_BUILD_EXAMPLE_MOD "Build the bundled ExampleMod" OFF)
option(GAMMA_BUILD_SDK "Build the Gamma SDK mod" ON)
set(GAMMA_GAME_SOURCE_DIR "${GAME_SOURCE_DIR}" CACHE PATH "Path to the LCE fork source")
set(GAMMA_OUTPUT_DIR "${GAMMA_OUTPUT_DIR}" CACHE PATH "Output directory for built Gamma bins")
set(GAMMA_LOADER_NAME "Minecraft.Client.Extra" CACHE STRING "Output name of the Gamma loader DLL")
include("${GAMMA_SOURCE_DIR}/cmake/GammaMod.cmake")
add_compile_definitions(
  _WIN64
  _AMD64_
  WIN32_LEAN_AND_MEAN
  _CRT_NON_CONFORMING_SWPRINTFS
  _CRT_SECURE_NO_WARNINGS
  _HAS_STD_BYTE=0
  _LARGE_WORLDS
  _DEBUG_MENUS_ENABLED
)

if(MSVC)
  add_compile_options(/EHsc /GR /W0)
else()
  add_compile_options(-fms-compatibility -fms-extensions -w)
endif()
add_library(MinHook STATIC
  ThirdParty/minhook/src/buffer.c
  ThirdParty/minhook/src/hde/hde64.c
  ThirdParty/minhook/src/hook.c
  ThirdParty/minhook/src/trampoline.c
)
target_include_directories(MinHook
  PUBLIC "${GAMMA_SOURCE_DIR}/ThirdParty/minhook/include"
  PRIVATE "${GAMMA_SOURCE_DIR}/ThirdParty/minhook/src"
)

if(GAMMA_BUILD_LOADER)
  add_library(Gamma SHARED
    stdafx.h
    Gamma.h
    Gamma.cpp
    Common/Path.h
    Common/Path.cpp
    Sym/SymDatabase.h
    Sym/SymDatabase.cpp
    Sym/SymGenerator.h
    Sym/SymGenerator.cpp
    Hook/Hook.h
    Hook/Hook.cpp
    Mod/Mod.h
    Mod/Mod.cpp
    Mod/ModLoader.h
    Mod/ModLoader.cpp
    Windows64/Windows64_Gamma.cpp
  )
  set_target_properties(Gamma PROPERTIES
    PREFIX ""
    OUTPUT_NAME "${GAMMA_LOADER_NAME}"
    WIN32_EXECUTABLE FALSE
  )
  target_include_directories(Gamma PRIVATE "${GAMMA_SOURCE_DIR}")
  target_compile_definitions(Gamma PRIVATE GAMMA_EXPORTS)
  target_link_libraries(Gamma PRIVATE MinHook dbghelp)
  if(GAMMA_OUTPUT_DIR)
    add_custom_command(TARGET Gamma POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Gamma>" "${GAMMA_OUTPUT_DIR}/${GAMMA_LOADER_NAME}.dll"
    )
  endif()
endif()

if(GAMMA_BUILD_SDK)
  add_subdirectory(GammaSdk)
endif()
if(GAMMA_BUILD_EXAMPLE_MOD)
  add_subdirectory(Mods/ExampleMod)
endif()
