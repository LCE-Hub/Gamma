#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <vector>
namespace
{
	const std::set<std::string> SKIP = { //neo: I HATE YOU SO MUCH
		"main", "wmain", "WinMain", "wWinMain", "DllMain", "DllMainCRTStartup",
		"DllEntryPoint", "mainCRTStartup", "WinMainCRTStartup", "atexit",
		"NvOptimusEnablement", "AmdPowerXpressRequestHighPerformance",
		"__ImageBase", "___ImageBase", "_fltused", "__fltused", "@feat.00",
	};

	const std::vector<std::string> LOCAL_PREFIXES = {
		"?dtor$", "?$TSS", "?$S1@?1??", "??_C@", "??_R", "??_7", "??_G",
		"??_E", "??_U", "??_V", "__Cxx", "__GS", "_RTC", "__std_",
	};

	const std::string DATA_TYPES = "DBRVSGSC";
	const std::string FUNC_TYPES = "TW";
	std::string Quote(const std::string& value)
	{
		std::string result = "'";
		for (char c : value)
		{
			if (c == '\'')
			{
				result += "'\\''";
			}
			else
			{
				result += c;
			}
		}
		result += "'";
		return result;
	}

	bool RunCommand(const std::string& command)
	{
		int status = system(command.c_str());
		return status == 0;
	}

	void CollectFiles(const std::string& root, std::vector<std::string>& paths)
	{
		struct stat info = {};
		if (stat(root.c_str(), &info) != 0)
		{
			std::cerr << "missing input: " << root << "\n";
			return;
		}
		if (S_ISDIR(info.st_mode))
		{
			std::string command = "find " + Quote(root) + " -type f \\( -iname '*.obj' -o -iname '*.lib' -o -iname '*.a' \\) | sort";
			FILE* pipe = popen(command.c_str(), "r");
			if (pipe)
			{
				char buffer[8192];
				while (fgets(buffer, sizeof(buffer), pipe))
				{
					std::string path(buffer);
					while (!path.empty() && (path.back() == '\n' || path.back() == '\r'))
					{
						path.pop_back();
					}
					if (!path.empty())
					{
						CollectFiles(path, paths);
					}
				}
				pclose(pipe);
			}
			return;
		}
		paths.push_back(root);
	}

	std::vector<std::string> ExpandArchives(const std::vector<std::string>& inputs,
		const std::string& ar, const std::string& workDir)
	{
		std::vector<std::string> paths;
		size_t archiveIndex = 0;
		for (const std::string& input : inputs)
		{
			bool isArchive = input.size() > 4 &&
				(input.compare(input.size() - 4, 4, ".lib") == 0 ||
					input.compare(input.size() - 2, 2, ".a") == 0);
			if (!isArchive)
			{
				paths.push_back(input);
				continue;
			}
			std::string dir = workDir + "/ar" + std::to_string(archiveIndex++);
			std::string command = "mkdir -p " + Quote(dir) + " && " +
				Quote(ar) + " x --output=" + Quote(dir) + " " + Quote(input) + " >/dev/null 2>&1";
			if (RunCommand(command))
			{
				CollectFiles(dir, paths);
			}
			else
			{
				RunCommand("rm -rf " + Quote(dir));
				paths.push_back(input);
			}
		}
		return paths;
	}

