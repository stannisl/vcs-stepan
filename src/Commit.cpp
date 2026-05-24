#include "Commit.h"

#include "Utils.h"

std::string Commit::generateHash(const std::string& messageValue,
                                 const std::string& timestampValue,
                                 const std::string& parentHashValue,
                                 const std::vector<FileSnapshot>& fileSnapshots) {
    std::string payload = messageValue + timestampValue + parentHashValue;
    for (const FileSnapshot& file : fileSnapshots) {
        payload += file.path;
    }
    return Utils::hashString(payload);
}

nlohmann::json Commit::toJson() const {
    nlohmann::json fileList = nlohmann::json::array();
    for (const FileSnapshot& file : files) {
        fileList.push_back(file.toJson());
    }
    return {{"hash", hash},
            {"message", message},
            {"timestamp", timestamp},
            {"parent", parentHash},
            {"files", fileList}};
}

Commit Commit::fromJson(const nlohmann::json& jsonValue) {
    Commit commit;
    commit.hash = jsonValue.at("hash").get<std::string>();
    commit.message = jsonValue.at("message").get<std::string>();
    commit.timestamp = jsonValue.at("timestamp").get<std::string>();
    commit.parentHash = jsonValue.at("parent").get<std::string>();
    for (const auto& fileItem : jsonValue.at("files")) {
        commit.files.push_back(FileSnapshot::fromJson(fileItem));
    }
    return commit;
}

const FileSnapshot* Commit::findFile(const std::string& filePath) const {
    for (const FileSnapshot& file : files) {
        if (file.path == filePath) {
            return &file;
        }
    }
    return nullptr;
}
