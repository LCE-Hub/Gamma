#include "stdafx.h"
#include "Hook/Hook.h"
#include "MinHook.h"
Hook::~Hook()
{
	RemoveAll();
	if (m_initialized)
	{
		MH_Uninitialize();
		m_initialized = false;
	}
}

bool Hook::Initialize()
{
	if (m_initialized)
	{
		return true;
	}
	MH_STATUS status = MH_Initialize();
	m_initialized = status == MH_OK || status == MH_ERROR_ALREADY_INITIALIZED;
	return m_initialized;
}

bool Hook::Install(void* target, void* detour, void** original)
{
	if (!target || !detour || !Initialize())
	{
		return false;
	}
	for (const Entry& entry : m_entries)
	{
		if (entry.Target == target)
		{
			if (original)
			{
				*original = entry.Trampoline;
			}
			return true;
		}
	}
	void* trampoline = nullptr;
	MH_STATUS status = MH_CreateHook(target, detour, &trampoline);
	if (status != MH_OK)
	{
		return false;
	}
	status = MH_EnableHook(target);
	if (status != MH_OK)
	{
		MH_RemoveHook(target);
		return false;
	}
	if (original)
	{
		*original = trampoline;
	}
	m_entries.push_back({ target, detour, trampoline });
	return true;
}

bool Hook::Remove(void* target)
{
	if (!target || !m_initialized)
	{
		return false;
	}
	for (size_t i = 0; i < m_entries.size(); ++i)
	{
		if (m_entries[i].Target == target)
		{
			MH_DisableHook(target);
			MH_RemoveHook(target);
			m_entries.erase(m_entries.begin() + static_cast<ptrdiff_t>(i));
			return true;
		}
	}
	return false;
}

void Hook::RemoveAll()
{
	if (!m_initialized)
	{
		return;
	}
	MH_DisableHook(MH_ALL_HOOKS);
	for (const Entry& entry : m_entries)
	{
		MH_RemoveHook(entry.Target);
	}
	m_entries.clear();
}
