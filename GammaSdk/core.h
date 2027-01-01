#pragma once
#include "../Public/Gamma/Gamma.h"
#include "../Public/Gamma/Mixin.h"
#include <cstdarg>
#include <cstdio>
namespace GammaSdk
{
	typedef const GammaHost* (*GetHostFn)();
	typedef void (*LogFn)(const char* message);
	typedef const char* (*GetDirectoryFn)();
	typedef void* (*ResolveFn)(const char* name);
	typedef void* (*ResolveMethodFn)(const char* className, const char* methodName);
	typedef void* (*ResolveSignatureFn)(const char* fragment);
	typedef void* (*HookFn)(const char* className, const char* methodName, void* detour, void** original);
	typedef bool (*UnhookFn)(void* target);
	typedef bool (*IsModLoadedFn)(const char* name);
	typedef void* (*GetModFn)(const char* name);
	typedef void* (*GetModExportFn)(const char* modName, const char* exportName);
	typedef bool (*LoadModFn)(const char* name);
	typedef bool (*I18nLoadFileFn)(const char* path);
	typedef bool (*I18nLoadModLocaleFn)(const char* modDir, const char* lang);
	typedef const char* (*I18nTranslateFn)(const char* key);
	typedef bool (*I18nHasFn)(const char* key);
	typedef void (*I18nClearFn)();
	typedef void (*I18nRegisterStringFn)(int id, const wchar_t* value);
	typedef void (*I18nRegisterStringUtf8Fn)(int id, const char* value);
	typedef const wchar_t* (*I18nGetStringFn)(int id);
	typedef int (*I18nGetIdFn)(const char* key);
	typedef const char* (*I18nGetGameLanguageFn)();
	typedef const char* (*I18nTranslateIdFn)(int id);
	struct Api
	{
		const GammaHost* Host = nullptr;
		GetHostFn GetHost = nullptr;
		LogFn LogMessage = nullptr;
		GetDirectoryFn GetBaseDirectory = nullptr;
		GetDirectoryFn GetModDirectory = nullptr;
		ResolveFn Resolve = nullptr;
		ResolveMethodFn ResolveMethod = nullptr;
		ResolveSignatureFn ResolveSignature = nullptr;
		HookFn Hook = nullptr;
		UnhookFn Unhook = nullptr;
		IsModLoadedFn IsModLoaded = nullptr;
		GetModFn GetMod = nullptr;
		GetModExportFn GetModExport = nullptr;
		LoadModFn LoadMod = nullptr;
		I18nLoadFileFn I18nLoadFile = nullptr;
		I18nLoadModLocaleFn I18nLoadModLocale = nullptr;
		I18nTranslateFn I18nTranslate = nullptr;
		I18nHasFn I18nHas = nullptr;
		I18nClearFn I18nClear = nullptr;
		I18nRegisterStringFn I18nRegisterString = nullptr;
		I18nRegisterStringUtf8Fn I18nRegisterStringUtf8 = nullptr;
		I18nGetStringFn I18nGetString = nullptr;
		I18nGetIdFn I18nGetId = nullptr;
		I18nGetGameLanguageFn I18nGetGameLanguage = nullptr;
		I18nTranslateIdFn I18nTranslateId = nullptr;
	};

	inline Api& GetApi()
	{
		static Api api;
		return api;
	}

