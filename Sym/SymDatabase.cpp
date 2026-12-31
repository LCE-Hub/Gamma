#include "stdafx.h"
#include "Sym/SymDatabase.h"
namespace
{
	std::string ReadString(const BYTE* heap, size_t size, uint32_t offset, uint16_t length)
	{
		if (offset >= size || length > size - offset)
		{
			return std::string();
		}
		return std::string(reinterpret_cast<const char*>(heap + offset), length);
	}

	std::string ShortName(const std::string& display)
	{
		size_t pos = display.rfind("::");
		return pos == std::string::npos ? display : display.substr(pos + 2);
	}
}

bool SymDatabase::Load(const std::string& path, HMODULE gameModule)
{
	Clear();
	m_gameModule = gameModule;
	FILE* file = fopen(path.c_str(), "rb");
	if (!file)
	{
		return false;
	}
	fseek(file, 0, SEEK_END);
	long fileSize = ftell(file);
	fseek(file, 0, SEEK_SET);
	if (fileSize < static_cast<long>(sizeof(SymHeader)))
	{
		fclose(file);
		return false;
	}
	std::vector<BYTE> buffer(static_cast<size_t>(fileSize));
	size_t read = fread(buffer.data(), 1, buffer.size(), file);
	fclose(file);
	if (read != buffer.size())
	{
		return false;
	}

	SymHeader header = {};
	std::memcpy(&header, buffer.data(), sizeof(header));
	if (std::memcmp(header.Magic, "GAMS", 4) != 0 || header.Version != 1)
	{
		return false;
	}
	size_t classOffset = sizeof(SymHeader);
	size_t symbolOffset = classOffset + static_cast<size_t>(header.ClassCount) * sizeof(SymClassRecord);
	size_t heapOffset = symbolOffset + static_cast<size_t>(header.SymbolCount) * sizeof(SymSymbolRecord);
	if (heapOffset > buffer.size() || heapOffset + header.StringSize > buffer.size())
	{
		return false;
	}
	const BYTE* heap = buffer.data() + heapOffset;
	std::vector<std::string> classNames(header.ClassCount);
	for (uint32_t i = 0; i < header.ClassCount; ++i)
	{
		SymClassRecord record = {};
		std::memcpy(&record, buffer.data() + classOffset + static_cast<size_t>(i) * sizeof(record), sizeof(record));
		classNames[i] = ReadString(heap, header.StringSize, record.NameOffset, record.NameLength);
	}

	m_entries.reserve(header.SymbolCount);
	for (uint32_t i = 0; i < header.SymbolCount; ++i)
	{
		SymSymbolRecord record = {};
		std::memcpy(&record, buffer.data() + symbolOffset + static_cast<size_t>(i) * sizeof(record), sizeof(record));
		SymEntry entry = {};
		entry.Display = ReadString(heap, header.StringSize, record.DisplayOffset, record.DisplayLength);
		entry.Mangled = ReadString(heap, header.StringSize, record.MangledOffset, record.MangledLength);
		entry.Signature = ReadString(heap, header.StringSize, record.SignatureOffset, record.SignatureLength);
		entry.Rva = record.Rva;
		entry.Kind = record.Kind;
		if (record.ClassIndex < header.ClassCount)
		{
			entry.ClassName = classNames[record.ClassIndex];
		}
		size_t index = m_entries.size();
		m_entries.push_back(std::move(entry));
		m_byMangled.emplace(m_entries[index].Mangled, index);
		m_byDisplay.emplace(m_entries[index].Display, index);
	}
	return true;
}

void SymDatabase::Clear()
{
	m_gameModule = nullptr;
	m_entries.clear();
	m_byMangled.clear();
	m_byDisplay.clear();
}

void* SymDatabase::Address(uint32_t rva) const
{
	return m_gameModule ? reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_gameModule) + rva) : nullptr;
}

const SymEntry* SymDatabase::Find(const char* name) const
{
	if (!name || !*name)
	{
		return nullptr;
	}
	auto mangled = m_byMangled.find(name);
	if (mangled != m_byMangled.end())
	{
		return &m_entries[mangled->second];
	}
	auto display = m_byDisplay.find(name);
	if (display != m_byDisplay.end())
	{
		return &m_entries[display->second];
	}
	if (std::strchr(name, ':') == nullptr)
	{
		std::string suffix = "::";
		suffix += name;
		for (const SymEntry& entry : m_entries)
		{
			if (entry.Display.size() > suffix.size() &&
				entry.Display.compare(entry.Display.size() - suffix.size(), suffix.size(), suffix) == 0)
			{
				return &entry;
			}
		}
	}
	return nullptr;
}

const SymEntry* SymDatabase::Find(const char* className, const char* methodName) const
{
	if (!className || !methodName)
	{
		return nullptr;
	}
	for (const SymEntry& entry : m_entries)
	{
		if (entry.ClassName == className && ShortName(entry.Display) == methodName)
		{
			return &entry;
		}
	}
	return nullptr;
}

std::vector<const SymEntry*> SymDatabase::FindAll(const char* className, const char* methodName) const
{
	std::vector<const SymEntry*> result;
	if (!className || !methodName)
	{
		return result;
	}
	for (const SymEntry& entry : m_entries)
	{
		if (entry.ClassName == className && ShortName(entry.Display) == methodName)
		{
			result.push_back(&entry);
		}
	}
	return result;
}

void* SymDatabase::Resolve(const char* name) const
{
	const SymEntry* entry = Find(name);
	return entry ? Address(entry->Rva) : nullptr;
}

void* SymDatabase::Resolve(const char* className, const char* methodName) const
{
	const SymEntry* entry = Find(className, methodName);
	return entry ? Address(entry->Rva) : nullptr;
}

void* SymDatabase::ResolveSignature(const char* fragment) const
{
	if (!fragment || !*fragment)
	{
		return nullptr;
	}
	for (const SymEntry& entry : m_entries)
	{
		if (entry.Signature.find(fragment) != std::string::npos)
		{
			return Address(entry.Rva);
		}
	}
	return nullptr;
}

size_t SymDatabase::Size() const
{
	return m_entries.size();
}
