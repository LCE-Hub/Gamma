#pragma once
#include "../../stdafx.h"
#include <vector>
struct GammaSdkBlockDef
{
	int Id;
	unsigned int DescriptionId;
	unsigned int UseDescriptionId;
	std::wstring TextureName;
	int BaseItemType;
	int BaseMaterial;
};

struct GammaSdkCreativeEntry
{
	int Group;
	int ItemId;
	int Count;
	int Aux;
};

class SdkState
{
public:
	static SdkState& Get();
	void SetHost(const GammaHost* host);
	const GammaHost* GetHost() const;
	void RegisterSimpleBlock(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId, int baseItemType, int baseMaterial);
	void AddCreativeEntry(int group, int itemId, int count, int aux);
	void RegisterRecipeHandler(void (*handler)(void*));
	const std::vector<GammaSdkBlockDef>& GetBlocks() const;
	const std::vector<GammaSdkCreativeEntry>& GetCreativeEntries() const;
	const std::vector<void (*)(void*)>& GetRecipeHandlers() const;
	bool AreRecipesApplied() const;
	void SetRecipesApplied(bool value);

private:
	SdkState() = default;
	const GammaHost* m_host = nullptr;
	std::vector<GammaSdkBlockDef> m_blocks;
	std::vector<GammaSdkCreativeEntry> m_creativeEntries;
	std::vector<void (*)(void*)> m_recipeHandlers;
	bool m_recipesApplied = false;
};
