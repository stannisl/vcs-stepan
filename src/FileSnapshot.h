#pragma once

#include <string>

#include "../include/json.hpp"

// Снимок одного файла в составе коммита.
struct FileSnapshot {
    std::string path;
    std::string checksum;
    std::string content;

    nlohmann::json toJson() const;
    static FileSnapshot fromJson(const nlohmann::json& jsonValue);
};
