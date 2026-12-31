#pragma once
#include "../stdafx.h"
class Path
{
public:
	static std::string GetModuleDirectory(HMODULE module);
	static std::string GetDirectory(const std::string& path);
	static std::string Combine(const std::string& directory, const std::string& name);
	static bool Exists(const std::string& path);
	static std::vector<std::string> FindFiles(const std::string& directory, const std::string& extension);
	static std::vector<std::string> FindDirectories(const std::string& directory);
};
