#pragma once
#include "../stdafx.h"
class SymGenerator
{
public:
	static bool Generate(HMODULE gameModule, const std::string& outputPath, std::string& error);
};
