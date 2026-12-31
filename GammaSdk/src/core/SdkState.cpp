#include "SdkState.h"
SdkState& SdkState::Get()
{
	static SdkState state;
	return state;
}

void SdkState::SetHost(const GammaHost* host)
{
	m_host = host;
}

const GammaHost* SdkState::GetHost() const
{
	return m_host;
}

void SdkState::RegisterSimpleBlock(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId)
{
	GammaSdkBlockDef def;
	def.Id = id;
	def.DescriptionId = descriptionId;
	def.UseDescriptionId = useDescriptionId;
	def.TextureName = textureName ? textureName : L"";
	for (auto& block : m_blocks)
	{
		if (block.Id == id)
		{
			block = def;
			return;
		}
	}
	m_blocks.push_back(def);
}

void SdkState::AddCreativeEntry(int group, int itemId, int count, int aux)
{
	GammaSdkCreativeEntry entry;
	entry.Group = group;
	entry.ItemId = itemId;
	entry.Count = count;
	entry.Aux = aux;
	m_creativeEntries.push_back(entry);
}

const std::vector<GammaSdkBlockDef>& SdkState::GetBlocks() const
{
	return m_blocks;
}

const std::vector<GammaSdkCreativeEntry>& SdkState::GetCreativeEntries() const
{
	return m_creativeEntries;
}
