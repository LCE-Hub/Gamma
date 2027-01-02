#pragma once
#include <string>
#include <unordered_map>
class GammaI18n
{
public:
	static GammaI18n& Get();
	bool LoadLocaleFile(const std::string& path);
	bool LoadModLocale(const std::string& modDir, const std::string& lang);
	const char* Translate(const std::string& key) const;
	void RegisterString(int id, const std::wstring& value);
	const wchar_t* GetString(int id) const;
	int GetOrAssignId(const std::string& key);
	int GetId(const std::string& key) const;
	const char* TranslateId(int id) const;
	const std::unordered_map<int, std::wstring>& GetStrings() const;
	void Clear();
private:
	std::unordered_map<std::string, std::string> m_values;
	std::unordered_map<int, std::wstring> m_strings;
	std::unordered_map<std::string, int> m_ids;
	std::unordered_map<int, std::string> m_idKeys;
	int m_nextId = 50000;
};
