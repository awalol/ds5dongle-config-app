#include "I18n.h"
#include "i18n_data.h"   // 由 CMake 从 i18n/*.json 生成
#include <sstream>
#include <iostream>

I18n& I18n::getInstance() {
    static I18n instance;
    return instance;
}

I18n::I18n() : m_currentLang("en_US") {
    loadLanguage("en_US");
}

bool I18n::loadLanguage(const std::string& langCode) {
    const char* src = (langCode == "zh_CN") ? k_zh_CN :
                      (langCode == "en_US") ? k_en_US : nullptr;
    if (!src) return false;
    try {
        m_translations = nlohmann::json::parse(src);
        m_currentLang  = langCode;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "i18n parse error: " << e.what() << std::endl;
        return false;
    }
}

std::string I18n::tr(const std::string& key) const { return getNestedValue(key); }

std::string I18n::getNestedValue(const std::string& key) const {
    std::istringstream ss(key);
    std::string token;
    nlohmann::json cur = m_translations;
    while (std::getline(ss, token, '.')) {
        if (!cur.contains(token)) return key;
        cur = cur[token];
    }
    return cur.is_string() ? cur.get<std::string>() : key;
}

void I18n::setLanguage(const std::string& langCode) { loadLanguage(langCode); }
std::string I18n::getCurrentLanguage() const { return m_currentLang; }
std::vector<std::string> I18n::getSupportedLanguages() const { return {"zh_CN", "en_US"}; }
