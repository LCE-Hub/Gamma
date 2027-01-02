#pragma once
void SdkSetFurnaceRecipesStaticCtorOriginal(void* fn);
void SdkHookedFurnaceRecipesStaticCtor();
void SdkApplyFurnaceRecipes();
void SdkRegisterFurnaceRecipeHandler(void (*handler)(void*));
void SdkAddFurnaceRecipe(int inputId, void* result, float experience);
bool SdkRemoveFurnaceRecipe(int inputId);
void* SdkGetFurnaceRecipeResult(int inputId);
bool SdkIsFurnaceItem(int inputId);
float SdkGetFurnaceRecipeValue(int resultId);
int SdkGetItemInstanceId(void* itemInstance);
