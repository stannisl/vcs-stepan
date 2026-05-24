#pragma once

#include <string>
#include <vector>

// Управляет ветками через файлы в .vcs/refs.
class Branch {
public:
    explicit Branch(const std::string& vcsDir);
    void createBranch(const std::string& name, const std::string& headHash);
    void updateBranch(const std::string& name, const std::string& commitHash);
    std::string getBranchHead(const std::string& name) const;
    std::vector<std::string> listBranches() const;
    bool branchExists(const std::string& name) const;

private:
    std::string refsDir_;
};
