#include "I18n.h"
#include <cctype>
#include <fstream>
namespace //neo: i handrolled a json parser here because there's no need for complexity
{
	void SkipSpace(const std::string& text, size_t& pos)
	{
		while (pos < text.size() && std::isspace((unsigned char)text[pos]))
		{
			++pos;
		}
	}

	bool ParseString(const std::string& text, size_t& pos, std::string& out)
	{
		out.clear();
		if (pos >= text.size() || text[pos] != '"')
		{
			return false;
		}
		++pos;
		while (pos < text.size())
		{
			char c = text[pos++];
			if (c == '"')
			{
				return true;
			}
			if (c == '\\')
			{
				if (pos >= text.size())
				{
					return false;
				}
				char e = text[pos++];
				switch (e)
				{
				case '"': out.push_back('"'); break;
				case '\\': out.push_back('\\'); break;
				case '/': out.push_back('/'); break;
				case 'b': out.push_back('\b'); break;
				case 'f': out.push_back('\f'); break;
				case 'n': out.push_back('\n'); break;
				case 'r': out.push_back('\r'); break;
				case 't': out.push_back('\t'); break;
				case 'u':
				{
					if (pos + 4 > text.size())
					{
						return false;
					}
					unsigned int value = 0;
					for (int i = 0; i < 4; ++i)
					{
						char h = text[pos++];
						value <<= 4;
						if (h >= '0' && h <= '9') value |= (unsigned int)(h - '0');
						else if (h >= 'a' && h <= 'f') value |= (unsigned int)(h - 'a' + 10);
						else if (h >= 'A' && h <= 'F') value |= (unsigned int)(h - 'A' + 10);
						else return false;
					}
					if (value <= 0x7F)
					{
						out.push_back((char)value);
					}
					else if (value <= 0x7FF)
					{
						out.push_back((char)(0xC0 | ((value >> 6) & 0x1F)));
						out.push_back((char)(0x80 | (value & 0x3F)));
					}
					else
					{
						out.push_back((char)(0xE0 | ((value >> 12) & 0x0F)));
						out.push_back((char)(0x80 | ((value >> 6) & 0x3F)));
						out.push_back((char)(0x80 | (value & 0x3F)));
					}
					break;
				}
				default:
					out.push_back(e);
					break;
				}
				continue;
			}
			out.push_back(c);
		}
		return false;
	}
}

GammaI18n& GammaI18n::Get()
{
	static GammaI18n instance;
	return instance;
}

bool GammaI18n::LoadLocaleFile(const std::string& path)
{
	std::ifstream in(path.c_str(), std::ios::binary);
	if (!in.is_open())
	{
		return false;
	}
	std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	size_t pos = 0;
	SkipSpace(text, pos);
	if (pos >= text.size() || text[pos] != '{')
	{
		return false;
	}
	++pos;
	while (pos < text.size())
	{
		SkipSpace(text, pos);
		if (pos < text.size() && text[pos] == '}')
		{
			++pos;
			return true;
		}
		std::string key;
		if (!ParseString(text, pos, key))
		{
			return false;
		}
		SkipSpace(text, pos);
		if (pos >= text.size() || text[pos] != ':')
		{
			return false;
		}
		++pos;
		SkipSpace(text, pos);
		std::string value;
		if (!ParseString(text, pos, value))
		{
			return false;
		}
		m_values[key] = value;
		if (!key.empty())
		{
			bool numeric = true;
			for (size_t i = 0; i < key.size(); ++i)
			{
				if (key[i] < '0' || key[i] > '9')
				{
					numeric = false;
					break;
				}
			}
			std::wstring wide;
			wide.reserve(value.size());
			for (size_t i = 0; i < value.size(); )
			{
				unsigned char c = (unsigned char)value[i];
				unsigned int cp = 0;
				size_t n = 1;
				if ((c & 0x80) == 0) { cp = c; n = 1; }
				else if ((c & 0xE0) == 0xC0 && i + 1 < value.size()) { cp = ((unsigned int)(c & 0x1F) << 6) | (unsigned int)(value[i + 1] & 0x3F); n = 2; }
				else if ((c & 0xF0) == 0xE0 && i + 2 < value.size()) { cp = ((unsigned int)(c & 0x0F) << 12) | ((unsigned int)(value[i + 1] & 0x3F) << 6) | (unsigned int)(value[i + 2] & 0x3F); n = 3; }
				else { cp = c; n = 1; }
				wide.push_back((wchar_t)cp);
				i += n;
			}
			if (numeric)
			{
				m_strings[std::atoi(key.c_str())] = wide;
			}
			else
			{
				m_strings[GetOrAssignId(key)] = wide;
			}
		}
		SkipSpace(text, pos);
		if (pos < text.size() && text[pos] == ',')
		{
			++pos;
			continue;
		}
		if (pos < text.size() && text[pos] == '}')
		{
			++pos;
			return true;
		}
	}
	return false;
}

bool GammaI18n::LoadModLocale(const std::string& modDir, const std::string& lang)
{
	if (modDir.empty() || lang.empty())
	{
		return false;
	}
	std::string path = modDir;
	char last = path.empty() ? '\0' : path[path.size() - 1];
	if (last != '\\' && last != '/')
	{
		path += "\\";
	}
	path += "locale\\";
	path += lang;
	path += ".json";
	return LoadLocaleFile(path);
}

const char* GammaI18n::Translate(const std::string& key) const
{
	auto it = m_values.find(key);
	if (it == m_values.end())
	{
		return nullptr;
	}
	return it->second.c_str();
}

void GammaI18n::RegisterString(int id, const std::wstring& value)
{
	m_strings[id] = value;
}

const wchar_t* GammaI18n::GetString(int id) const
{
	auto it = m_strings.find(id);
	if (it == m_strings.end())
	{
		return nullptr;
	}
	return it->second.c_str();
}

int GammaI18n::GetOrAssignId(const std::string& key)
{
	auto it = m_ids.find(key);
	if (it != m_ids.end())
	{
		return it->second;
	}
	int id = m_nextId++;
	m_ids[key] = id;
	m_idKeys[id] = key;
	return id;
}

int GammaI18n::GetId(const std::string& key) const
{
	auto it = m_ids.find(key);
	if (it == m_ids.end())
	{
		return -1;
	}
	return it->second;
}

const char* GammaI18n::TranslateId(int id) const
{
	auto keyIt = m_idKeys.find(id);
	if (keyIt == m_idKeys.end())
	{
		return "";
	}
	return Translate(keyIt->second);
}

const std::unordered_map<int, std::wstring>& GammaI18n::GetStrings() const
{
	return m_strings;
}

void GammaI18n::Clear()
{
	m_values.clear();
	m_strings.clear();
	m_ids.clear();
	m_idKeys.clear();
	m_nextId = 50000;
}
