#pragma once
#include "core.h"
namespace GammaSdk
{
	class ModInitializer
	{
	public:
		virtual ~ModInitializer() = default;
		virtual void onInitialize() = 0;
		virtual void onShutdown() {}
	};
}

#define GAMMA_SDK_REGISTER_MOD(ModClass) static ModClass g_gammaSdkMod; GAMMA_MOD_EXPORT void GammaModLoad(const GammaHost* host) { GAMMA_SDK_INIT(host); g_gammaSdkMod.onInitialize(); } GAMMA_MOD_EXPORT void GammaModUnload() { g_gammaSdkMod.onShutdown(); GAMMA_SDK_SHUTDOWN(); }
