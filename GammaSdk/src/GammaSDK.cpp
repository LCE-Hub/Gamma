#include "../stdafx.h"
#include "core/SdkState.h"
#include "registry/RegistryHooks.h"
#include "item/ItemGroupEventsHooks.h"
#include "recipe/RecipeHooks.h"
#include "recipe/FurnaceRecipeHooks.h"
#include "i18n/I18n.h"
#include "Item.h"
#include "StringTable.h"
#include <cstdint>
static StringTable* SdkGetNativeStringTable()
{
	const GammaHost* host = SdkState::Get().GetHost();
	if (!host || !host->ResolveSignature)
	{
		return nullptr;
	}
	const unsigned char* fn = reinterpret_cast<const unsigned char*>(host->ResolveSignature("CMinecraftApp::GetString(int)"));
	if (!fn || fn[0] != 0x48 || fn[1] != 0x8B || fn[2] != 0x15)
	{
		return nullptr;
	}
	int32_t disp = *reinterpret_cast<const int32_t*>(fn + 3);
	StringTable** slot = reinterpret_cast<StringTable**>(const_cast<unsigned char*>(fn + 7 + disp));
	return *slot;
}

static void SdkSyncI18nToStringTable()
{
	const GammaHost* host = SdkState::Get().GetHost();
	if (!host || !host->ResolveSignature)
	{
		return;
	}
	const auto& strings = GammaI18n::Get().GetStrings();
	if (strings.empty())
	{
		return;
	}
	StringTable* table = SdkGetNativeStringTable();
	if (!table)
	{
		return;
	}
	typedef void (*Fn)(StringTable*, int, const std::wstring&);
	static Fn fn = nullptr;
	if (!fn)
	{
		fn = reinterpret_cast<Fn>(host->ResolveSignature("StringTable::registerString(int,class std::basic_string<wchar_t"));
	}
	if (!fn)
	{
		return;
	}
	static StringTable* lastTable = nullptr;
	static size_t registeredCount = 0;
	if (table == lastTable && registeredCount == strings.size())
	{
		return;
	}
	lastTable = table;
	registeredCount = strings.size();
	for (auto it = strings.begin(); it != strings.end(); ++it)
	{
		fn(table, it->first, it->second);
	}
}

GAMMA_MOD_EXPORT void GammaSDK_SyncI18nToStringTable()
{
	SdkSyncI18nToStringTable();
}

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
		void* recipesOriginal = nullptr;
		if (host->Hook("Recipes", "staticCtor", reinterpret_cast<void*>(&SdkHookedRecipesStaticCtor), &recipesOriginal))
		{
			SdkSetRecipesStaticCtorOriginal(recipesOriginal);
		}
		void* furnaceRecipesOriginal = nullptr;
		if (host->Hook("FurnaceRecipes", "staticCtor", reinterpret_cast<void*>(&SdkHookedFurnaceRecipesStaticCtor), &furnaceRecipesOriginal))
		{
			SdkSetFurnaceRecipesStaticCtorOriginal(furnaceRecipesOriginal);
		}
		void* renderOriginal = nullptr;
		if (host->Hook("GameRenderer", "render", reinterpret_cast<void*>(&SdkHookedGameRendererRender), &renderOriginal))
		{
			SdkSetGameRendererRenderOriginal(renderOriginal);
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
	SdkState::Get().RegisterSimpleBlock(id, textureName, descriptionId, useDescriptionId, Item::eBaseItemType_structblock, Item::eMaterial_stone);
	SdkRegisterPendingBlocks();
	SdkRegisterPendingItems();
}

GAMMA_MOD_EXPORT void GammaSDK_RegisterSimpleBlockEx(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId, int baseItemType, int baseMaterial)
{
	SdkState::Get().RegisterSimpleBlock(id, textureName, descriptionId, useDescriptionId, baseItemType, baseMaterial);
	SdkRegisterPendingBlocks();
	SdkRegisterPendingItems();
}

GAMMA_MOD_EXPORT void GammaSDK_AddCreativeEntry(int group, int itemId, int count, int aux)
{
	SdkState::Get().AddCreativeEntry(group, itemId, count, aux);
}

GAMMA_MOD_EXPORT void GammaSDK_RegisterRecipeHandler(void (*handler)(void*))
{
	SdkRegisterRecipeHandler(handler);
}

GAMMA_MOD_EXPORT void GammaSDK_RegisterFurnaceRecipeHandler(void (*handler)(void*))
{
	SdkRegisterFurnaceRecipeHandler(handler);
}

GAMMA_MOD_EXPORT void GammaSDK_AddFurnaceRecipe(int inputId, void* result, float experience)
{
	SdkAddFurnaceRecipe(inputId, result, experience);
}

GAMMA_MOD_EXPORT bool GammaSDK_RemoveFurnaceRecipe(int inputId)
{
	return SdkRemoveFurnaceRecipe(inputId);
}

GAMMA_MOD_EXPORT void* GammaSDK_GetFurnaceRecipeResult(int inputId)
{
	return SdkGetFurnaceRecipeResult(inputId);
}

