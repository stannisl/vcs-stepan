#include "FileSnapshot.h"

nlohmann::json FileSnapshot::toJson() const {
    return {{"path", path}, {"checksum", checksum}, {"content", content}};
}

FileSnapshot FileSnapshot::fromJson(const nlohmann::json& jsonValue) {
    FileSnapshot snapshot;
    snapshot.path = jsonValue.at("path").get<std::string>();
    snapshot.checksum = jsonValue.at("checksum").get<std::string>();
    snapshot.content = jsonValue.at("content").get<std::string>();
    return snapshot;
}
