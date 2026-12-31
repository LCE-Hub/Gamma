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
		if (api.GetModDirectory)
		{
			return api.GetModDirectory();
		}
		return api.Host && api.Host->ModDirectory ? api.Host->ModDirectory : "";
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
