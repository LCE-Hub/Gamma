#include "stdafx.h"
#include "GammaSdk/inc.h"
#include "ExampleHooks.h"
#include "ExampleState.h"
#include "Language.h"
#include "Item.h"
#include "Tile.h"
class ExampleMod : public GammaSdk::ModInitializer
{
public:
	void onInitialize() override
	{
		ExampleState::Get().SetHost(GammaSdk::Host());
		GammaSdk::I18n::Load();
		GammaSdk::Registry::RegisterSimpleBlock(kStoneIsAssTileId, L"stone", IDS(STONE_IS_ASS), IDS(DESC_STONE_IS_ASS), Item::eBaseItemType_structblock, Item::eMaterial_stone);
		GammaSdk::ItemGroupEvents::modifyEntriesEvent(GammaSdk::ItemGroups::BUILDING_BLOCKS)
			.registerEntries([](GammaSdk::ItemGroupEntries entries)
			{
				entries.add(kStoneIsAssTileId);
			});
		GammaSdk::RecipeEvents::modifyRecipes().registerHandler([](void* recipes)
		{
			GammaSdk::RecipeManager manager(recipes);
			GammaSdk::ShapedRecipeBuilder::shaped(kStoneIsAssTileId, 1)
				.pattern(L"#")
				.define(L'#', Tile::dirt_Id)
				.save(manager);
		});
		GammaSdk::FurnaceRecipeEvents::modifyFurnaceRecipes().registerHandler([](void* furnaceRecipes)
		{
			GammaSdk::FurnaceRecipeManager manager(furnaceRecipes);
			GammaSdk::SmeltingRecipeBuilder::smelting(Tile::cobblestone_Id, kStoneIsAssTileId, 0.5f)
				.offerTo(manager);
		});
		ExampleState::Get().OnBlockRegistered();
		GammaSdkLog("ExampleMod: loaded");
	}

	void onShutdown() override
	{
		ExampleState::Get().Shutdown();
	}
};

GAMMA_SDK_REGISTER_MOD(ExampleMod)