	std::map<std::string, std::vector<std::string>> RunNm(const std::string& nm,
		const std::string& flags, const std::vector<std::string>& paths)
	{
		std::map<std::string, std::vector<std::string>> result;
		const size_t batchSize = 64;
		std::vector<char> buffer(65536);
		for (size_t start = 0; start < paths.size(); start += batchSize)
		{
			std::string command = nm + " " + flags;
			size_t end = std::min(start + batchSize, paths.size());
			for (size_t i = start; i < end; ++i)
			{
				command += " " + Quote(paths[i]);
			}
			command += " 2>/dev/null";
			FILE* pipe = popen(command.c_str(), "r");
			if (!pipe)
			{
				throw std::runtime_error("failed to run " + command);
			}
			std::string current;
			while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe))
			{
				std::string line(buffer.data());
				while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
				{
					line.pop_back();
				}
				if (line.empty())
				{
					continue;
				}
				if (line.back() == ':' && line.find(' ') == std::string::npos)
				{
					current = line.substr(0, line.size() - 1);
					result[current];
					continue;
				}
				if (!current.empty())
				{
					result[current].push_back(line);
				}
			}
			pclose(pipe);
		}
		return result;
	}

	bool ParseNmLine(const std::string& line, char& kind, std::string& name)
	{
		std::istringstream stream(line);
		std::vector<std::string> tokens;
		std::string token;
		while (stream >> token)
		{
			tokens.push_back(token);
		}
		if (tokens.size() < 2 || tokens.size() > 3)
		{
			return false;
		}
		const std::string& type = tokens[tokens.size() - 2];
		if (type.size() != 1)
		{
			return false;
		}
		if (tokens.size() == 3)
		{
			const std::string& address = tokens[0];
			for (char c : address)
			{
				bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
					(c >= 'A' && c <= 'F') || c == '-';
				if (!hex)
				{
					return false;
				}
			}
		}
		kind = type[0];
		name = tokens.back();
		return true;
	}

	bool StartsWith(const std::string& text, const std::string& prefix)
	{
		return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
	}

	bool EndsWith(const std::string& text, const std::string& suffix)
	{
		return text.size() >= suffix.size() &&
			text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
	}

	std::vector<std::string> Split(const std::string& text, char delimiter)
	{
		std::vector<std::string> parts;
		size_t start = 0;
		while (true)
		{
			size_t end = text.find(delimiter, start);
			if (end == std::string::npos)
			{
				parts.push_back(text.substr(start));
				break;
			}
			parts.push_back(text.substr(start, end - start));
			start = end + 1;
		}
		return parts;
	}

	bool ExternalSymbol(const std::string& name)
	{
		if (name.empty() || name[0] != '?')
		{
			return true;
		}
		if (StartsWith(name, "??_") || StartsWith(name, "??2@") || StartsWith(name, "??3@"))
		{
			return true;
		}
		size_t separator = name.find("@@");
		std::string head = separator == std::string::npos ? name : name.substr(0, separator);
		if (head == "std" || EndsWith(head, "@std"))
		{
			return true;
		}
		for (const std::string& part : Split(head, '@'))
		{
			if (!part.empty() && part[0] == '_')
			{
				return true;
			}
		}
		return false;
	}

	bool Exportable(const std::string& name)
	{
		if (name.empty() || SKIP.count(name))
		{
			return false;
		}
		if (name.find_first_of("<>`'.") != std::string::npos)
		{
			return false;
		}
		if (name.find("?1??") != std::string::npos || name.find("@GammaLoadHook@@") != std::string::npos)
		{
			return false;
		}
		for (const std::string& prefix : LOCAL_PREFIXES)
		{
			if (StartsWith(name, prefix))
			{
				return false;
			}
		}
		char first = name[0];
		return first == '?' || (first >= 'A' && first <= 'Z') ||
			(first >= 'a' && first <= 'z') || first == '_';
	}

	void WriteHeader(const std::string& out, const std::vector<std::pair<std::string, bool>>& names)
	{
		size_t slash = out.find_last_of("/\\");
		if (slash != std::string::npos)
		{
			std::string directory = out.substr(0, slash);
			if (!RunCommand("mkdir -p " + Quote(directory)))
			{
				throw std::runtime_error("failed to create directory: " + directory);
			}
		}
		std::ofstream file(out, std::ios::binary);
		if (!file)
		{
			throw std::runtime_error("failed to write " + out);
		}
		file << "#pragma once\n";
		for (const auto& entry : names)
		{
			file << "#pragma comment(linker, \"/EXPORT:" << entry.first;
			if (!entry.second)
			{
				file << ",DATA";
			}
			file << "\")\n";
		}
	}
}

