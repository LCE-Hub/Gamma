#pragma once
#include "../../stdafx.h"
void SdkSetPopulateMenuOriginal(void* fn);
void SdkHookedPopulateMenu(void* self, void* menu, int dynamicIndex, unsigned int page);
