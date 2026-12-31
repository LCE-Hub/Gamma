#pragma once
#include "stdafx.h"
#include <unordered_map>
class ExampleState
{
public:
	static ExampleState& Get();
	void SetHost(const GammaHost* host);
	const GammaHost* GetHost() const;
	void OnMain();
	void OnRender();
	void OnSpawnReward();
	void OnBlockRegistered();
	bool ShouldGiveSpawnReward(void* level);
	void MarkSpawnRewarded(void* level);
	void Shutdown();

private:
	ExampleState() = default;
	~ExampleState() = default;
	const GammaHost* m_host = nullptr;
	int m_mainCalls = 0;
	int m_renderCalls = 0;
	int m_spawnRewards = 0;
	bool m_blockRegistered = false;
	std::unordered_map<void*, int> m_levelTicks;
};
