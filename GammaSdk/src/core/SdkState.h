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

struct GammaSdkFurnaceRecipeOp
{
	bool Remove;
	int InputId;
	void* Result;
	float Experience;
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
	void QueueFurnaceRecipeOp(bool remove, int inputId, void* result, float experience);
	void ConsumePendingFurnaceOps(std::vector<GammaSdkFurnaceRecipeOp>& outOps);
	bool HasPendingFurnaceOps() const;
	void RegisterFurnaceRecipeHandler(void (*handler)(void*));
	size_t GetAppliedFurnaceHandlerCount() const;
	void SetAppliedFurnaceHandlerCount(size_t count);
	const std::vector<GammaSdkBlockDef>& GetBlocks() const;
	const std::vector<GammaSdkCreativeEntry>& GetCreativeEntries() const;
	const std::vector<void (*)(void*)>& GetRecipeHandlers() const;
	const std::vector<void (*)(void*)>& GetFurnaceRecipeHandlers() const;
	bool AreRecipesApplied() const;
	void SetRecipesApplied(bool value);

private:
	SdkState() = default;
	const GammaHost* m_host = nullptr;
	std::vector<GammaSdkBlockDef> m_blocks;
	std::vector<GammaSdkCreativeEntry> m_creativeEntries;
	std::vector<GammaSdkFurnaceRecipeOp> m_pendingFurnaceOps;
	std::vector<void (*)(void*)> m_recipeHandlers;
	std::vector<void (*)(void*)> m_furnaceRecipeHandlers;
	size_t m_appliedFurnaceHandlers = 0;
	bool m_recipesApplied = false;
};