int main(int argc, char** argv)
{
	std::string nm = "/usr/lib/llvm/21/bin/llvm-nm";
	std::string ar = "/usr/lib/llvm/21/bin/llvm-ar";
	std::string out;
	std::vector<std::string> inputs;
	for (int i = 1; i < argc; ++i)
	{
		std::string arg(argv[i]);
		if (arg == "--nm" && i + 1 < argc)
		{
			nm = argv[++i];
		}
		else if (arg == "--ar" && i + 1 < argc)
		{
			ar = argv[++i];
		}
		else if (arg == "--out" && i + 1 < argc)
		{
			out = argv[++i];
		}
		else if (!arg.empty() && arg[0] == '-')
		{
			std::cerr << "unknown option: " << arg << "\n";
			return 1;
		}
		else
		{
			inputs.push_back(arg);
		}
	}
	if (out.empty() || inputs.empty())
	{
		std::cerr << "usage: ExportGameSymbols --nm <llvm-nm> --ar <llvm-ar> --out <header> <inputs...>\n";
		return 1;
	}

	char workTemplate[] = "/tmp/gamma-exportmeplease-XXXXXX";
	char* workDir = mkdtemp(workTemplate);
	if (!workDir)
	{
		std::cerr << "failed to create temporary directory\n";
		return 1;
	}

	try
	{
		std::vector<std::string> rawPaths;
		for (const std::string& input : inputs)
		{
			CollectFiles(input, rawPaths);
		}
		std::vector<std::string> paths = ExpandArchives(rawPaths, ar, workDir);
		std::map<std::string, bool> defined;
		std::map<std::string, std::set<std::string>> sources;
		std::map<std::string, std::set<std::string>> undefined;
		auto definedLines = RunNm(nm, "--defined-only --extern-only --no-demangle", paths);
		for (const auto& entry : definedLines)
		{
			for (const std::string& line : entry.second)
			{
				char kind = 0;
				std::string name;
				if (!ParseNmLine(line, kind, name))
				{
					continue;
				}
				if (FUNC_TYPES.find(kind) != std::string::npos ||
					DATA_TYPES.find(kind) != std::string::npos)
				{
					bool isData = DATA_TYPES.find(kind) != std::string::npos;
					auto it = defined.find(name);
					if (it == defined.end() || (isData && it->second))
					{
						defined[name] = !isData;
					}
					sources[name].insert(entry.first);
				}
			}
		}
		auto undefinedLines = RunNm(nm, "--undefined-only --extern-only --no-demangle", paths);
		for (const auto& entry : undefinedLines)
		{
			for (const std::string& line : entry.second)
			{
				char kind = 0;
				std::string name;
				if (ParseNmLine(line, kind, name) && kind == 'U')
				{
					undefined[entry.first].insert(name);
				}
			}
		}

		std::set<std::string> unsafe;
		for (const auto& entry : undefined)
		{
			for (const std::string& name : entry.second)
			{
				if (defined.count(name) || ExternalSymbol(name))
				{
					continue;
				}
				unsafe.insert(entry.first);
				break;
			}
		}

		std::vector<std::pair<std::string, bool>> names;
		for (const auto& entry : defined)
		{
			if (!Exportable(entry.first))
			{
				continue;
			}
			const std::set<std::string>& origin = sources[entry.first];
			bool hasSafe = false;
			for (const std::string& path : origin)
			{
				if (!unsafe.count(path))
				{
					hasSafe = true;
					break;
				}
			}
			if (hasSafe)
			{
				names.push_back(entry);
			}
		}
		WriteHeader(out, names);
		std::string label = "Game";
		size_t slash = out.find_last_of("/\\");
		std::string fileName = slash == std::string::npos ? out : out.substr(slash + 1);
		const std::string suffix = ".Exports.h";
		if (fileName.size() > suffix.size() &&
			fileName.compare(fileName.size() - suffix.size(), suffix.size(), suffix) == 0)
		{
			label = fileName.substr(0, fileName.size() - suffix.size());
		}
		std::cout << label << ": " << names.size() << " game symbols from " << paths.size() << " inputs (" << unsafe.size() << " skipped)\n";
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << "\n";
		RunCommand("rm -rf " + Quote(workDir));
		return 1;
	}
	RunCommand("rm -rf " + Quote(workDir));
	return 0;
}
