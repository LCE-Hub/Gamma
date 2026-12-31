#include "stdafx.h"
#include "Sym/SymDatabase.h"
#include "Sym/SymGenerator.h"
#include <dbghelp.h>
namespace
{
	const uint8_t KIND_FUNCTION = 1;
	const uint8_t KIND_METHOD = 2;
	const uint8_t KIND_STATIC_METHOD = 3;
	const uint8_t KIND_DATA = 4;
	struct GenEntry
	{
		std::string Mangled;
		std::string Display;
		std::string Signature;
		std::string ClassName;
		uint32_t Rva = 0;
		uint8_t Kind = 0;
		uint16_t ClassIndex = 0xFFFF;
	};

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

	void ParseMangled(const std::string& name, std::string& className, std::string& shortName)
	{
		className.clear();
		if (name.empty() || name[0] != '?')
		{
			shortName = name;
			return;
		}
		std::vector<std::string> parts = Split(name, '@');
		if (name.size() >= 4 && name[1] == '?')
		{
			std::string code = name.substr(2, 2);
			std::string cls = parts.size() > 1 ? parts[1] : std::string();
			if (cls.empty() || cls[0] == '?')
			{
				shortName = name;
				return;
			}
			className = cls;
			shortName = (code == "1" || code == "G" || code == "E" ? "~" : "") + cls;
			return;
		}
		shortName = parts[0].substr(1);
		std::string joined;
		for (size_t i = 1; i < parts.size(); ++i)
		{
			const std::string& part = parts[i];
			if (part.empty() || part[0] == '$' || part[0] == '?')
			{
				break;
			}
			if (!joined.empty())
			{
				joined += "::";
			}
			joined += part;
		}
		className = joined;
	}

	std::string Demangle(const char* mangled)
	{
		char buffer[4096] = {};
		DWORD length = UnDecorateSymbolName(mangled, buffer, sizeof(buffer), UNDNAME_COMPLETE);
		return length > 0 ? std::string(buffer, length) : std::string(mangled);
	}

	const IMAGE_SECTION_HEADER* FindSection(const IMAGE_NT_HEADERS64* nt, uint32_t rva)
	{
		const IMAGE_SECTION_HEADER* sections = IMAGE_FIRST_SECTION(nt);
		for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i)
		{
			const IMAGE_SECTION_HEADER& section = sections[i];
			uint32_t virtualSize = section.Misc.VirtualSize;
			uint32_t span = virtualSize > section.SizeOfRawData ? virtualSize : section.SizeOfRawData;
			if (section.VirtualAddress <= rva && rva < section.VirtualAddress + span)
			{
				return &section;
			}
		}
		return nullptr;
	}

	bool CompareEntries(const GenEntry& a, const GenEntry& b)
	{
		bool aClass = !a.ClassName.empty();
		bool bClass = !b.ClassName.empty();
		if (aClass != bClass)
		{
			return !aClass;
		}
		if (a.ClassName != b.ClassName)
		{
			return a.ClassName < b.ClassName;
		}
		if (a.Display != b.Display)
		{
			return a.Display < b.Display;
		}
		return a.Rva < b.Rva;
	}

	struct StringHeap
	{
		std::vector<BYTE> Data;
		std::unordered_map<std::string, uint32_t> Offsets;
		void Intern(const std::string& text, uint32_t& offset, uint32_t& length)
		{
			auto it = Offsets.find(text);
			if (it != Offsets.end())
			{
				offset = it->second;
				length = static_cast<uint16_t>(text.size());
				return;
			}
			offset = static_cast<uint32_t>(Data.size());
			length = static_cast<uint16_t>(text.size());
			Offsets.emplace(text, offset);
			Data.insert(Data.end(), text.begin(), text.end());
			Data.push_back(0);
		}
	};

	bool WriteFile(const std::string& path, const std::vector<BYTE>& blob)
	{
		FILE* file = fopen(path.c_str(), "wb");
		if (!file)
		{
			return false;
		}
		size_t written = fwrite(blob.data(), 1, blob.size(), file);
		fclose(file);
		return written == blob.size();
	}
}

