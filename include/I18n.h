#ifndef DS5DONGLE_I18N_H
#define DS5DONGLE_I18N_H

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

class I18n {
public:
    static I18n& getInstance();

    // 加载语言文件
    bool loadLanguage(const std::string& langCode);

    // 获取翻译文本
    std::string tr(const std::string& key) const;

    // 设置当前语言
    void setLanguage(const std::string& langCode);

    // 获取当前语言
    std::string getCurrentLanguage() const;

    // 获取支持的语言列表
    std::vector<std::string> getSupportedLanguages() const;

private:
    I18n();
    I18n(const I18n&) = delete;
    I18n& operator=(const I18n&) = delete;

    nlohmann::json m_translations;
    std::string m_currentLang;
    std::string m_i18nPath;

    // 解析嵌套的 JSON 键（例如 "menu.file"）
    std::string getNestedValue(const std::string& key) const;
};

// 便捷宏
#define TR(key) I18n::getInstance().tr(key)

#endif // DS5DONGLE_I18N_H
