#pragma once
#include "RecipeEvents.h"
#include <initializer_list>
#include <vector>
namespace GammaSdk
{
	namespace detail
	{
		inline void* GetFurnaceRecipesSingleton()
		{
			Api& api = GetApi();
			typedef void* (*Fn)();
			static Fn fn = nullptr;
			if (!fn && api.ResolveMethod)
			{
				fn = reinterpret_cast<Fn>(api.ResolveMethod("FurnaceRecipes", "getInstance"));
			}
			return fn ? fn() : nullptr;
		}
	}

	class FurnaceRecipeManager
	{
	public:
		explicit FurnaceRecipeManager(void* furnace = nullptr)
			: m_furnace(furnace)
		{
		}

		void* getFurnaceRecipes() const
		{
			return m_furnace ? m_furnace : detail::GetFurnaceRecipesSingleton();
		}

		bool addSmelting(int inputId, ItemInstance* result, float experience = 0.0f)
		{
			return detail::AddSmelting(inputId, result, experience);
		}

		bool addSmelting(int inputId, int outputId, float experience = 0.0f, int outputCount = 1, int outputAux = 0)
		{
			return detail::AddSmeltingIds(inputId, outputId, experience, outputCount, outputAux);
		}

		bool addSmelting(ItemInstance* input, ItemInstance* result, float experience = 0.0f)
		{
			return detail::AddSmelting(detail::GetItemInstanceId(input), result, experience);
		}

		bool offerSmelting(const std::vector<int>& inputs, ItemInstance* result, float experience = 0.0f)
		{
			bool ok = !inputs.empty();
			for (size_t i = 0; i < inputs.size(); ++i)
			{
				if (!detail::AddSmelting(inputs[i], result, experience))
				{
					ok = false;
				}
			}
			return ok;
		}

		bool offerSmelting(std::initializer_list<int> inputs, ItemInstance* result, float experience = 0.0f)
		{
			return offerSmelting(std::vector<int>(inputs), result, experience);
		}

		bool offerSmelting(const std::vector<int>& inputs, int outputId, float experience = 0.0f, int outputCount = 1, int outputAux = 0)
		{
			bool ok = !inputs.empty();
			for (size_t i = 0; i < inputs.size(); ++i)
			{
				if (!detail::AddSmeltingIds(inputs[i], outputId, experience, outputCount, outputAux))
				{
					ok = false;
				}
			}
			return ok;
		}

		bool offerSmelting(std::initializer_list<int> inputs, int outputId, float experience = 0.0f, int outputCount = 1, int outputAux = 0)
		{
			return offerSmelting(std::vector<int>(inputs), outputId, experience, outputCount, outputAux);
		}

		bool removeSmelting(int inputId)
		{
			return detail::RemoveSmelting(inputId);
		}

		bool remove(int inputId)
		{
			return detail::RemoveSmelting(inputId);
		}

		bool isSmeltingItem(int inputId)
		{
			return detail::IsSmeltingItem(inputId);
		}

		bool hasSmelting(int inputId)
		{
			return detail::IsSmeltingItem(inputId);
		}

		ItemInstance* getSmeltingResult(int inputId)
		{
			return detail::GetSmeltingResult(inputId);
		}

		ItemInstance* getResult(int inputId)
		{
			return detail::GetSmeltingResult(inputId);
		}

		float getSmeltingExperience(int resultId)
		{
			return detail::GetSmeltingExperience(resultId);
		}

		float getExperience(int resultId)
		{
			return detail::GetSmeltingExperience(resultId);
		}

		float getRecipeValue(int resultId)
		{
			return detail::GetSmeltingExperience(resultId);
		}

	private:
		void* m_furnace;
	};

	class SmeltingRecipeBuilder
	{
	public:
		static SmeltingRecipeBuilder createSmelting(int inputId, ItemInstance* output, float experience = 0.0f)
		{
			return SmeltingRecipeBuilder(inputId, output, experience);
		}

		static SmeltingRecipeBuilder createSmelting(int inputId, int outputId, float experience = 0.0f, int outputCount = 1, int outputAux = 0)
		{
			return SmeltingRecipeBuilder(inputId, MakeItemInstance(outputId, outputCount, outputAux), experience);
		}

		static SmeltingRecipeBuilder createSmelting(ItemInstance* input, ItemInstance* output, float experience = 0.0f)
		{
			return SmeltingRecipeBuilder(detail::GetItemInstanceId(input), output, experience);
		}

		static SmeltingRecipeBuilder smelting(int inputId, ItemInstance* output, float experience = 0.0f)
		{
			return createSmelting(inputId, output, experience);
		}

		static SmeltingRecipeBuilder smelting(int inputId, int outputId, float experience = 0.0f, int outputCount = 1, int outputAux = 0)
		{
			return createSmelting(inputId, outputId, experience, outputCount, outputAux);
		}

		static SmeltingRecipeBuilder smelting(ItemInstance* input, ItemInstance* output, float experience = 0.0f)
		{
			return createSmelting(input, output, experience);
		}

		SmeltingRecipeBuilder& experience(float value)
		{
			m_experience = value;
			return *this;
		}

		bool save(FurnaceRecipeManager& manager)
		{
			return manager.addSmelting(m_inputId, m_output, m_experience);
		}

		bool save(RecipeManager& manager)
		{
			return manager.addSmelting(m_inputId, m_output, m_experience);
		}

		bool offerTo(FurnaceRecipeManager& manager)
		{
			return save(manager);
		}

		bool offerTo(RecipeManager& manager)
		{
			return save(manager);
		}

	private:
		SmeltingRecipeBuilder(int inputId, ItemInstance* output, float experience)
			: m_inputId(inputId)
			, m_output(output)
			, m_experience(experience)
		{
		}

		int m_inputId;
		ItemInstance* m_output;
		float m_experience;
	};

	class FurnaceRecipeModifyEvent
	{
	public:
		void registerHandler(void (*handler)(void* furnaceRecipes)) const
		{
			Api& api = GetApi();
			typedef void (*Fn)(void (*)(void*));
			static Fn fn = nullptr;
			if (!fn)
			{
				fn = reinterpret_cast<Fn>(detail::GetGammaSdkExport("GammaSDK_RegisterFurnaceRecipeHandler"));
			}
			if (fn)
			{
				fn(handler);
			}
			else if (api.Host && api.Host->Log)
			{
				api.Host->Log("GammaSDK: FurnaceRecipeEvents couldnot resolve GammaSDK_RegisterFurnaceRecipeHandler");
			}
		}
	};

	class FurnaceRecipeEvents
	{
	public:
		static FurnaceRecipeModifyEvent modifyRecipes()
		{
			return FurnaceRecipeModifyEvent();
		}

		static FurnaceRecipeModifyEvent modifyFurnaceRecipes()
		{
			return FurnaceRecipeModifyEvent();
		}
	};
}
