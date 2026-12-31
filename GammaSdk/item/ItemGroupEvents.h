#pragma once
#include "../core.h"
#include "ItemGroups.h"
namespace GammaSdk
{
	class ItemGroupEntries
	{
	public:
		explicit ItemGroupEntries(int group)
			: m_group(group)
		{
		}

		void add(int itemId, int count = 1, int aux = 0)
		{
			Api& api = GetApi();
			typedef void (*Fn)(int, int, int, int);
			static Fn fn = nullptr;
			if (!fn && api.Host && api.Host->GetModExport)
			{
				fn = reinterpret_cast<Fn>(api.Host->GetModExport("GammaSDK", "GammaSDK_AddCreativeEntry"));
			}
			if (fn)
			{
				fn(m_group, itemId, count, aux);
			}
		}

	private:
		int m_group;
	};

	class ItemGroupEvent
	{
	public:
		explicit ItemGroupEvent(int group)
			: m_group(group)
		{
		}

		template <typename Fn>
		void registerEntries(Fn fn)
		{
			ItemGroupEntries entries(m_group);
			fn(entries);
		}

	private:
		int m_group;
	};

	class ItemGroupEvents
	{
	public:
		static ItemGroupEvent modifyEntriesEvent(int group)
		{
			return ItemGroupEvent(group);
		}
	};
}
