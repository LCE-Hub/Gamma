#pragma once
#include "../core.h"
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
