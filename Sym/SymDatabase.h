#pragma once
#include "../stdafx.h"
#pragma pack(push, 1)
struct SymHeader
{
	char Magic[4];
	uint16_t Version;
	uint16_t Flags;
	uint32_t SymbolCount;
	uint32_t ClassCount;
	uint32_t StringSize;
	uint32_t Reserved;
	uint64_t ImageBase;
};

struct SymClassRecord
{
	uint32_t NameOffset;
	uint32_t NameLength;
	uint32_t SymbolStart;
	uint32_t SymbolCount;
};

struct SymSymbolRecord
{
	uint32_t DisplayOffset;
	uint16_t DisplayLength;
	uint8_t Kind;
	uint8_t Flags;
	uint32_t MangledOffset;
	uint16_t MangledLength;
	uint16_t ClassIndex;
	uint32_t Rva;
	uint32_t SignatureOffset;
	uint16_t SignatureLength;
	uint16_t Reserved;
};
#pragma pack(pop)
static_assert(sizeof(SymHeader) == 32, "SymHeader size mismatch"); //neo: static_assert is so peak
static_assert(sizeof(SymClassRecord) == 16, "SymClassRecord size mismatch");
static_assert(sizeof(SymSymbolRecord) == 28, "SymSymbolRecord size mismatch");
struct SymEntry
{
	std::string Mangled;
	std::string Display;
	std::string Signature;
	std::string ClassName;
	uint32_t Rva;
	uint8_t Kind;
};

class SymDatabase
{
public:
	bool Load(const std::string& path, HMODULE gameModule);
	void Clear();
	void* Address(uint32_t rva) const;
	void* Resolve(const char* name) const;
	void* Resolve(const char* className, const char* methodName) const;
	void* ResolveSignature(const char* fragment) const;
	const SymEntry* Find(const char* name) const;
	const SymEntry* Find(const char* className, const char* methodName) const;
	std::vector<const SymEntry*> FindAll(const char* className, const char* methodName) const;
	size_t Size() const;

private:
	HMODULE m_gameModule = nullptr;
	std::vector<SymEntry> m_entries;
	std::unordered_map<std::string, size_t> m_byMangled;
	std::unordered_map<std::string, size_t> m_byDisplay;
};
