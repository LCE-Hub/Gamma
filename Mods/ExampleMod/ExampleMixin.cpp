#include "stdafx.h"
#include "ExampleHooks.h"
GAMMA_MIXIN(ExampleMixin)
	GAMMA_MIXIN_METHOD(Minecraft, main, &HookedMain)
	GAMMA_MIXIN_METHOD(GameRenderer, render, &HookedRender)
	GAMMA_MIXIN_METHOD(Minecraft, tick, &HookedTick)
GAMMA_MIXIN_END(ExampleMixin)
