#include "StagingArea.h"

#include <algorithm>
#include <filesystem>
#include <map>

#include "CommitHistory.h"
#include "Utils.h"

StagingArea::StagingArea(const std::string& vcsDir) : indexPath_(vcsDir + "/index.json") { load(); }

void StagingArea::addFile(const std::string& path) {
    if (std::find(stagedFiles_.begin(), stagedFiles_.end(), path) == stagedFiles_.end()) {
        stagedFiles_.push_back(path);
        save();
    }
}

void StagingArea::resetFile(const std::string& path) {
    stagedFiles_.erase(std::remove(stagedFiles_.begin(), stagedFiles_.end(), path), stagedFiles_.end());
    save();
}

void StagingArea::clear() {
    stagedFiles_.clear();
    save();
}

std::vector<std::string> StagingArea::getStagedFiles() const { return stagedFiles_; }

Commit StagingArea::createCommit(const std::string& message,
                                 const std::string& parentHash,
                                 const std::string& workingDir) const {
    Commit commit;
    commit.message = message;
    commit.timestamp = Utils::getCurrentTime();
    commit.parentHash = parentHash;

    std::map<std::string, FileSnapshot> snapshots;
    if (!parentHash.empty()) {
        const std::string vcsDir = std::filesystem::path(indexPath_).parent_path().string();
        for (const FileSnapshot& file : CommitHistory(vcsDir).loadCommit(parentHash).files) {
            snapshots[file.path] = file;
        }
    }

    for (const std::string& path : stagedFiles_) {
        const std::string content = Utils::readFile(workingDir + "/" + path);
        snapshots[path] = {path, Utils::hashString(content), content};
    }

    for (const auto& [path, snapshot] : snapshots) {
        commit.files.push_back(snapshot);
    }
    commit.hash = Commit::generateHash(commit.message, commit.timestamp, commit.parentHash, commit.files);
    return commit;
}

void StagingArea::load() {
    if (!std::filesystem::exists(indexPath_)) {
        stagedFiles_.clear();
        return;
    }
    const auto jsonValue = nlohmann::json::parse(Utils::readFile(indexPath_));
    stagedFiles_ = jsonValue.value("staged", std::vector<std::string>{});
}

void StagingArea::save() const {
    nlohmann::json jsonValue;
    jsonValue["staged"] = stagedFiles_;
    Utils::writeFile(indexPath_, jsonValue.dump(2));
}
