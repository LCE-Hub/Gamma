#pragma once
#include "../core.h"
namespace GammaSdk
{
	class Registry
	{
	public:
		static void RegisterSimpleBlock(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId, int baseItemType, int baseMaterial)
		{
			Api& api = GetApi();
			typedef void (*Fn)(int, const wchar_t*, unsigned int, unsigned int, int, int);
			static Fn fn = nullptr;
			if (!fn && api.Host && api.Host->GetModExport)
			{
				fn = reinterpret_cast<Fn>(api.Host->GetModExport("GammaSDK", "GammaSDK_RegisterSimpleBlockEx"));
			}
			if (fn)
			{
				fn(id, textureName, descriptionId, useDescriptionId, baseItemType, baseMaterial);
			}
		}

		static void RegisterSimpleBlock(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId)
		{
			Api& api = GetApi();
			typedef void (*Fn)(int, const wchar_t*, unsigned int, unsigned int);
			static Fn fn = nullptr;
			if (!fn && api.Host && api.Host->GetModExport)
			{
				fn = reinterpret_cast<Fn>(api.Host->GetModExport("GammaSDK", "GammaSDK_RegisterSimpleBlock"));
			}
			if (fn)
			{
				fn(id, textureName, descriptionId, useDescriptionId);
			}
		}
	};
}
