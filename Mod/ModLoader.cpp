#include "stdafx.h"
#include "Gamma.h"
#include "Common/Path.h"
#include "Mod/ModLoader.h"
static std::string ModNameFromPath(const std::string& path)
{
	size_t slash = path.find_last_of("\\/");
	std::string file = slash == std::string::npos ? path : path.substr(slash + 1);
	size_t dot = file.rfind('.');
	return dot == std::string::npos ? file : file.substr(0, dot);
}

static std::string ModNameFromDirectory(const std::string& directory)
{
	size_t slash = directory.find_last_of("\\/");
	return slash == std::string::npos ? directory : directory.substr(slash + 1);
}

Mod* ModLoader::Find(const std::string& name)
{
	for (auto& mod : m_mods)
	{
		if (mod->GetName() == name)
		{
			return mod.get();
		}
	}
	return nullptr;
}

HMODULE ModLoader::GetModule(const std::string& name)
{
	Mod* mod = Find(name);
	if (!mod)
	{
		return nullptr;
	}
	return mod->GetModule();
}

void* ModLoader::GetExport(const std::string& name, const std::string& exportName)
{
	HMODULE module = GetModule(name);
	if (!module)
	{
		return nullptr;
	}
	return reinterpret_cast<void*>(GetProcAddress(module, exportName.c_str()));
}

std::unique_ptr<Mod> ModLoader::LoadPath(const std::string& path, const std::string& name, const std::string& directory)
{
	std::unique_ptr<Mod> mod(new Mod(path, name, directory));
	if (!mod->Load())
	{
		return std::unique_ptr<Mod>();
	}
	return mod;
}

bool ModLoader::LoadByName(const std::string& name)
{
	if (name.empty())
	{
		return false;
	}
	if (Find(name))
	{
		return true;
	}
	for (const std::string& loading : m_loading)
	{
		if (loading == name)
		{
			return false;
		}
	}
	std::string directory = m_directory;
	if (directory.empty())
	{
		return false;
	}
	std::string modDirectory = Path::Combine(directory, name);
	std::string mainDll = Path::Combine(modDirectory, "Main.dll");
	std::string looseDll = Path::Combine(directory, name + ".dll");
	std::string path;
	std::string dir;
	if (Path::Exists(mainDll))
	{
		path = mainDll;
		dir = modDirectory;
	}
	else if (Path::Exists(looseDll))
	{
		path = looseDll;
		dir = directory;
	}
	else
	{
		return false;
	}
	m_loading.push_back(name);
	std::unique_ptr<Mod> mod = LoadPath(path, name, dir);
	m_loading.pop_back();
	if (!mod)
	{
		Gamma::Log("Gamma: failed to load mod %s", name.c_str());
		return false;
	}
	Gamma::Log("Gamma: loaded mod %s", mod->GetName().c_str());
	m_mods.push_back(std::move(mod));
	return true;
}

void ModLoader::LoadAll(const std::string& directory)
{
	m_directory = directory;
	std::vector<std::string> directories = Path::FindDirectories(directory);
	for (size_t i = 0; i < directories.size(); ++i)
	{
		std::string name = ModNameFromDirectory(directories[i]);
		if (name == "GammaSDK")
		{
			std::string preferred = directories[i];
			directories.erase(directories.begin() + static_cast<ptrdiff_t>(i));
			directories.insert(directories.begin(), preferred);
			break;
		}
	}
	for (const std::string& modDirectory : directories)
	{
		std::string mainDll = Path::Combine(modDirectory, "Main.dll");
		if (!Path::Exists(mainDll))
		{
			continue;
		}
		std::string name = ModNameFromDirectory(modDirectory);
		if (Find(name))
		{
			continue;
		}
		m_loading.push_back(name);
		std::unique_ptr<Mod> mod = LoadPath(mainDll, name, modDirectory);
		m_loading.pop_back();
		if (mod)
		{
			Gamma::Log("Gamma: loaded mod %s", mod->GetName().c_str());
			m_mods.push_back(std::move(mod));
		}
		else
		{
			Gamma::Log("Gamma: failed to load mod %s", name.c_str());
		}
	}
	std::vector<std::string> files = Path::FindFiles(directory, ".dll");
	for (const std::string& file : files)
	{
		std::string name = ModNameFromPath(file);
		if (Find(name))
		{
			continue;
		}
		m_loading.push_back(name);
		std::unique_ptr<Mod> mod = LoadPath(file, name, directory);
		m_loading.pop_back();
		if (mod)
		{
			Gamma::Log("Gamma: loaded mod %s", mod->GetName().c_str());
			m_mods.push_back(std::move(mod));
		}
		else
		{
			Gamma::Log("Gamma: failed to load mod %s", name.c_str());
		}
	}
}

void ModLoader::ShutdownAll()
{
	for (auto it = m_mods.rbegin(); it != m_mods.rend(); ++it)
	{
		(*it)->Unload();
	}
	m_mods.clear();
	m_loading.clear();
}

size_t ModLoader::Count() const
{
	return m_mods.size();
}
