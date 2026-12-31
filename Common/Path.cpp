#include "stdafx.h"
#include "Common/Path.h"
std::string Path::GetModuleDirectory(HMODULE module)
{
	char buffer[MAX_PATH] = {};
	DWORD length = GetModuleFileNameA(module, buffer, MAX_PATH);
	if (length == 0 || length >= MAX_PATH)
	{
		return std::string();
	}
	std::string path(buffer, length);
	size_t slash = path.find_last_of("\\/");
	if (slash == std::string::npos)
	{
		return std::string();
	}
	return path.substr(0, slash + 1);
}

std::string Path::GetDirectory(const std::string& path)
{
	size_t slash = path.find_last_of("\\/");
	if (slash == std::string::npos)
	{
		return std::string();
	}
	return path.substr(0, slash + 1);
}

std::string Path::Combine(const std::string& directory, const std::string& name)
{
	if (directory.empty())
	{
		return name;
	}
	if (directory.back() == '\\' || directory.back() == '/')
	{
		return directory + name;
	}
	return directory + "\\" + name;
}

bool Path::Exists(const std::string& path)
{
	return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

std::vector<std::string> Path::FindFiles(const std::string& directory, const std::string& extension)
{
	std::vector<std::string> result;
	std::string pattern = Combine(directory, "*" + extension);
	WIN32_FIND_DATAA data = {};
	HANDLE handle = FindFirstFileA(pattern.c_str(), &data);
	if (handle == INVALID_HANDLE_VALUE)
	{
		return result;
	}
	do
	{
		if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			result.push_back(Combine(directory, data.cFileName));
		}
	}
	while (FindNextFileA(handle, &data));
	FindClose(handle);
	return result;
}

std::vector<std::string> Path::FindDirectories(const std::string& directory)
{
	std::vector<std::string> result;
	std::string pattern = Combine(directory, "*");
	WIN32_FIND_DATAA data = {};
	HANDLE handle = FindFirstFileA(pattern.c_str(), &data);
	if (handle == INVALID_HANDLE_VALUE)
	{
		return result;
	}
	do
	{
		if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
		{
			continue;
		}
		const char* name = data.cFileName;
		if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
		{
			continue;
		}
		result.push_back(Combine(directory, name));
	}
	while (FindNextFileA(handle, &data));
	FindClose(handle);
	return result;
}
