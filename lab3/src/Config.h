#pragma once

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// key = value lines. Blank lines and lines starting with # are skipped,
// spaces around key and value are trimmed. Keys keep their file order,
// which matters for station.* lines.
class Config final {
public:
    using Entry = std::pair<std::string, std::string>;

    // Throws std::filesystem::filesystem_error when the file cannot be opened.
    static Config load(const std::string& path);

    Config(const std::string& sourceName, std::vector<Entry> fileEntries,
           std::vector<std::string> ignored);

    std::optional<std::string> get(const std::string& key) const;
    std::string getOr(const std::string& key, const std::string& fallback) const;
    std::optional<std::string> operator[](const std::string& key) const;

    // Every entry whose key starts with prefix, in file order.
    std::vector<Entry> withPrefix(const std::string& prefix) const;

    // Lines that were not key = value, or repeated keys, as readable notes.
    const std::vector<std::string>& ignoredLines() const;
    const std::string& getSource() const;

private:
    const std::string source;
    const std::vector<Entry> entries;
    const std::vector<std::string> ignored;
    std::map<std::string, std::size_t> index;
};
