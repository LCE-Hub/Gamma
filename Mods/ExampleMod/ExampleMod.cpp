#include "stdafx.h"
#include "GammaSdk/inc.h"
#include "ExampleHooks.h"
#include "ExampleState.h"
#include "Language.h"
class ExampleMod : public GammaSdk::ModInitializer
{
public:
	void onInitialize() override
	{
		ExampleState::Get().SetHost(GammaSdk::Host());
		GammaSdk::Registry::RegisterSimpleBlock(kStoneIsAssTileId, L"stone", IDS_TILE_STONE, IDS_DESC_STONE);
		GammaSdk::ItemGroupEvents::modifyEntriesEvent(GammaSdk::ItemGroups::BUILDING_BLOCKS)
			.registerEntries([](GammaSdk::ItemGroupEntries entries)
			{
				entries.add(kStoneIsAssTileId);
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
