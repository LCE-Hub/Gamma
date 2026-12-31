#include "stdafx.h"
#include "ExampleHooks.h"
#include "ExampleState.h"
#include "Inventory.h"
#include "Item.h"
#include "ItemInstance.h"
#include "LocalPlayer.h"
#include "MultiPlayerLocalPlayer.h"
namespace
{
	typedef std::shared_ptr<ItemInstance> (*MakeItemFn)(int&, int&&, int&&);
	typedef bool (*InventoryAddFn)(Inventory*, std::shared_ptr<ItemInstance>);
	bool GiveDiamond(Player* player)
	{
		const GammaHost* host = ExampleState::Get().GetHost();
		if (!host || !host->ResolveSignature || !host->ResolveMethod || !player || !player->inventory)
		{
			return false;
		}
		MakeItemFn makeItem = reinterpret_cast<MakeItemFn>(
			host->ResolveSignature("std::make_shared<class ItemInstance,int & __ptr64,int,int>"));
		InventoryAddFn inventoryAdd = reinterpret_cast<InventoryAddFn>(
			host->ResolveMethod("Inventory", "add"));
		if (!makeItem || !inventoryAdd)
		{
			return false;
		}
		int id = 264;
		int count = 1;
		int aux = 0;
		std::shared_ptr<ItemInstance> diamond = makeItem(id, std::move(count), std::move(aux));
		if (!diamond)
		{
			return false;
		}
		if (!inventoryAdd(player->inventory.get(), diamond))
		{
			return false;
		}
		ExampleState::Get().OnSpawnReward();
		return true;
	}
}

void HookedMain()
{
	ExampleState::Get().OnMain();
	typedef void (*Fn)();
	Fn original = Gamma::Original(&HookedMain);
	if (original)
	{
		original();
	}
}

void HookedRender(GameRenderer* self, float a, bool bFirst)
{
	ExampleState::Get().OnRender();
	typedef void (*Fn)(GameRenderer*, float, bool);
	Fn original = Gamma::Original(&HookedRender);
	if (original)
	{
		original(self, a, bFirst);
	}
}

void HookedTick(Minecraft* self, bool bFirst, bool bUpdateTextures)
{
	typedef void (*Fn)(Minecraft*, bool, bool);
	Fn original = Gamma::Original(&HookedTick);
	if (original)
	{
		original(self, bFirst, bUpdateTextures);
	}
	if (!self || !self->level || !self->player)
	{
		return;
	}
	if (ExampleState::Get().ShouldGiveSpawnReward(self->level))
	{
		if (GiveDiamond(self->player.get()))
		{
			ExampleState::Get().MarkSpawnRewarded(self->level);
		}
	}
}
