#include "ItemGroupEventsHooks.h"
#include "../core/SdkState.h"
#include "Inventory.h"
#include "Item.h"
#include "ItemInstance.h"
#include "LocalPlayer.h"
#include "MultiPlayerLocalPlayer.h"
static void* g_populateMenuOriginal = nullptr;
static size_t g_appliedEntries = 0;
void SdkSetPopulateMenuOriginal(void* fn)
{
	g_populateMenuOriginal = fn;
}

static void SdkEnsureCreativeEntries()
{
	SdkState& state = SdkState::Get();
	if (g_appliedEntries >= state.GetCreativeEntries().size())
	{
		return;
	}
	const GammaHost* host = state.GetHost();
	if (!host || !host->Resolve || !host->ResolveSignature)
	{
		return;
	}
	struct ItemArray
	{
		Item** data;
		unsigned int length;
	};
	ItemArray* items = reinterpret_cast<ItemArray*>(host->Resolve("Item::items"));
	if (!items || !items->data)
	{
		return;
	}
	typedef std::vector<std::shared_ptr<ItemInstance>> ItemGroup;
	ItemGroup* groups = reinterpret_cast<ItemGroup*>(host->Resolve("IUIScene_CreativeMenu::categoryGroups"));
	if (!groups)
	{
		return;
	}
	typedef std::shared_ptr<ItemInstance> (*MakeItemFn)(int&, int&&, int&&);
	MakeItemFn makeItem = reinterpret_cast<MakeItemFn>(host->ResolveSignature("std::make_shared<class ItemInstance,int & __ptr64,int,int>"));
	if (!makeItem)
	{
		return;
	}
	const auto& entries = state.GetCreativeEntries();
	for (size_t i = g_appliedEntries; i < entries.size(); ++i)
	{
		const auto& entry = entries[i];
		if (entry.Group < 0 || entry.Group >= 8)
		{
			++g_appliedEntries;
			continue;
		}
		if (entry.ItemId <= 0 || entry.ItemId >= static_cast<int>(items->length) || !items->data[entry.ItemId])
		{
			continue;
		}
		int id = entry.ItemId;
		int count = entry.Count;
		int aux = entry.Aux;
		std::shared_ptr<ItemInstance> item = makeItem(id, std::move(count), std::move(aux));
		if (item)
		{
			groups[entry.Group].push_back(item);
			++g_appliedEntries;
		}
	}
}

void SdkHookedPopulateMenu(void* self, void* menu, int dynamicIndex, unsigned int page)
{
	SdkEnsureCreativeEntries();
	typedef void (*Fn)(void*, void*, int, unsigned int);
	Fn original = reinterpret_cast<Fn>(g_populateMenuOriginal);
	if (original)
	{
		original(self, menu, dynamicIndex, page);
	}
}
