#pragma once
#include "../core.h"
#include <initializer_list>
#include <vector>
class ItemInstance;
class ShapedRecipy;
namespace GammaSdk
{
	inline ItemInstance* MakeItemInstance(int id, int count, int aux)
	{
		Api& api = GetApi();
		typedef void* (*Fn)(void*, int, int, int);
		static Fn fn = nullptr;
		if (!fn && api.ResolveSignature)
		{
			fn = reinterpret_cast<Fn>(api.ResolveSignature("ItemInstance::ItemInstance(int,int,int)"));
		}
		if (!fn)
		{
			return nullptr;
		}
		void* ptr = malloc(128);
		if (!ptr)
		{
			return nullptr;
		}
		fn(ptr, id, count, aux);
		return reinterpret_cast<ItemInstance*>(ptr);
	}

	namespace detail
	{
		inline void* GetGammaSdkExport(const char* name)
		{
			Api& api = GetApi();
			if (api.Host && api.Host->GetModExport)
			{
				return api.Host->GetModExport("GammaSDK", name);
			}
			if (api.GetModExport)
			{
				return api.GetModExport("GammaSDK", name);
			}
			return nullptr;
		}

		inline bool AddSmelting(int inputId, ItemInstance* result, float experience)
		{
			typedef void (*Fn)(int, void*, float);
			static Fn fn = nullptr;
			if (!fn)
			{
				fn = reinterpret_cast<Fn>(GetGammaSdkExport("GammaSDK_AddFurnaceRecipe"));
			}
			if (!fn || inputId <= 0 || !result)
			{
				return false;
			}
			fn(inputId, result, experience);
			return true;
		}

		inline bool AddSmeltingIds(int inputId, int outputId, float experience, int outputCount, int outputAux)
		{
			if (inputId <= 0 || outputId <= 0)
			{
				return false;
			}
			ItemInstance* result = MakeItemInstance(outputId, outputCount, outputAux);
			return AddSmelting(inputId, result, experience);
		}

		inline bool RemoveSmelting(int inputId)
		{
			typedef bool (*Fn)(int);
			static Fn fn = nullptr;
			if (!fn)
			{
				fn = reinterpret_cast<Fn>(GetGammaSdkExport("GammaSDK_RemoveFurnaceRecipe"));
			}
			return fn ? fn(inputId) : false;
		}

		inline ItemInstance* GetSmeltingResult(int inputId)
		{
			typedef void* (*Fn)(int);
			static Fn fn = nullptr;
			if (!fn)
			{
				fn = reinterpret_cast<Fn>(GetGammaSdkExport("GammaSDK_GetFurnaceRecipeResult"));
			}
			return fn ? reinterpret_cast<ItemInstance*>(fn(inputId)) : nullptr;
		}

		inline bool IsSmeltingItem(int inputId)
		{
			typedef bool (*Fn)(int);
			static Fn fn = nullptr;
			if (!fn)
			{
				fn = reinterpret_cast<Fn>(GetGammaSdkExport("GammaSDK_IsFurnaceItem"));
			}
			return fn ? fn(inputId) : false;
		}

		inline float GetSmeltingExperience(int resultId)
		{
			typedef float (*Fn)(int);
			static Fn fn = nullptr;
			if (!fn)
			{
				fn = reinterpret_cast<Fn>(GetGammaSdkExport("GammaSDK_GetFurnaceRecipeValue"));
			}
			return fn ? fn(resultId) : 0.0f;
		}

		inline int GetItemInstanceId(ItemInstance* item)
		{
			typedef int (*Fn)(void*);
			static Fn fn = nullptr;
			if (!fn)
			{
				fn = reinterpret_cast<Fn>(GetGammaSdkExport("GammaSDK_GetItemInstanceId"));
			}
			return (fn && item) ? fn(item) : 0;
		}
	}

	class RecipeManager
	{
	public:
		explicit RecipeManager(void* recipes)
			: m_recipes(recipes)
		{
		}

		template<typename... Args>
		ShapedRecipy* addShaped(ItemInstance* result, Args... args)
		{
			Api& api = GetApi();
			typedef ShapedRecipy* (*Fn)(void*, ItemInstance*, ...);
			static Fn fn = nullptr;
			if (!fn && api.ResolveMethod)
			{
				fn = reinterpret_cast<Fn>(api.ResolveMethod("Recipes", "addShapedRecipy"));
			}
			if (!fn || !m_recipes)
			{
				return nullptr;
			}
			return fn(m_recipes, result, args...);
		}

		template<typename... Args>
		void addShapeless(ItemInstance* result, Args... args)
		{
			Api& api = GetApi();
			typedef void (*Fn)(void*, ItemInstance*, ...);
			static Fn fn = nullptr;
			if (!fn && api.ResolveMethod)
			{
				fn = reinterpret_cast<Fn>(api.ResolveMethod("Recipes", "addShapelessRecipy"));
			}
			if (!fn || !m_recipes)
			{
				return;
			}
			fn(m_recipes, result, args...);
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

		float getSmeltingExperience(int resultId)
		{
			return detail::GetSmeltingExperience(resultId);
		}

		float getRecipeValue(int resultId)
		{
			return detail::GetSmeltingExperience(resultId);
		}

		void* getRecipes() const
		{
			return m_recipes;
		}

	private:
		void* m_recipes;
	};

	class ShapedRecipeBuilder
	{
	public:
		static ShapedRecipeBuilder shaped(ItemInstance* result)
		{
			return ShapedRecipeBuilder(result);
		}

		static ShapedRecipeBuilder shaped(int id, int count = 1, int aux = 0)
		{
			return ShapedRecipeBuilder(MakeItemInstance(id, count, aux));
		}

