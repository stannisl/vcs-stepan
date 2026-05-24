#pragma once

#include <string>
#include <vector>

#include "Commit.h"

// Представляет рабочую директорию пользователя и операции над файлами.
class WorkingDirectory {
public:
    explicit WorkingDirectory(const std::string& rootPath);
    std::vector<std::string> getAllFiles() const;
    std::string readFile(const std::string& relativePath) const;
    void writeFile(const std::string& relativePath, const std::string& content) const;
    void removeFile(const std::string& relativePath) const;
    void restoreFromCommit(const Commit& commit) const;
    bool fileExists(const std::string& relativePath) const;

private:
    std::string rootPath_;
};
