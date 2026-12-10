#include "Config.h"

#include <cerrno>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace {

std::string trim(const std::string& s) {
    const auto start = s.find_first_not_of(" \t\r");
    if (start == std::string::npos) {
        return "";
    }
    const auto end = s.find_last_not_of(" \t\r");
    return s.substr(start, end - start + 1);
}

} // namespace

Config Config::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        const int code = errno != 0 ? errno : ENOENT;
        throw std::filesystem::filesystem_error("cannot open config file", path,
                                                std::error_code(code, std::generic_category()));
    }

    std::vector<Entry> entries;
    std::vector<std::string> ignored;
    std::map<std::string, std::size_t> seen;
    std::string raw;
    int lineNumber = 0;
    while (std::getline(file, raw)) {
        lineNumber++;
        const std::string line = trim(raw);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            ignored.push_back("line " + std::to_string(lineNumber) + " is not key = value: '" + line + "'");
            continue;
        }
        const std::string key = trim(line.substr(0, eq));
        const std::string value = trim(line.substr(eq + 1));
        if (key.empty()) {
            ignored.push_back("line " + std::to_string(lineNumber) + " has no key: '" + line + "'");
            continue;
        }
        const auto previous = seen.find(key);
        if (previous != seen.end()) {
            ignored.push_back("line " + std::to_string(lineNumber) + " repeats '" + key + "', the later value wins");
            entries[previous->second].second = value;
            continue;
        }
        seen[key] = entries.size();
        entries.emplace_back(key, value);
    }
    return Config(path, std::move(entries), std::move(ignored));
}

Config::Config(const std::string& sourceName, std::vector<Entry> fileEntries,
               std::vector<std::string> ignoredNotes)
    : source(sourceName), entries(std::move(fileEntries)), ignored(std::move(ignoredNotes)) {
    for (std::size_t i = 0; i < entries.size(); i++) {
        index[entries[i].first] = i;
    }
}

std::optional<std::string> Config::get(const std::string& key) const {
    const auto found = index.find(key);
    if (found == index.end()) {
        return std::nullopt;
    }
    return entries[found->second].second;
}

std::string Config::getOr(const std::string& key, const std::string& fallback) const {
    return get(key).value_or(fallback);
}

std::optional<std::string> Config::operator[](const std::string& key) const {
    return get(key);
}

std::vector<Config::Entry> Config::withPrefix(const std::string& prefix) const {
    std::vector<Entry> matches;
    for (const Entry& entry : entries) {
        if (entry.first.rfind(prefix, 0) == 0) {
            matches.push_back(entry);
        }
    }
    return matches;
}

const std::vector<std::string>& Config::ignoredLines() const {
    return ignored;
}

const std::string& Config::getSource() const {
    return source;
}