	inline void Init(const GammaHost* host)
	{
		Api& api = GetApi();
		api = Api();
		api.Host = host;
		if (!host)
		{
			return;
		}
		if (host->LoadMod)
		{
			host->LoadMod("GammaSDK");
		}
		if (host->GetModExport)
		{
			api.GetHost = reinterpret_cast<GetHostFn>(host->GetModExport("GammaSDK", "GammaSDK_GetHost"));
			api.LogMessage = reinterpret_cast<LogFn>(host->GetModExport("GammaSDK", "GammaSDK_Log"));
			api.GetBaseDirectory = reinterpret_cast<GetDirectoryFn>(host->GetModExport("GammaSDK", "GammaSDK_GetBaseDirectory"));
			api.GetModDirectory = reinterpret_cast<GetDirectoryFn>(host->GetModExport("GammaSDK", "GammaSDK_GetModDirectory"));
			api.Resolve = reinterpret_cast<ResolveFn>(host->GetModExport("GammaSDK", "GammaSDK_Resolve"));
			api.ResolveMethod = reinterpret_cast<ResolveMethodFn>(host->GetModExport("GammaSDK", "GammaSDK_ResolveMethod"));
			api.ResolveSignature = reinterpret_cast<ResolveSignatureFn>(host->GetModExport("GammaSDK", "GammaSDK_ResolveSignature"));
			api.Hook = reinterpret_cast<HookFn>(host->GetModExport("GammaSDK", "GammaSDK_Hook"));
			api.Unhook = reinterpret_cast<UnhookFn>(host->GetModExport("GammaSDK", "GammaSDK_Unhook"));
			api.IsModLoaded = reinterpret_cast<IsModLoadedFn>(host->GetModExport("GammaSDK", "GammaSDK_IsModLoaded"));
			api.GetMod = reinterpret_cast<GetModFn>(host->GetModExport("GammaSDK", "GammaSDK_GetMod"));
			api.GetModExport = reinterpret_cast<GetModExportFn>(host->GetModExport("GammaSDK", "GammaSDK_GetModExport"));
			api.LoadMod = reinterpret_cast<LoadModFn>(host->GetModExport("GammaSDK", "GammaSDK_LoadMod"));
			api.I18nLoadFile = reinterpret_cast<I18nLoadFileFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nLoadFile"));
			api.I18nLoadModLocale = reinterpret_cast<I18nLoadModLocaleFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nLoadModLocale"));
			api.I18nTranslate = reinterpret_cast<I18nTranslateFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nTranslate"));
			api.I18nHas = reinterpret_cast<I18nHasFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nHas"));
			api.I18nClear = reinterpret_cast<I18nClearFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nClear"));
			api.I18nRegisterString = reinterpret_cast<I18nRegisterStringFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nRegisterString"));
			api.I18nRegisterStringUtf8 = reinterpret_cast<I18nRegisterStringUtf8Fn>(host->GetModExport("GammaSDK", "GammaSDK_I18nRegisterStringUtf8"));
			api.I18nGetString = reinterpret_cast<I18nGetStringFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nGetString"));
			api.I18nGetId = reinterpret_cast<I18nGetIdFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nGetId"));
			api.I18nGetGameLanguage = reinterpret_cast<I18nGetGameLanguageFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nGetGameLanguage"));
			api.I18nTranslateId = reinterpret_cast<I18nTranslateIdFn>(host->GetModExport("GammaSDK", "GammaSDK_I18nTranslateId"));
		}
		Gamma::InstallMixins(host);
	}

	inline void Shutdown()
	{
		Gamma::UninstallMixins();
		GetApi() = Api();
	}

	inline const GammaHost* Host()
	{
		return GetApi().Host;
	}

	inline void Log(const char* format, ...)
	{
		char buffer[2048] = {};
		va_list args = {};
		va_start(args, format);
		vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
		va_end(args);
		Api& api = GetApi();
		if (api.LogMessage)
		{
			api.LogMessage(buffer);
			return;
		}
		if (api.Host && api.Host->Log)
		{
			api.Host->Log("%s", buffer);
		}
	}

	inline const char* GetBaseDirectory()
	{
		Api& api = GetApi();
		if (api.GetBaseDirectory)
		{
			return api.GetBaseDirectory();
		}
		return api.Host && api.Host->BaseDirectory ? api.Host->BaseDirectory : "";
	}

	inline const char* GetModDirectory()
	{
		Api& api = GetApi();
		if (api.Host && api.Host->ModDirectory && *api.Host->ModDirectory)
		{
			return api.Host->ModDirectory;
		}
		if (api.GetModDirectory)
		{
			return api.GetModDirectory();
		}
		return "";
	}

	inline void* Resolve(const char* name)
	{
		Api& api = GetApi();
		if (api.Resolve)
		{
			return api.Resolve(name);
		}
		return api.Host && api.Host->Resolve ? api.Host->Resolve(name) : nullptr;
	}

	inline void* ResolveMethod(const char* className, const char* methodName)
	{
		Api& api = GetApi();
		if (api.ResolveMethod)
		{
			return api.ResolveMethod(className, methodName);
		}
		return api.Host && api.Host->ResolveMethod ? api.Host->ResolveMethod(className, methodName) : nullptr;
	}

	inline void* ResolveSignature(const char* fragment)
	{
		Api& api = GetApi();
		if (api.ResolveSignature)
		{
			return api.ResolveSignature(fragment);
		}
		return api.Host && api.Host->ResolveSignature ? api.Host->ResolveSignature(fragment) : nullptr;
	}

	inline void* Hook(const char* className, const char* methodName, void* detour, void** original = nullptr)
	{
		Api& api = GetApi();
		if (api.Hook)
		{
			return api.Hook(className, methodName, detour, original);
		}
		return api.Host && api.Host->Hook ? api.Host->Hook(className, methodName, detour, original) : nullptr;
	}

	inline bool Unhook(void* target)
	{
		Api& api = GetApi();
		if (api.Unhook)
		{
			return api.Unhook(target);
		}
		return api.Host && api.Host->Unhook ? api.Host->Unhook(target) : false;
	}

	inline bool IsModLoaded(const char* name)
	{
		Api& api = GetApi();
		if (api.IsModLoaded)
		{
			return api.IsModLoaded(name);
		}
		return api.Host && api.Host->GetModModule ? api.Host->GetModModule(name) != nullptr : false;
	}

