#include "stdafx.h"
#include "Gamma.h"
BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved)
{
	UNREFERENCED_PARAMETER(reserved);
	if (reason == DLL_PROCESS_ATTACH)
	{
		DisableThreadLibraryCalls(module);
		Gamma::Get().Initialize(GetModuleHandleA(nullptr));
	}
	else if (reason == DLL_PROCESS_DETACH)
	{
		Gamma::Get().Shutdown();
	}
	return TRUE;
}
