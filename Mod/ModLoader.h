#pragma once
#include "../stdafx.h"
#include "Mod/Mod.h"
class ModLoader
{
public:
	void LoadAll(const std::string& directory);
	bool LoadByName(const std::string& name);
	Mod* Find(const std::string& name);
	HMODULE GetModule(const std::string& name);
	void* GetExport(const std::string& name, const std::string& exportName);
	void ShutdownAll();
	size_t Count() const;

private:
	std::unique_ptr<Mod> LoadPath(const std::string& path, const std::string& name, const std::string& directory);
	std::string m_directory;
	std::vector<std::unique_ptr<Mod>> m_mods;
	std::vector<std::string> m_loading;
};
