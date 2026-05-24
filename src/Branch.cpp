#include "Branch.h"

#include <filesystem>

#include "Utils.h"

Branch::Branch(const std::string& vcsDir) : refsDir_(vcsDir + "/refs") {}

void Branch::createBranch(const std::string& name, const std::string& headHash) {
    if (branchExists(name)) {
        throw std::runtime_error("Ветка '" + name + "' уже существует.");
    }
    Utils::writeFile(refsDir_ + "/" + name, headHash);
}

void Branch::updateBranch(const std::string& name, const std::string& commitHash) {
    Utils::writeFile(refsDir_ + "/" + name, commitHash);
}

std::string Branch::getBranchHead(const std::string& name) const {
    const std::string path = refsDir_ + "/" + name;
    if (!std::filesystem::exists(path)) {
        return "";
    }
    return Utils::readFile(path);
}

std::vector<std::string> Branch::listBranches() const {
    std::vector<std::string> branches;
    if (!std::filesystem::exists(refsDir_)) {
        return branches;
    }
    for (const auto& entry : std::filesystem::directory_iterator(refsDir_)) {
        if (entry.is_regular_file()) {
            branches.push_back(entry.path().filename().string());
        }
    }
    return branches;
}

bool Branch::branchExists(const std::string& name) const {
    return std::filesystem::exists(refsDir_ + "/" + name);
}