	inline void* GetMod(const char* name)
	{
		Api& api = GetApi();
		if (api.GetMod)
		{
			return api.GetMod(name);
		}
		return api.Host && api.Host->GetModModule ? api.Host->GetModModule(name) : nullptr;
	}

	inline void* GetModExport(const char* modName, const char* exportName)
	{
		Api& api = GetApi();
		if (api.GetModExport)
		{
			return api.GetModExport(modName, exportName);
		}
		return api.Host && api.Host->GetModExport ? api.Host->GetModExport(modName, exportName) : nullptr;
	}

	template <typename T>
	inline T GetModExport(const char* modName, const char* exportName)
	{
		return reinterpret_cast<T>(GetModExport(modName, exportName));
	}

	inline bool LoadMod(const char* name)
	{
		Api& api = GetApi();
		if (api.LoadMod)
		{
			return api.LoadMod(name);
		}
		return api.Host && api.Host->LoadMod ? api.Host->LoadMod(name) : false;
	}

	namespace I18n
	{
		inline bool LoadFile(const char* path)
		{
			Api& api = GetApi();
			return api.I18nLoadFile ? api.I18nLoadFile(path) : false;
		}

		inline bool LoadModLocale(const char* modDir, const char* lang)
		{
			Api& api = GetApi();
			return api.I18nLoadModLocale ? api.I18nLoadModLocale(modDir, lang) : false;
		}

		inline bool Load(const char* lang)
		{
			const char* modDir = GetModDirectory();
			return LoadModLocale(modDir, lang);
		}

		inline const char* Get(const char* key)
		{
			Api& api = GetApi();
			if (api.I18nTranslate)
			{
				return api.I18nTranslate(key);
			}
			return key ? key : "";
		}

		inline const char* Get(int id)
		{
			Api& api = GetApi();
			if (api.I18nTranslateId)
			{
				return api.I18nTranslateId(id);
			}
			return "";
		}

		inline bool Has(const char* key)
		{
			Api& api = GetApi();
			return api.I18nHas ? api.I18nHas(key) : false;
		}

		inline void Clear()
		{
			Api& api = GetApi();
			if (api.I18nClear)
			{
				api.I18nClear();
			}
		}

		inline void RegisterString(int id, const wchar_t* value)
		{
			Api& api = GetApi();
			if (api.I18nRegisterString)
			{
				api.I18nRegisterString(id, value);
			}
		}

		inline void RegisterStringUtf8(int id, const char* value)
		{
			Api& api = GetApi();
			if (api.I18nRegisterStringUtf8)
			{
				api.I18nRegisterStringUtf8(id, value);
			}
		}

		inline const wchar_t* GetString(int id)
		{
			Api& api = GetApi();
			return api.I18nGetString ? api.I18nGetString(id) : nullptr;
		}

		inline int GetId(const char* key)
		{
			Api& api = GetApi();
			return api.I18nGetId ? api.I18nGetId(key) : -1;
		}

		inline const char* GetGameLanguage()
		{
			Api& api = GetApi();
			return api.I18nGetGameLanguage ? api.I18nGetGameLanguage() : "en_us";
		}

		inline bool LoadGameLocale()
		{
			const char* modDir = GetModDirectory();
			return LoadModLocale(modDir, GetGameLanguage());
		}

		inline bool Load()
		{
			return LoadGameLocale();
		}
	}
}

#define GAMMA_SDK_INIT(host) ::GammaSdk::Init(host)
#define GAMMA_SDK_SHUTDOWN() ::GammaSdk::Shutdown()
#define GammaSdkLog(...) ::GammaSdk::Log(__VA_ARGS__)
#define GammaSdkResolve(name) ::GammaSdk::Resolve(name)
#define GammaSdkResolveMethod(className, methodName) ::GammaSdk::ResolveMethod(className, methodName)
#define GammaSdkResolveSignature(fragment) ::GammaSdk::ResolveSignature(fragment)
#define GammaSdkHook(className, methodName, detour, original) ::GammaSdk::Hook(className, methodName, detour, original)
#define GammaSdkUnhook(target) ::GammaSdk::Unhook(target)
#define GammaSdkIsModLoaded(name) ::GammaSdk::IsModLoaded(name)
#define GammaSdkGetMod(name) ::GammaSdk::GetMod(name)
#define GammaSdkLoadMod(name) ::GammaSdk::LoadMod(name)
#define GammaSdkBaseDir() ::GammaSdk::GetBaseDirectory()
#define GammaSdkModDir() ::GammaSdk::GetModDirectory()
#define GammaSdkGetHost() ::GammaSdk::Host()
#define IDS(name) (::GammaSdk::I18n::GetId(#name))
#define IDS_(name) (::GammaSdk::I18n::Get(IDS(name)))
