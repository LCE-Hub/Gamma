#pragma once
#include "../../stdafx.h"
#include <vector>
struct GammaSdkBlockDef
{
	int Id;
	unsigned int DescriptionId;
	unsigned int UseDescriptionId;
	std::wstring TextureName;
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
	void RegisterSimpleBlock(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId);
	void AddCreativeEntry(int group, int itemId, int count, int aux);
	const std::vector<GammaSdkBlockDef>& GetBlocks() const;
	const std::vector<GammaSdkCreativeEntry>& GetCreativeEntries() const;

private:
	SdkState() = default;
	const GammaHost* m_host = nullptr;
	std::vector<GammaSdkBlockDef> m_blocks;
	std::vector<GammaSdkCreativeEntry> m_creativeEntries;
};
