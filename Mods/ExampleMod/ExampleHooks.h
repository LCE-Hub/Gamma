#pragma once
#include "stdafx.h"
#include "GameRenderer.h"
#include "Minecraft.h"
#include "MultiPlayerLevel.h"
#include "Player.h"
#include "Tile.h"
const int kStoneIsAssTileId = 200;
void HookedMain();
void HookedRender(GameRenderer* self, float a, bool bFirst);
void HookedTick(Minecraft* self, bool bFirst, bool bUpdateTextures);
