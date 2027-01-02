#include "FurnaceRecipeHooks.h"
#include "../core/SdkState.h"
#include <unordered_map>
#include <vector>
#include "ItemInstance.h"
#include "FurnaceRecipes.h"
static void* g_furnaceRecipesStaticCtorOriginal = nullptr;
void SdkSetFurnaceRecipesStaticCtorOriginal(void* fn)
{
	g_furnaceRecipesStaticCtorOriginal = fn;
}

static void* SdkGetFurnaceRecipesInstance()
{
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host)
	{
		return nullptr;
	}
	static void* getInstanceFn = nullptr;
	if (!getInstanceFn && host->ResolveMethod)
	{
		getInstanceFn = host->ResolveMethod("FurnaceRecipes", "getInstance");
	}
	if (getInstanceFn)
	{
		void* instance = reinterpret_cast<void* (*)()>(getInstanceFn)();
		if (instance)
		{
			return instance;
		}
	}
	if (host->Resolve)
	{
		void** instance = reinterpret_cast<void**>(host->Resolve("FurnaceRecipes::instance"));
		if (instance)
		{
			return *instance;
		}
	}
	return nullptr;
}

static void SdkAddFurnaceRecipeDirect(void* furnace, int inputId, ItemInstance* result, float experience)
{
	if (!furnace || inputId <= 0 || !result)
	{
		return;
	}
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host || !host->ResolveMethod)
	{
		return;
	}
	typedef void (*Fn)(void*, int, ItemInstance*, float);
	static Fn fn = nullptr;
	if (!fn)
	{
		fn = reinterpret_cast<Fn>(host->ResolveMethod("FurnaceRecipes", "addFurnaceRecipy"));
	}
	if (fn)
	{
		fn(furnace, inputId, result, experience);
	}
}

static bool SdkRemoveFurnaceRecipeDirect(void* furnace, int inputId)
{
	if (!furnace || inputId <= 0)
	{
		return false;
	}
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host || !host->ResolveMethod)
	{
		return false;
	}
	typedef std::unordered_map<int, ItemInstance*>* (*Fn)(void*);
	static Fn fn = nullptr;
	if (!fn)
	{
		fn = reinterpret_cast<Fn>(host->ResolveMethod("FurnaceRecipes", "getRecipies"));
	}
	if (!fn)
	{
		return false;
	}
	std::unordered_map<int, ItemInstance*>* map = fn(furnace);
	if (!map)
	{
		return false;
	}
	auto it = map->find(inputId);
	if (it == map->end())
	{
		return false;
	}
	map->erase(it);
	return true;
}

static void SdkFlushPendingFurnaceOps(void* furnace, SdkState& state)
{
	std::vector<GammaSdkFurnaceRecipeOp> ops;
	state.ConsumePendingFurnaceOps(ops);
	while (!ops.empty())
	{
		for (size_t i = 0; i < ops.size(); ++i)
		{
			if (ops[i].Remove)
			{
				SdkRemoveFurnaceRecipeDirect(furnace, ops[i].InputId);
			}
			else
			{
				SdkAddFurnaceRecipeDirect(furnace, ops[i].InputId, reinterpret_cast<ItemInstance*>(ops[i].Result), ops[i].Experience);
			}
		}
		state.ConsumePendingFurnaceOps(ops);
	}
}

void SdkApplyFurnaceRecipes()
{
	static bool s_applying = false;
	if (s_applying)
	{
		return;
	}
	void* furnace = SdkGetFurnaceRecipesInstance();
	if (!furnace)
	{
		return;
	}
	s_applying = true;
	SdkState& state = SdkState::Get();
	SdkFlushPendingFurnaceOps(furnace, state);
	while (state.GetAppliedFurnaceHandlerCount() < state.GetFurnaceRecipeHandlers().size())
	{
		size_t index = state.GetAppliedFurnaceHandlerCount();
		state.SetAppliedFurnaceHandlerCount(index + 1);
		void (*handler)(void*) = state.GetFurnaceRecipeHandlers()[index];
		if (handler)
		{
			handler(furnace);
		}
	}
	SdkFlushPendingFurnaceOps(furnace, state);
	s_applying = false;
}

void SdkHookedFurnaceRecipesStaticCtor()
{
	typedef void (*Fn)();
	Fn original = reinterpret_cast<Fn>(g_furnaceRecipesStaticCtorOriginal);
	if (original)
	{
		original();
	}
	SdkApplyFurnaceRecipes();
}

void SdkRegisterFurnaceRecipeHandler(void (*handler)(void*))
{
	if (!handler)
	{
		return;
	}
	SdkState::Get().RegisterFurnaceRecipeHandler(handler);
	SdkApplyFurnaceRecipes();
}

void SdkAddFurnaceRecipe(int inputId, void* result, float experience)
{
	if (inputId <= 0 || !result)
	{
		return;
	}
	SdkState::Get().QueueFurnaceRecipeOp(false, inputId, result, experience);
	SdkApplyFurnaceRecipes();
}

bool SdkRemoveFurnaceRecipe(int inputId)
{
	if (inputId <= 0)
	{
		return false;
	}
	SdkState::Get().QueueFurnaceRecipeOp(true, inputId, nullptr, 0.0f);
	SdkApplyFurnaceRecipes();
	return true;
}

void* SdkGetFurnaceRecipeResult(int inputId)
{
	if (inputId <= 0)
	{
		return nullptr;
	}
	void* furnace = SdkGetFurnaceRecipesInstance();
	if (!furnace)
	{
		return nullptr;
	}
	const GammaHost* host = SdkState::Get().GetHost();
	if (!host || !host->ResolveMethod)
	{
		return nullptr;
	}
	typedef void* (*Fn)(void*, int);
	static Fn fn = nullptr;
	if (!fn)
	{
		fn = reinterpret_cast<Fn>(host->ResolveMethod("FurnaceRecipes", "getResult"));
	}
	return fn ? fn(furnace, inputId) : nullptr;
}

bool SdkIsFurnaceItem(int inputId)
{
	if (inputId <= 0)
	{
		return false;
	}
	void* furnace = SdkGetFurnaceRecipesInstance();
	if (!furnace)
	{
		return false;
	}
	const GammaHost* host = SdkState::Get().GetHost();
	if (!host || !host->ResolveMethod)
	{
		return false;
	}
	typedef bool (*Fn)(void*, int);
	static Fn fn = nullptr;
	if (!fn)
	{
		fn = reinterpret_cast<Fn>(host->ResolveMethod("FurnaceRecipes", "isFurnaceItem"));
	}
	return fn ? fn(furnace, inputId) : false;
}

float SdkGetFurnaceRecipeValue(int resultId)
{
	if (resultId <= 0)
	{
		return 0.0f;
	}
	void* furnace = SdkGetFurnaceRecipesInstance();
	if (!furnace)
	{
		return 0.0f;
	}
	const GammaHost* host = SdkState::Get().GetHost();
	if (!host || !host->ResolveMethod)
	{
		return 0.0f;
	}
	typedef float (*Fn)(void*, int);
	static Fn fn = nullptr;
	if (!fn)
	{
		fn = reinterpret_cast<Fn>(host->ResolveMethod("FurnaceRecipes", "getRecipeValue"));
	}
	return fn ? fn(furnace, resultId) : 0.0f;
}

int SdkGetItemInstanceId(void* itemInstance)
{
	if (!itemInstance)
	{
		return 0;
	}
	return reinterpret_cast<ItemInstance*>(itemInstance)->id;
}
