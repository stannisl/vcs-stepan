#include "CommitHistory.h"

#include <filesystem>

#include "Utils.h"

CommitHistory::CommitHistory(const std::string& vcsDir) : vcsDir_(vcsDir) {}

void CommitHistory::saveCommit(const Commit& commit) {
    const std::string path = vcsDir_ + "/commits/" + commit.hash + ".json";
    Utils::writeFile(path, commit.toJson().dump(2));
}

Commit CommitHistory::loadCommit(const std::string& hash) const {
    const std::string path = vcsDir_ + "/commits/" + hash + ".json";
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("Коммит '" + hash + "' не найден.");
    }
    return Commit::fromJson(nlohmann::json::parse(Utils::readFile(path)));
}

std::string CommitHistory::getHeadHash(const std::string& branchName) const {
    const std::string refPath = vcsDir_ + "/refs/" + branchName;
    if (!std::filesystem::exists(refPath)) {
        return "";
    }
    return Utils::readFile(refPath);
}

std::vector<Commit> CommitHistory::getHistory(const std::string& branchName) const {
    std::vector<Commit> history;
    std::string currentHash = getHeadHash(branchName);
    while (!currentHash.empty()) {
        Commit commit = loadCommit(currentHash);
        history.push_back(commit);
        currentHash = commit.parentHash;
    }
    return history;
}

