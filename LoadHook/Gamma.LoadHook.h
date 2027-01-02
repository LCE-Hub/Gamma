#pragma once
#include <windows.h>
#include <string.h>
namespace GammaLoadHook
{
	inline bool HasGammaSwitch()
	{
		const char* cmd = GetCommandLineA();
		if (!cmd)
		{
			return false;
		}
		const char* token = nullptr;
		bool inToken = false;
		for (const char* p = cmd; ; ++p)
		{
			char c = *p;
			if (c == '\0' || c == ' ' || c == '\t')
			{
				if (inToken && token)
				{
					size_t length = static_cast<size_t>(p - token);
					if (length == 6 &&
						(_strnicmp(token, "/GAMMA", 6) == 0 || _strnicmp(token, "-GAMMA", 6) == 0))
					{
						return true;
					}
				}
				inToken = false;
				token = nullptr;
				if (c == '\0')
				{
					break;
				}
				continue;
			}
			if (!inToken)
			{
				inToken = true;
				token = p;
			}
		}
		return false;
	}

	inline void LoadExtraDll(const char* dllName = "Minecraft.Client.Extra.dll")
	{
		if (!dllName || !*dllName)
		{
			return;
		}
		char path[MAX_PATH] = {};
		DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
		if (length == 0 || length >= MAX_PATH)
		{
			return;
		}
		char* slash = strrchr(path, '\\');
		if (!slash)
		{
			return;
		}
		*(slash + 1) = '\0';
		strcat_s(path, MAX_PATH, dllName);
		if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES)
		{
			HMODULE dll = LoadLibraryA(path);
			if (dll)
			{
				typedef HANDLE (*GetInitEventFn)();
				GetInitEventFn getInitEvent = reinterpret_cast<GetInitEventFn>(GetProcAddress(dll, "GammaGetInitEvent"));
				if (getInitEvent)
				{
					HANDLE event = getInitEvent();
					if (event)
					{
						WaitForSingleObject(event, 30000);
					}
				}
			}
		}
	}
}
