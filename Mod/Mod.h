#pragma once
#include "../stdafx.h"
#include "../Public/Gamma/Gamma.h"
class Mod
{
public:
	explicit Mod(const std::string& path);
	Mod(const std::string& path, const std::string& name, const std::string& directory);
	~Mod();
	Mod(const Mod&) = delete;
	Mod& operator=(const Mod&) = delete;
	bool Load();
	void Unload();
	HMODULE GetModule() const;
	const std::string& GetName() const;
	const std::string& GetPath() const;
	const std::string& GetDirectory() const;

private:
	std::string m_path;
	std::string m_name;
	std::string m_directory;
	HMODULE m_module = nullptr;
	GammaModLoadFn m_load = nullptr;
	GammaModUnloadFn m_unload = nullptr;
	GammaHost m_host = {};
};
