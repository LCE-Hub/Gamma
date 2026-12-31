#include "stdafx.h"
#include "ExampleState.h"
ExampleState& ExampleState::Get()
{
	static ExampleState state;
	return state;
}

void ExampleState::SetHost(const GammaHost* host)
{
	m_host = host;
}

const GammaHost* ExampleState::GetHost() const
{
	return m_host;
}

void ExampleState::OnMain()
{
	++m_mainCalls;
	if (m_host && m_host->Log)
	{
		m_host->Log("ExampleMod: Minecraft::main (%d)", m_mainCalls);
	}
}

void ExampleState::OnRender()
{
	++m_renderCalls;
	if (m_host && m_host->Log && (m_renderCalls == 1 || m_renderCalls % 200 == 0))
	{
		m_host->Log("ExampleMod: GameRenderer::render (%d)", m_renderCalls);
	}
}

void ExampleState::OnSpawnReward()
{
	++m_spawnRewards;
	if (m_host && m_host->Log)
	{
		m_host->Log("ExampleMod: gave 1 diamond to the player (%d)", m_spawnRewards);
	}
}

void ExampleState::OnBlockRegistered()
{
	if (m_blockRegistered)
	{
		return;
	}
	m_blockRegistered = true;
	if (m_host && m_host->Log)
	{
		m_host->Log("ExampleMod: registered custom block");
	}
}

bool ExampleState::ShouldGiveSpawnReward(void* level)
{
	if (!level)
	{
		return false;
	}
	int& ticks = m_levelTicks[level];
	if (ticks < 0)
	{
		return false;
	}
	++ticks;
	return ticks >= 60 && (ticks % 60) == 0;
}

void ExampleState::MarkSpawnRewarded(void* level)
{
	if (level)
	{
		m_levelTicks[level] = -1;
	}
}

void ExampleState::Shutdown()
{
	m_host = nullptr;
	m_levelTicks.clear();
	m_blockRegistered = false;
}
