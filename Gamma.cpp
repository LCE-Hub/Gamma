#include "stdafx.h"
#include "Gamma.h"
#include "Common/Path.h"
#include "LoadHook/Gamma.LoadHook.h"
#include "Sym/SymGenerator.h"
Gamma& Gamma::Get()
{
	static Gamma instance;
	return instance;
}

bool Gamma::Initialize(HMODULE gameModule)
{
	if (m_initialized)
	{
		return true;
	}
	m_gameModule = gameModule ? gameModule : GetModuleHandleA(nullptr);
	m_baseDirectory = Path::GetModuleDirectory(m_gameModule);
	m_initEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
	if (!m_initEvent)
	{
		return false;
	}
	m_initialized = true;
	Log("Gamma: initializing from %s", m_baseDirectory.c_str());
	m_initThread = CreateThread(nullptr, 0, &InitializeThread, this, 0, nullptr);
	if (!m_initThread)
	{
		SetEvent(m_initEvent);
	}
	return true;
}

DWORD WINAPI Gamma::InitializeThread(LPVOID parameter)
{
	Gamma* self = reinterpret_cast<Gamma*>(parameter);
	if (self)
	{
		self->InitializeWorker();
	}
	return 0;
}

void Gamma::InitializeWorker()
{
	std::string symPath = Path::Combine(m_baseDirectory, "sym.gam");
	if (GammaLoadHook::HasGammaSwitch())
	{
		std::string error;
		if (SymGenerator::Generate(m_gameModule, symPath, error))
		{
			Log("Gamma: generated sym.gam");
		}
		else
		{
			Log("Gamma: failed to generate sym.gam: %s", error.c_str());
		}
	}
	if (!Path::Exists(symPath))
	{
		HMODULE gammaModule = GetModuleHandleA("Minecraft.Client.Extra.dll");
		if (!gammaModule)
		{
			gammaModule = GetModuleHandleA("Minecraft.Server.Extra.dll");
		}
		std::string gammaDir = Path::GetModuleDirectory(gammaModule);
		if (!gammaDir.empty())
		{
			std::string fallback = Path::Combine(gammaDir, "sym.gam");
			if (Path::Exists(fallback))
			{
				symPath = fallback;
			}
		}
	}
	if (!m_symbols.Load(symPath, m_gameModule))
	{
		Log("Gamma: failed to load sym.gam from %s", symPath.c_str());
	}
	else
	{
		Log("Gamma: loaded sym.gam with %zu symbols", m_symbols.Size());
		m_modLoader.LoadAll(Path::Combine(Path::Combine(m_baseDirectory, "Windows64"), "Mods")); //neo: Windows64/Mods > mods
	}
	if (m_initEvent)
	{
		SetEvent(m_initEvent);
	}
}

void Gamma::Shutdown()
{
	if (!m_initialized)
	{
		return;
	}
	if (m_initThread)
	{
		WaitForSingleObject(m_initThread, 30000);
		CloseHandle(m_initThread);
		m_initThread = nullptr;
	}
	if (m_initEvent)
	{
		CloseHandle(m_initEvent);
		m_initEvent = nullptr;
	}
	m_modLoader.ShutdownAll();
	m_hook.RemoveAll();
	m_symbols.Clear();
	m_gameModule = nullptr;
	m_initialized = false;
}

void Gamma::FillHost(GammaHost* host)
{
	if (!host)
	{
		return;
	}
	host->Version = GAMMA_HOST_VERSION;
	host->Size = sizeof(GammaHost);
	host->Resolve = &Resolve;
	host->ResolveMethod = &ResolveMethod;
	host->ResolveSignature = &ResolveSignature;
	host->Hook = &HookMethod;
	host->Unhook = &Unhook;
	host->Log = &Log;
	host->BaseDirectory = m_baseDirectory.c_str();
	host->ModDirectory = nullptr;
	host->GetModModule = &GetModModule;
	host->GetModExport = &GetModExport;
	host->LoadMod = &LoadMod;
}

HANDLE Gamma::GetInitEvent() const
{
	return m_initEvent;
}

HMODULE Gamma::GetGameModule() const
{
	return m_gameModule;
}

SymDatabase& Gamma::GetSymbols()
{
	return m_symbols;
}

Hook& Gamma::GetHook()
{
	return m_hook;
}

const std::string& Gamma::GetBaseDirectory() const
{
	return m_baseDirectory;
}

void* Gamma::Resolve(const char* name)
{
	return Get().m_symbols.Resolve(name);
}

void* Gamma::ResolveMethod(const char* className, const char* methodName)
{
	return Get().m_symbols.Resolve(className, methodName);
}

void* Gamma::ResolveSignature(const char* fragment)
{
	return Get().m_symbols.ResolveSignature(fragment);
}

void* Gamma::HookMethod(const char* className, const char* methodName, void* detour, void** original)
{
	Gamma& self = Get();
	void* target = self.m_symbols.Resolve(className, methodName);
	if (!target && className && methodName)
	{
		std::string display = std::string(className) + "::" + methodName;
		target = self.m_symbols.Resolve(display.c_str());
	}
	if (!target)
	{
		self.Log("Gamma: unknown method %s::%s", className ? className : "", methodName ? methodName : "");
		return nullptr;
	}
	if (!self.m_hook.Install(target, detour, original))
	{
		self.Log("Gamma: failed to hook %s::%s", className ? className : "", methodName ? methodName : "");
		return nullptr;
	}
	return target;
}

bool Gamma::Unhook(void* target)
{
	return Get().m_hook.Remove(target);
}

void* Gamma::GetModModule(const char* name)
{
	if (!name)
	{
		return nullptr;
	}
	return Get().m_modLoader.GetModule(name);
}

void* Gamma::GetModExport(const char* modName, const char* exportName)
{
	if (!modName || !exportName)
	{
		return nullptr;
	}
	return Get().m_modLoader.GetExport(modName, exportName);
}

bool Gamma::LoadMod(const char* name)
{
	if (!name)
	{
		return false;
	}
	return Get().m_modLoader.LoadByName(name);
}

void Gamma::Log(const char* format, ...)
{
	va_list args = {};
	va_start(args, format);
	char buffer[2048] = {};
	vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
	va_end(args);
	OutputDebugStringA(buffer);
}

extern "C" GAMMA_API void GammaGetHost(GammaHost* host)
{
	Gamma::Get().FillHost(host);
}

extern "C" GAMMA_API HANDLE GammaGetInitEvent()
{
	return Gamma::Get().GetInitEvent();
}
