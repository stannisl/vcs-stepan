#pragma once

#include <string>

// Фасад репозитория: реализует команды CLI и связывает все модули.
class Repository {
public:
    static Repository& getInstance(const std::string& workingDir = "");
    void init();
    void add(const std::string& filepath);
    void commit(const std::string& message);
    void status() const;
    void log() const;
    void branch(const std::string& name = "");
    void checkout(const std::string& branchName);
    void diff(const std::string& hash1, const std::string& hash2) const;

private:
    Repository() = default;
    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;

    std::string workingDir_;
    std::string vcsDir_;
    std::string currentBranch_;
    void loadCurrentBranch();
    void saveCurrentBranch() const;
    bool isInitialized() const;
    void assertInitialized() const;
};
