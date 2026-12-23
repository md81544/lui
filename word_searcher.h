#pragma once

#include <filesystem>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace wordSearcher {

class WordSearcher final {
public:
    WordSearcher(
        std::filesystem::path wordsFile,
        std::filesystem::path thesaurusFile,
        std::filesystem::path definitionsFile,
        std::filesystem::path phrasesFile);
    ~WordSearcher();
    // Doesn't make sense to copy this class:
    WordSearcher(const WordSearcher&) = delete;
    WordSearcher& operator=(const WordSearcher&) = delete;

    std::vector<std::string> lookup(std::string_view pattern, std::string letters) const;
    std::vector<std::string> definitions(const std::vector<std::string>& words);
    std::string definitionSummary(const std::string& word) const;
    std::vector<std::string> definitions(std::string_view word);
    std::vector<std::string> thesaurus(std::string_view word);

private:
    std::vector<std::string> m_words;
    std::unordered_map<std::string, std::vector<std::string>> m_thesaurus;
    std::unordered_map<std::string, std::vector<std::string>> m_definitions;
};

} // namespace wordSearcher
