#pragma once

#include <string>
#include <vector>

#include "Commit.h"

// Хранилище коммитов: чтение/запись и обход истории по parentHash.
class CommitHistory {
public:
    explicit CommitHistory(const std::string& vcsDir);
    void saveCommit(const Commit& commit);
    Commit loadCommit(const std::string& hash) const;
    std::string getHeadHash(const std::string& branchName) const;
    std::vector<Commit> getHistory(const std::string& branchName) const;

private:
    std::string vcsDir_;
};
