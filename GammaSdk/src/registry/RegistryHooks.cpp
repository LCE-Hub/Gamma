#include "RegistryHooks.h"
#include "../core/SdkState.h"
#include "Inventory.h"
#include "Item.h"
#include "ItemInstance.h"
#include "Language.h"
#include "LocalPlayer.h"
#include "Material.h"
#include "MultiPlayerLocalPlayer.h"
#include "StoneTile.h"
#include "Tile.h"
void SdkRegisterPendingBlocks()
{
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host || !host->Resolve || !host->ResolveMethod)
	{
		return;
	}
	Tile*** tilesPtr = reinterpret_cast<Tile***>(host->Resolve("Tile::tiles"));
	void** soundStonePtr = reinterpret_cast<void**>(host->Resolve("Tile::SOUND_STONE"));
	if (!tilesPtr || !*tilesPtr || !soundStonePtr || !*soundStonePtr)
	{
		return;
	}
	Tile** tiles = *tilesPtr;
	typedef Tile* (*StoneTileCtorFn)(Tile*, int);
	typedef Tile* (*SetDestroyTimeFn)(Tile*, float);
	typedef Tile* (*SetExplodeableFn)(Tile*, float);
	typedef Tile* (*SetSoundTypeFn)(Tile*, const void*);
	typedef Tile* (*SetIconNameFn)(Tile*, const std::wstring&);
	typedef Tile* (*SetDescriptionIdFn)(Tile*, unsigned int);
	typedef Tile* (*SetUseDescriptionIdFn)(Tile*, unsigned int);
	typedef Tile* (*SetBaseItemTypeAndMaterialFn)(Tile*, int, int);
	StoneTileCtorFn stoneTileCtor = reinterpret_cast<StoneTileCtorFn>(host->ResolveSignature("StoneTile::StoneTile(int)"));
	SetDestroyTimeFn setDestroyTime = reinterpret_cast<SetDestroyTimeFn>(host->ResolveMethod("Tile", "setDestroyTime"));
	SetExplodeableFn setExplodeable = reinterpret_cast<SetExplodeableFn>(host->ResolveMethod("Tile", "setExplodeable"));
	SetSoundTypeFn setSoundType = reinterpret_cast<SetSoundTypeFn>(host->ResolveMethod("Tile", "setSoundType"));
	SetIconNameFn setIconName = reinterpret_cast<SetIconNameFn>(host->ResolveMethod("Tile", "setIconName"));
	SetDescriptionIdFn setDescriptionId = reinterpret_cast<SetDescriptionIdFn>(host->ResolveMethod("Tile", "setDescriptionId"));
	SetUseDescriptionIdFn setUseDescriptionId = reinterpret_cast<SetUseDescriptionIdFn>(host->ResolveMethod("Tile", "setUseDescriptionId"));
	SetBaseItemTypeAndMaterialFn setBaseItemTypeAndMaterial = reinterpret_cast<SetBaseItemTypeAndMaterialFn>(host->ResolveMethod("Tile", "setBaseItemTypeAndMaterial"));
	if (!stoneTileCtor || !setDestroyTime || !setExplodeable || !setSoundType || !setIconName || !setDescriptionId || !setUseDescriptionId)
	{
		return;
	}
	for (const auto& def : state.GetBlocks())
	{
		if (def.Id <= 0 || tiles[def.Id])
		{
			continue;
		}
		Tile* tile = reinterpret_cast<Tile*>(malloc(1024));
		stoneTileCtor(tile, def.Id);
		setDestroyTime(tile, 1.5f);
		setExplodeable(tile, 10.0f);
		setSoundType(tile, *soundStonePtr);
		std::wstring texture = def.TextureName.empty() ? L"stone" : def.TextureName;
		setIconName(tile, texture);
		setDescriptionId(tile, def.DescriptionId);
		setUseDescriptionId(tile, def.UseDescriptionId);
		if (setBaseItemTypeAndMaterial)
		{
			setBaseItemTypeAndMaterial(tile, def.BaseItemType, def.BaseMaterial);
		}
		tiles[def.Id] = tile;
	}
}

void SdkRegisterPendingItems()
{
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host || !host->Resolve || !host->ResolveMethod)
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
	typedef Item* (*TileItemCtorFn)(Item*, int);
	typedef Item* (*SetIconNameFn)(Item*, const std::wstring&);
	typedef Item* (*HandEquippedFn)(Item*);
	typedef Item* (*SetDescriptionIdFn)(Item*, unsigned int);
	typedef Item* (*SetUseDescriptionIdFn)(Item*, unsigned int);
	TileItemCtorFn tileItemCtor = reinterpret_cast<TileItemCtorFn>(host->ResolveSignature("TileItem::TileItem(int)"));
	SetIconNameFn setIconName = reinterpret_cast<SetIconNameFn>(host->ResolveMethod("Item", "setIconName"));
	HandEquippedFn handEquipped = reinterpret_cast<HandEquippedFn>(host->ResolveMethod("Item", "handEquipped"));
	SetDescriptionIdFn setDescriptionId = reinterpret_cast<SetDescriptionIdFn>(host->ResolveMethod("Item", "setDescriptionId"));
	SetUseDescriptionIdFn setUseDescriptionId = reinterpret_cast<SetUseDescriptionIdFn>(host->ResolveMethod("Item", "setUseDescriptionId"));
	if (!tileItemCtor || !setIconName || !handEquipped || !setDescriptionId || !setUseDescriptionId)
	{
		return;
	}
	for (const auto& def : state.GetBlocks())
	{
		if (def.Id <= 0 || def.Id >= static_cast<int>(items->length) || items->data[def.Id])
		{
			continue;
		}
		Item* item = reinterpret_cast<Item*>(malloc(1024));
		tileItemCtor(item, def.Id - 256);
		std::wstring texture = def.TextureName.empty() ? L"stone" : def.TextureName;
		setIconName(item, texture);
		handEquipped(item);
		setDescriptionId(item, def.DescriptionId);
		setUseDescriptionId(item, def.UseDescriptionId);
		items->data[def.Id] = item;
	}
}

void SdkHookedTileStaticCtor()
{
	typedef void (*Fn)();
	Fn original = Gamma::Original(&SdkHookedTileStaticCtor);
	if (original)
	{
		original();
	}
	SdkRegisterPendingBlocks();
}

void SdkHookedItemStaticCtor()
{
	typedef void (*Fn)();
	Fn original = Gamma::Original(&SdkHookedItemStaticCtor);
	if (original)
	{
		original();
	}
	SdkRegisterPendingItems();
}
