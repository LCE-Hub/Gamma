#include "../stdafx.h"
#include "core/SdkState.h"
#include "registry/RegistryHooks.h"
#include "item/ItemGroupEventsHooks.h"
GAMMA_MIXIN(SdkMixin)
	GAMMA_MIXIN_METHOD(Tile, staticCtor, &SdkHookedTileStaticCtor)
	GAMMA_MIXIN_METHOD(Item, staticCtor, &SdkHookedItemStaticCtor)
GAMMA_MIXIN_END(SdkMixin)
static const GammaHost* g_host = nullptr;
GAMMA_MOD_EXPORT void GammaModLoad(const GammaHost* host)
{
	g_host = host;
	SdkState::Get().SetHost(host);
	Gamma::InstallMixins(host);
	if (host && host->Hook)
	{
		void* original = nullptr;
		if (host->Hook("TabSpec", "IUIScene_CreativeMenu::populateMenu", reinterpret_cast<void*>(&SdkHookedPopulateMenu), &original))
		{
			SdkSetPopulateMenuOriginal(original);
		}
	}
	if (g_host && g_host->Log)
	{
		g_host->Log("GammaSDK: loaded");
	}
}

GAMMA_MOD_EXPORT void GammaModUnload()
{
	Gamma::UninstallMixins();
	SdkState::Get().SetHost(nullptr);
	g_host = nullptr;
}

GAMMA_MOD_EXPORT const GammaHost* GammaSDK_GetHost()
{
	return g_host;
}

GAMMA_MOD_EXPORT void GammaSDK_Log(const char* message)
{
	if (g_host && g_host->Log && message)
	{
		g_host->Log("%s", message);
	}
}

GAMMA_MOD_EXPORT const char* GammaSDK_GetBaseDirectory()
{
	if (!g_host || !g_host->BaseDirectory)
	{
		return "";
	}
	return g_host->BaseDirectory;
}

GAMMA_MOD_EXPORT const char* GammaSDK_GetModDirectory()
{
	if (!g_host || !g_host->ModDirectory)
	{
		return "";
	}
	return g_host->ModDirectory;
}

GAMMA_MOD_EXPORT void* GammaSDK_Resolve(const char* name)
{
	if (!g_host || !g_host->Resolve)
	{
		return nullptr;
	}
	return g_host->Resolve(name);
}

GAMMA_MOD_EXPORT void* GammaSDK_ResolveMethod(const char* className, const char* methodName)
{
	if (!g_host || !g_host->ResolveMethod)
	{
		return nullptr;
	}
	return g_host->ResolveMethod(className, methodName);
}

GAMMA_MOD_EXPORT void* GammaSDK_ResolveSignature(const char* fragment)
{
	if (!g_host || !g_host->ResolveSignature)
	{
		return nullptr;
	}
	return g_host->ResolveSignature(fragment);
}

GAMMA_MOD_EXPORT void* GammaSDK_Hook(const char* className, const char* methodName, void* detour, void** original)
{
	if (!g_host || !g_host->Hook)
	{
		return nullptr;
	}
	return g_host->Hook(className, methodName, detour, original);
}

GAMMA_MOD_EXPORT bool GammaSDK_Unhook(void* target)
{
	if (!g_host || !g_host->Unhook)
	{
		return false;
	}
	return g_host->Unhook(target);
}

GAMMA_MOD_EXPORT bool GammaSDK_IsModLoaded(const char* name)
{
	if (!g_host || !g_host->GetModModule || !name)
	{
		return false;
	}
	return g_host->GetModModule(name) != nullptr;
}

GAMMA_MOD_EXPORT void* GammaSDK_GetMod(const char* name)
{
	if (!g_host || !g_host->GetModModule || !name)
	{
		return nullptr;
	}
	return g_host->GetModModule(name);
}

GAMMA_MOD_EXPORT void* GammaSDK_GetModExport(const char* modName, const char* exportName)
{
	if (!g_host || !g_host->GetModExport || !modName || !exportName)
	{
		return nullptr;
	}
	return g_host->GetModExport(modName, exportName);
}

GAMMA_MOD_EXPORT bool GammaSDK_LoadMod(const char* name)
{
	if (!g_host || !g_host->LoadMod || !name)
	{
		return false;
	}
	return g_host->LoadMod(name);
}

GAMMA_MOD_EXPORT void GammaSDK_RegisterSimpleBlock(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId)
{
	SdkState::Get().RegisterSimpleBlock(id, textureName, descriptionId, useDescriptionId);
	SdkRegisterPendingBlocks();
	SdkRegisterPendingItems();
}

GAMMA_MOD_EXPORT void GammaSDK_AddCreativeEntry(int group, int itemId, int count, int aux)
{
	SdkState::Get().AddCreativeEntry(group, itemId, count, aux);
}

GAMMA_MOD_EXPORT int GammaSDK_GetEntityItemId(void* entityPtr)
{
	if (!entityPtr)
	{
		return 0;
	}
	Entity* entity = reinterpret_cast<Entity*>(entityPtr);
	if (entity->GetType() != eTYPE_ITEMENTITY)
	{
		return 0;
	}
	struct EntityDataAccessor : public Entity
	{
		static std::shared_ptr<SynchedEntityData> Get(Entity* target)
		{
			return static_cast<EntityDataAccessor*>(target)->entityData;
		}
	};
	struct DataItemMirror
	{
		int type;
		int id;
		union { unsigned char value_byte; int value_int; short value_short; float value_float; };
		std::wstring value_wstring;
		std::shared_ptr<ItemInstance> value_itemInstance;
		bool dirty;
	};
	struct SynchedEntityDataMirror
	{
		bool m_isEmpty;
		unsigned char pad[7];
		std::shared_ptr<DataItemMirror> itemsById[32];
		bool m_isDirty;
	};
	std::shared_ptr<SynchedEntityData> data = EntityDataAccessor::Get(entity);
	if (!data)
	{
		return 0;
	}
	SynchedEntityDataMirror* mirror = reinterpret_cast<SynchedEntityDataMirror*>(data.get());
	if (!mirror->itemsById[10])
	{
		return 0;
	}
	std::shared_ptr<ItemInstance> stack = mirror->itemsById[10]->value_itemInstance;
	if (!stack)
	{
		return 0;
	}
	return stack->id;
}