GAMMA_MOD_EXPORT bool GammaSDK_IsFurnaceItem(int inputId)
{
	return SdkIsFurnaceItem(inputId);
}

GAMMA_MOD_EXPORT float GammaSDK_GetFurnaceRecipeValue(int resultId)
{
	return SdkGetFurnaceRecipeValue(resultId);
}

GAMMA_MOD_EXPORT int GammaSDK_GetItemInstanceId(void* itemInstance)
{
	return SdkGetItemInstanceId(itemInstance);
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

GAMMA_MOD_EXPORT bool GammaSDK_I18nLoadFile(const char* path)
{
	if (!path)
	{
		return false;
	}
	bool result = GammaI18n::Get().LoadLocaleFile(path);
	if (result)
	{
		SdkSyncI18nToStringTable();
	}
	return result;
}

GAMMA_MOD_EXPORT bool GammaSDK_I18nLoadModLocale(const char* modDir, const char* lang)
{
	if (!modDir || !lang)
	{
		return false;
	}
	bool result = GammaI18n::Get().LoadModLocale(modDir, lang);
	if (result)
	{
		SdkSyncI18nToStringTable();
	}
	return result;
}

GAMMA_MOD_EXPORT const char* GammaSDK_I18nTranslate(const char* key)
{
	if (!key)
	{
		return "";
	}
	const char* value = GammaI18n::Get().Translate(key);
	return value ? value : key;
}

GAMMA_MOD_EXPORT bool GammaSDK_I18nHas(const char* key)
{
	if (!key)
	{
		return false;
	}
	return GammaI18n::Get().Translate(key) != nullptr;
}

GAMMA_MOD_EXPORT void GammaSDK_I18nClear()
{
	GammaI18n::Get().Clear();
}

GAMMA_MOD_EXPORT void GammaSDK_I18nRegisterString(int id, const wchar_t* value)
{
	if (!value)
	{
		return;
	}
	GammaI18n::Get().RegisterString(id, value);
	SdkSyncI18nToStringTable();
}

GAMMA_MOD_EXPORT void GammaSDK_I18nRegisterStringUtf8(int id, const char* value)
{
	if (!value)
	{
		return;
	}
	std::string text = value;
	std::wstring wide;
	wide.reserve(text.size());
	for (size_t i = 0; i < text.size(); )
	{
		unsigned char c = (unsigned char)text[i];
		unsigned int cp = 0;
		size_t n = 1;
		if ((c & 0x80) == 0)
		{
			cp = c;
			n = 1;
		}
		else if ((c & 0xE0) == 0xC0 && i + 1 < text.size())
		{
			cp = ((unsigned int)(c & 0x1F) << 6) | (unsigned int)(text[i + 1] & 0x3F);
			n = 2;
		}
		else if ((c & 0xF0) == 0xE0 && i + 2 < text.size())
		{
			cp = ((unsigned int)(c & 0x0F) << 12) | ((unsigned int)(text[i + 1] & 0x3F) << 6) | (unsigned int)(text[i + 2] & 0x3F);
			n = 3;
		}
		else
		{
			cp = c;
			n = 1;
		}
		wide.push_back((wchar_t)cp);
		i += n;
	}
	GammaI18n::Get().RegisterString(id, wide);
	SdkSyncI18nToStringTable();
}

GAMMA_MOD_EXPORT const wchar_t* GammaSDK_I18nGetString(int id)
{
	return GammaI18n::Get().GetString(id);
}

GAMMA_MOD_EXPORT int GammaSDK_I18nGetId(const char* key)
{
	if (!key)
	{
		return -1;
	}
	return GammaI18n::Get().GetOrAssignId(key);
}

GAMMA_MOD_EXPORT const char* GammaSDK_I18nTranslateId(int id)
{
	return GammaI18n::Get().TranslateId(id);
}

GAMMA_MOD_EXPORT const char* GammaSDK_I18nGetGameLanguage()
{
	static const char* codes[] = {
		"en_us",
		"en_us",
		"ja_jp",
		"de_de",
		"fr_fr",
		"es_es",
		"it_it",
		"ko_kr",
		"zh_tw",
		"pt_pt",
		"pt_br",
		"ru_ru",
		"nl_nl",
		"fi_fi",
		"sv_se",
		"da_dk",
		"no_no",
		"pl_pl",
		"tr_tr",
		"es_mx",
		"el_gr"
	};
	unsigned char lang = 0;
	typedef unsigned char (*GetMinecraftLanguageFn)(void*, int);
	if (g_host && g_host->ResolveMethod && g_host->Resolve)
	{
		GetMinecraftLanguageFn fn = reinterpret_cast<GetMinecraftLanguageFn>(g_host->ResolveMethod("CMinecraftApp", "GetMinecraftLanguage"));
		void* appPtr = g_host->Resolve("app");
		if (fn && appPtr)
		{
			lang = fn(appPtr, 0);
		}
	}
	if (lang >= (sizeof(codes) / sizeof(codes[0])))
	{
		lang = 1;
	}
	return codes[lang];
}