bool SymGenerator::Generate(HMODULE gameModule, const std::string& outputPath, std::string& error)
{
	const BYTE* base = reinterpret_cast<const BYTE*>(gameModule);
	if (!base)
	{
		error = "invalid module handle";
		return false;
	}
	const IMAGE_DOS_HEADER* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
	if (dos->e_magic != IMAGE_DOS_SIGNATURE)
	{
		error = "missing DOS signature";
		return false;
	}
	const IMAGE_NT_HEADERS64* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
	{
		error = "invalid PE32+ header";
		return false;
	}
	const IMAGE_DATA_DIRECTORY& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
	if (directory.VirtualAddress == 0 || directory.Size == 0)
	{
		error = "no export directory";
		return false;
	}
	const IMAGE_EXPORT_DIRECTORY* exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + directory.VirtualAddress);
	const DWORD* functions = reinterpret_cast<const DWORD*>(base + exports->AddressOfFunctions);
	const DWORD* names = reinterpret_cast<const DWORD*>(base + exports->AddressOfNames);
	const WORD* ordinals = reinterpret_cast<const WORD*>(base + exports->AddressOfNameOrdinals);
	std::vector<GenEntry> symbols;
	symbols.reserve(exports->NumberOfNames);
	for (DWORD i = 0; i < exports->NumberOfNames; ++i)
	{
		WORD ordinal = ordinals[i];
		if (ordinal >= exports->NumberOfFunctions)
		{
			continue;
		}
		uint32_t rva = functions[ordinal];
		if (rva >= directory.VirtualAddress && rva < directory.VirtualAddress + directory.Size)
		{
			continue;
		}
		const char* rawName = reinterpret_cast<const char*>(base + names[i]);
		size_t nameLength = strnlen_s(rawName, 4096);
		if (nameLength == 0)
		{
			continue;
		}
		std::string mangled(rawName, nameLength);
		const IMAGE_SECTION_HEADER* section = FindSection(nt, rva);
		bool isCode = section && (section->Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
		std::string className;
		std::string shortName;
		ParseMangled(mangled, className, shortName);
		std::string signature = mangled[0] == '?' ? Demangle(rawName) : mangled;
		uint8_t kind = KIND_FUNCTION;
		if (!isCode)
		{
			kind = KIND_DATA;
		}
		else if (!className.empty())
		{
			kind = signature.find("static") != std::string::npos ? KIND_STATIC_METHOD : KIND_METHOD;
		}
		GenEntry entry;
		entry.Mangled = mangled;
		entry.Display = className.empty() ? shortName : className + "::" + shortName;
		entry.Signature = signature;
		entry.ClassName = className;
		entry.Rva = rva;
		entry.Kind = kind;
		symbols.push_back(std::move(entry));
	}
	std::sort(symbols.begin(), symbols.end(), CompareEntries);
	std::unordered_map<std::string, uint16_t> classIndex;
	std::vector<std::string> classNames;
	for (GenEntry& entry : symbols)
	{
		if (entry.ClassName.empty())
		{
			continue;
		}
		auto it = classIndex.find(entry.ClassName);
		if (it != classIndex.end())
		{
			entry.ClassIndex = it->second;
			continue;
		}
		if (classNames.size() >= 0xFFFF)
		{
			continue;
		}
		uint16_t index = static_cast<uint16_t>(classNames.size());
		classIndex.emplace(entry.ClassName, index);
		classNames.push_back(entry.ClassName);
		entry.ClassIndex = index;
	}

	std::vector<SymClassRecord> classRecords(classNames.size());
	uint16_t currentClass = 0xFFFF;
	for (uint32_t i = 0; i < symbols.size(); ++i)
	{
		uint16_t index = symbols[i].ClassIndex;
		if (index != currentClass)
		{
			if (index != 0xFFFF)
			{
				classRecords[index].SymbolStart = i;
			}
			currentClass = index;
		}
		if (index != 0xFFFF)
		{
			++classRecords[index].SymbolCount;
		}
	}

	StringHeap heap;
	for (size_t i = 0; i < classRecords.size(); ++i)
	{
		heap.Intern(classNames[i], classRecords[i].NameOffset, classRecords[i].NameLength);
	}
	std::vector<SymSymbolRecord> symbolRecords;
	symbolRecords.reserve(symbols.size());
	for (const GenEntry& entry : symbols)
	{
		SymSymbolRecord record = {};
		uint32_t displayLength = 0;
		uint32_t mangledLength = 0;
		uint32_t signatureLength = 0;
		heap.Intern(entry.Display, record.DisplayOffset, displayLength);
		heap.Intern(entry.Mangled, record.MangledOffset, mangledLength);
		heap.Intern(entry.Signature, record.SignatureOffset, signatureLength);
		record.DisplayLength = static_cast<uint16_t>(displayLength);
		record.MangledLength = static_cast<uint16_t>(mangledLength);
		record.SignatureLength = static_cast<uint16_t>(signatureLength);
		record.Kind = entry.Kind;
		record.Flags = 0;
		record.ClassIndex = entry.ClassIndex;
		record.Rva = entry.Rva;
		record.Reserved = 0;
		symbolRecords.push_back(record);
	}

	SymHeader header = {};
	std::memcpy(header.Magic, "GAMS", 4);
	header.Version = 1;
	header.Flags = 0;
	header.SymbolCount = static_cast<uint32_t>(symbolRecords.size());
	header.ClassCount = static_cast<uint32_t>(classRecords.size());
	header.StringSize = static_cast<uint32_t>(heap.Data.size());
	header.Reserved = 0;
	header.ImageBase = nt->OptionalHeader.ImageBase;
	std::vector<BYTE> blob;
	blob.reserve(sizeof(header) + classRecords.size() * sizeof(SymClassRecord) + symbolRecords.size() * sizeof(SymSymbolRecord) + heap.Data.size());
	const BYTE* headerBytes = reinterpret_cast<const BYTE*>(&header);
	blob.insert(blob.end(), headerBytes, headerBytes + sizeof(header));
	for (const SymClassRecord& record : classRecords)
	{
		const BYTE* bytes = reinterpret_cast<const BYTE*>(&record);
		blob.insert(blob.end(), bytes, bytes + sizeof(record));
	}
	for (const SymSymbolRecord& record : symbolRecords)
	{
		const BYTE* bytes = reinterpret_cast<const BYTE*>(&record);
		blob.insert(blob.end(), bytes, bytes + sizeof(record));
	}
	blob.insert(blob.end(), heap.Data.begin(), heap.Data.end());
	if (!WriteFile(outputPath, blob))
	{
		error = "failed to write " + outputPath;
		return false;
	}
	return true;
}
