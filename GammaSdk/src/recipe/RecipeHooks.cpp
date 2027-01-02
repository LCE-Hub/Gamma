#include "RecipeHooks.h"
#include "FurnaceRecipeHooks.h"
#include "../core/SdkState.h"
#include "GameRenderer.h"
static void* g_recipesStaticCtorOriginal = nullptr;
static void* g_gameRendererRenderOriginal = nullptr;
static int g_recipeRenderCount = 0;
static void SdkTrySyncI18n()
{
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host || !host->GetModExport)
	{
		return;
	}
	typedef void (*Fn)();
	static Fn fn = nullptr;
	if (!fn)
	{
		fn = reinterpret_cast<Fn>(host->GetModExport("GammaSDK", "GammaSDK_SyncI18nToStringTable"));
	}
	if (fn)
	{
		fn();
	}
}
void SdkSetRecipesStaticCtorOriginal(void* fn)
{
	g_recipesStaticCtorOriginal = fn;
}

void SdkSetGameRendererRenderOriginal(void* fn)
{
	g_gameRendererRenderOriginal = fn;
}

static void* SdkGetRecipesInstance()
{
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host || !host->Resolve)
	{
		return nullptr;
	}
	void** instance = reinterpret_cast<void**>(host->Resolve("Recipes::instance"));
	if (!instance)
	{
		return nullptr;
	}
	return *instance;
}

static void SdkRebuildRecipeIngredients(void* recipes)
{
	SdkState& state = SdkState::Get();
	const GammaHost* host = state.GetHost();
	if (!host || !host->ResolveMethod || !recipes)
	{
		return;
	}
	typedef void (*Fn)(void*);
	Fn fn = reinterpret_cast<Fn>(host->ResolveMethod("Recipes", "buildRecipeIngredientsArray"));
	if (fn)
	{
		fn(recipes);
	}
}

void SdkApplyRecipeHandlers()
{
	SdkState& state = SdkState::Get();
	if (state.AreRecipesApplied())
	{
		return;
	}
	void* recipes = SdkGetRecipesInstance();
	if (!recipes)
	{
		return;
	}
	const auto& handlers = state.GetRecipeHandlers();
	for (size_t i = 0; i < handlers.size(); ++i)
	{
		if (handlers[i])
		{
			handlers[i](recipes);
		}
	}
	SdkRebuildRecipeIngredients(recipes);
	state.SetRecipesApplied(true);
	SdkApplyFurnaceRecipes();
}

void SdkHookedRecipesStaticCtor()
{
	typedef void (*Fn)();
	Fn original = reinterpret_cast<Fn>(g_recipesStaticCtorOriginal);
	if (original)
	{
		original();
	}
	SdkApplyRecipeHandlers();
	SdkApplyFurnaceRecipes();
}

void SdkRegisterRecipeHandler(void (*handler)(void*))
{
	SdkState::Get().RegisterRecipeHandler(handler);
	SdkApplyRecipeHandlers();
}

void SdkHookedGameRendererRender(GameRenderer* self, float a, bool bFirst)
{
	typedef void (*Fn)(GameRenderer*, float, bool);
	Fn original = reinterpret_cast<Fn>(g_gameRendererRenderOriginal);
	if (original)
	{
		original(self, a, bFirst);
	}
	SdkTrySyncI18n();
	SdkState& state = SdkState::Get();
	if (state.AreRecipesApplied() && !state.HasPendingFurnaceOps() && state.GetAppliedFurnaceHandlerCount() >= state.GetFurnaceRecipeHandlers().size())
	{
		return;
	}
	++g_recipeRenderCount;
	if (g_recipeRenderCount % 60 == 0)
	{
		SdkApplyRecipeHandlers();
		SdkApplyFurnaceRecipes();
	}
}
