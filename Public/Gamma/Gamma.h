#pragma once
#include <windows.h>
#include <cstdint>
#ifdef GAMMA_EXPORTS
#define GAMMA_API __declspec(dllexport)
#else
#define GAMMA_API __declspec(dllimport)
#endif
#define GAMMA_HOST_VERSION 1
#define GAMMA_MOD_EXPORT extern "C" __declspec(dllexport)
struct GammaHost
{
	uint32_t Version;
	uint32_t Size;
	void* (*Resolve)(const char* name);
	void* (*ResolveMethod)(const char* className, const char* methodName);
	void* (*ResolveSignature)(const char* fragment);
	void* (*Hook)(const char* className, const char* methodName, void* detour, void** original);
	bool (*Unhook)(void* target);
	void (*Log)(const char* format, ...);
	const char* BaseDirectory;
	const char* ModDirectory;
	void* (*GetModModule)(const char* name);
	void* (*GetModExport)(const char* modName, const char* exportName);
	bool (*LoadMod)(const char* name);
};

typedef void (*GammaModLoadFn)(const GammaHost* host);
typedef void (*GammaModUnloadFn)();
extern "C" GAMMA_API void GammaGetHost(GammaHost* host);
extern "C" GAMMA_API HANDLE GammaGetInitEvent();
