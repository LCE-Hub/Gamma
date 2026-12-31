#pragma once
#include "stdafx.h"
#include "Public/Gamma/Gamma.h"
#include "Sym/SymDatabase.h"
#include "Hook/Hook.h"
#include "Mod/ModLoader.h"
class Gamma
{
public:
	static Gamma& Get();
	bool Initialize(HMODULE gameModule);
	void Shutdown();
	void FillHost(GammaHost* host);
	HANDLE GetInitEvent() const;
	HMODULE GetGameModule() const;
	SymDatabase& GetSymbols();
	Hook& GetHook();
	const std::string& GetBaseDirectory() const;
	static void* Resolve(const char* name);
	static void* ResolveMethod(const char* className, const char* methodName);
	static void* ResolveSignature(const char* fragment);
	static void* HookMethod(const char* className, const char* methodName, void* detour, void** original);
	static bool Unhook(void* target);
	static void* GetModModule(const char* name);
	static void* GetModExport(const char* modName, const char* exportName);
	static bool LoadMod(const char* name);
	static void Log(const char* format, ...);

private:
	Gamma() = default;
	~Gamma() = default;
	static DWORD WINAPI InitializeThread(LPVOID parameter);
	void InitializeWorker();
	bool m_initialized = false;
	HMODULE m_gameModule = nullptr;
	std::string m_baseDirectory;
	SymDatabase m_symbols;
	Hook m_hook;
	ModLoader m_modLoader;
	HANDLE m_initEvent = nullptr;
	HANDLE m_initThread = nullptr;
};
