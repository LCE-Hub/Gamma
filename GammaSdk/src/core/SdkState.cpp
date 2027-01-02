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

void SdkState::RegisterSimpleBlock(int id, const wchar_t* textureName, unsigned int descriptionId, unsigned int useDescriptionId, int baseItemType, int baseMaterial)
{
	GammaSdkBlockDef def;
	def.Id = id;
	def.DescriptionId = descriptionId;
	def.UseDescriptionId = useDescriptionId;
	def.TextureName = textureName ? textureName : L"";
	def.BaseItemType = baseItemType;
	def.BaseMaterial = baseMaterial;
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

void SdkState::RegisterRecipeHandler(void (*handler)(void*))
{
	if (handler)
	{
		m_recipeHandlers.push_back(handler);
	}
}

void SdkState::QueueFurnaceRecipeOp(bool remove, int inputId, void* result, float experience)
{
	GammaSdkFurnaceRecipeOp op;
	op.Remove = remove;
	op.InputId = inputId;
	op.Result = result;
	op.Experience = experience;
	m_pendingFurnaceOps.push_back(op);
}

void SdkState::ConsumePendingFurnaceOps(std::vector<GammaSdkFurnaceRecipeOp>& outOps)
{
	outOps.clear();
	outOps.swap(m_pendingFurnaceOps);
}

bool SdkState::HasPendingFurnaceOps() const
{
	return !m_pendingFurnaceOps.empty();
}

void SdkState::RegisterFurnaceRecipeHandler(void (*handler)(void*))
{
	if (handler)
	{
		m_furnaceRecipeHandlers.push_back(handler);
	}
}

size_t SdkState::GetAppliedFurnaceHandlerCount() const
{
	return m_appliedFurnaceHandlers;
}

void SdkState::SetAppliedFurnaceHandlerCount(size_t count)
{
	m_appliedFurnaceHandlers = count;
}

const std::vector<GammaSdkCreativeEntry>& SdkState::GetCreativeEntries() const
{
	return m_creativeEntries;
}

const std::vector<void (*)(void*)>& SdkState::GetRecipeHandlers() const
{
	return m_recipeHandlers;
}

const std::vector<void (*)(void*)>& SdkState::GetFurnaceRecipeHandlers() const
{
	return m_furnaceRecipeHandlers;
}

bool SdkState::AreRecipesApplied() const
{
	return m_recipesApplied;
}

void SdkState::SetRecipesApplied(bool value)
{
	m_recipesApplied = value;
}
