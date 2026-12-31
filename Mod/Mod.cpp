#include "stdafx.h"
#include "Gamma.h"
#include "Common/Path.h"
#include "Mod/Mod.h"
Mod::Mod(const std::string& path)
	: m_path(path)
{
	size_t slash = m_path.find_last_of("\\/");
	std::string file = slash == std::string::npos ? m_path : m_path.substr(slash + 1);
	size_t dot = file.rfind('.');
	m_name = dot == std::string::npos ? file : file.substr(0, dot);
	m_directory = Path::GetDirectory(m_path);
}

Mod::Mod(const std::string& path, const std::string& name, const std::string& directory)
	: m_path(path), m_name(name), m_directory(directory)
{
}

Mod::~Mod()
{
	Unload();
}

bool Mod::Load()
{
	m_module = LoadLibraryA(m_path.c_str());
	if (!m_module)
	{
		return false;
	}
	m_load = reinterpret_cast<GammaModLoadFn>(GetProcAddress(m_module, "GammaModLoad"));
	m_unload = reinterpret_cast<GammaModUnloadFn>(GetProcAddress(m_module, "GammaModUnload"));
	if (m_load)
	{
		Gamma::Get().FillHost(&m_host);
		m_host.ModDirectory = m_directory.c_str();
		m_load(&m_host);
	}
	return true;
}

void Mod::Unload()
{
	if (m_module && m_unload)
	{
		m_unload();
	}
	if (m_module)
	{
		FreeLibrary(m_module);
		m_module = nullptr;
	}
	m_load = nullptr;
	m_unload = nullptr;
}

HMODULE Mod::GetModule() const
{
	return m_module;
}

const std::string& Mod::GetName() const
{
	return m_name;
}

const std::string& Mod::GetPath() const
{
	return m_path;
}

const std::string& Mod::GetDirectory() const
{
	return m_directory;
}