		ShapedRecipeBuilder& pattern(const wchar_t* value)
		{
			m_patterns.push_back(value);
			return *this;
		}

		ShapedRecipeBuilder& define(wchar_t key, ItemInstance* value)
		{
			m_keys.push_back(key);
			m_values.push_back(value);
			return *this;
		}

		ShapedRecipeBuilder& define(wchar_t key, int id, int count = 1, int aux = 0)
		{
			m_keys.push_back(key);
			m_values.push_back(MakeItemInstance(id, count, aux));
			return *this;
		}

		ShapedRecipeBuilder& group(const wchar_t* value)
		{
			m_group = value;
			return *this;
		}

		ShapedRecipy* save(RecipeManager& manager)
		{
			Api& api = GetApi();
			typedef void* (*ResolveFn)(const char*, const char*);
			static void* fn = nullptr;
			if (!fn && api.ResolveMethod)
			{
				fn = api.ResolveMethod("Recipes", "addShapedRecipy");
			}
			if (!fn || !manager.getRecipes() || m_patterns.empty() || m_keys.empty() || m_keys.size() != m_values.size())
			{
				return nullptr;
			}
			void* recipes = manager.getRecipes();
			const wchar_t* g = m_group;
			const size_t p = m_patterns.size();
			const size_t k = m_keys.size();
			if (p == 1 && k == 1)
			{
				typedef ShapedRecipy* (*F)(void*, ItemInstance*, const wchar_t*, const wchar_t*, wchar_t, ItemInstance*, wchar_t);
				return reinterpret_cast<F>(fn)(recipes, m_result, g, m_patterns[0], m_keys[0], m_values[0], L'S');
			}
			if (p == 2 && k == 1)
			{
				typedef ShapedRecipy* (*F)(void*, ItemInstance*, const wchar_t*, const wchar_t*, const wchar_t*, wchar_t, ItemInstance*, wchar_t);
				return reinterpret_cast<F>(fn)(recipes, m_result, g, m_patterns[0], m_patterns[1], m_keys[0], m_values[0], L'S');
			}
			if (p == 2 && k == 2)
			{
				typedef ShapedRecipy* (*F)(void*, ItemInstance*, const wchar_t*, const wchar_t*, const wchar_t*, wchar_t, ItemInstance*, wchar_t, ItemInstance*, wchar_t);
				return reinterpret_cast<F>(fn)(recipes, m_result, g, m_patterns[0], m_patterns[1], m_keys[0], m_values[0], m_keys[1], m_values[1], L'S');
			}
			if (p == 3 && k == 1)
			{
				typedef ShapedRecipy* (*F)(void*, ItemInstance*, const wchar_t*, const wchar_t*, const wchar_t*, const wchar_t*, wchar_t, ItemInstance*, wchar_t);
				return reinterpret_cast<F>(fn)(recipes, m_result, g, m_patterns[0], m_patterns[1], m_patterns[2], m_keys[0], m_values[0], L'S');
			}
			if (p == 3 && k == 2)
			{
				typedef ShapedRecipy* (*F)(void*, ItemInstance*, const wchar_t*, const wchar_t*, const wchar_t*, const wchar_t*, wchar_t, ItemInstance*, wchar_t, ItemInstance*, wchar_t);
				return reinterpret_cast<F>(fn)(recipes, m_result, g, m_patterns[0], m_patterns[1], m_patterns[2], m_keys[0], m_values[0], m_keys[1], m_values[1], L'S');
			}
			if (p == 3 && k == 3)
			{
				typedef ShapedRecipy* (*F)(void*, ItemInstance*, const wchar_t*, const wchar_t*, const wchar_t*, const wchar_t*, wchar_t, ItemInstance*, wchar_t, ItemInstance*, wchar_t, ItemInstance*, wchar_t);
				return reinterpret_cast<F>(fn)(recipes, m_result, g, m_patterns[0], m_patterns[1], m_patterns[2], m_keys[0], m_values[0], m_keys[1], m_values[1], m_keys[2], m_values[2], L'S');
			}
			if (p == 1 && k == 2)
			{
				typedef ShapedRecipy* (*F)(void*, ItemInstance*, const wchar_t*, const wchar_t*, wchar_t, ItemInstance*, wchar_t, ItemInstance*, wchar_t);
				return reinterpret_cast<F>(fn)(recipes, m_result, g, m_patterns[0], m_keys[0], m_values[0], m_keys[1], m_values[1], L'S');
			}
			return nullptr;
		}

	private:
		explicit ShapedRecipeBuilder(ItemInstance* result)
			: m_result(result)
			, m_group(L"sczg") //neo: fuck you IBA
		{
		}

		ItemInstance* m_result;
		const wchar_t* m_group;
		std::vector<const wchar_t*> m_patterns;
		std::vector<wchar_t> m_keys;
		std::vector<ItemInstance*> m_values;
	};

	class RecipeModifyEvent
	{
	public:
		void registerHandler(void (*handler)(void* recipes)) const
		{
			Api& api = GetApi();
			typedef void (*Fn)(void (*)(void*));
			static Fn fn = nullptr;
			if (!fn && api.Host && api.Host->GetModExport)
			{
				fn = reinterpret_cast<Fn>(api.Host->GetModExport("GammaSDK", "GammaSDK_RegisterRecipeHandler"));
			}
			if (fn)
			{
				fn(handler);
			}
			else if (api.Host && api.Host->Log)
			{
				api.Host->Log("GammaSDK: RecipeEvents couldnot resolve GammaSDK_RegisterRecipeHandler");
			}
		}
	};

	class RecipeEvents
	{
	public:
		static RecipeModifyEvent modifyRecipes()
		{
			return RecipeModifyEvent();
		}
	};
}
