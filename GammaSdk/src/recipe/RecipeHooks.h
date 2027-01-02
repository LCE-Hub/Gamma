#pragma once
#include "../core/SdkState.h"
class GameRenderer;
void SdkSetRecipesStaticCtorOriginal(void* fn);
void SdkSetGameRendererRenderOriginal(void* fn);
void SdkHookedRecipesStaticCtor();
void SdkHookedGameRendererRender(GameRenderer* self, float a, bool bFirst);
void SdkApplyRecipeHandlers();
void SdkRegisterRecipeHandler(void (*handler)(void*));
