#pragma once
#include "../stdafx.h"
class Hook
{
public:
	~Hook();
	bool Initialize();
	bool Install(void* target, void* detour, void** original);
	bool Remove(void* target);
	void RemoveAll();

private:
	struct Entry
	{
		void* Target;
		void* Detour;
		void* Trampoline;
	};

	bool m_initialized = false;
	std::vector<Entry> m_entries;
};
