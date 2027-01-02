gamma_add_mod(GammaSDK
  GAME_SOURCE_DIR "${GAMMA_GAME_SOURCE_DIR}"
  OUTPUT_DIR "${GAMMA_OUTPUT_DIR}/Windows64/Mods/GammaSDK"
  SOURCES
    stdafx.h
    src/GammaSDK.cpp
    src/core/SdkState.h
    src/core/SdkState.cpp
    src/registry/RegistryHooks.h
    src/registry/RegistryHooks.cpp
    src/item/ItemGroupEventsHooks.h
    src/item/ItemGroupEventsHooks.cpp
    src/recipe/RecipeHooks.h
    src/recipe/RecipeHooks.cpp
    src/recipe/FurnaceRecipeHooks.h
    src/recipe/FurnaceRecipeHooks.cpp
    src/i18n/I18n.h
    src/i18n/I18n.cpp
  INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
