#include "FileSink.h"

#include <cerrno>
#include <filesystem>
#include <system_error>

FileSink::FileSink(const std::string& path) : filePath(path), out(path, std::ios::app) {
    if (!out.is_open()) {
        // the standard library already has a type for "this file did not open"
        throw std::filesystem::filesystem_error("cannot open log file for appending", filePath,
                                                std::error_code(errno, std::generic_category()));
    }
}

void FileSink::write(const std::string& line) {
    out << line << '\n';
    out.flush();
}

const std::string& FileSink::path() const {
    return filePath;
}
