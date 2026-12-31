gamma_add_mod(ExampleMod
  GAME_SOURCE_DIR "${GAMMA_GAME_SOURCE_DIR}"
  OUTPUT_DIR "${GAMMA_OUTPUT_DIR}/Windows64/Mods/ExampleMod"
  SOURCES
    stdafx.h
    ExampleMod.cpp
    ExampleState.h
    ExampleState.cpp
    ExampleHooks.h
    ExampleHooks.cpp
    ExampleMixin.cpp
  INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}"
)
