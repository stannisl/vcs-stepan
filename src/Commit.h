#pragma once

#include <string>
#include <vector>

#include "FileSnapshot.h"

// Объект коммита с метаданными и полным снимком файлов.
class Commit {
public:
    std::string hash;
    std::string message;
    std::string timestamp;
    std::string parentHash;
    std::vector<FileSnapshot> files;

    static std::string generateHash(const std::string& message,
                                    const std::string& timestamp,
                                    const std::string& parentHash,
                                    const std::vector<FileSnapshot>& files);
    nlohmann::json toJson() const;
    static Commit fromJson(const nlohmann::json& jsonValue);
    const FileSnapshot* findFile(const std::string& path) const;
};
