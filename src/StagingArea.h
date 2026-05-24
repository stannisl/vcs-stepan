#pragma once

#include <string>
#include <vector>

#include "Commit.h"

// Индекс проиндексированных файлов (staging area).
class StagingArea {
public:
    explicit StagingArea(const std::string& vcsDir);
    void addFile(const std::string& path);
    void resetFile(const std::string& path);
    void clear();
    std::vector<std::string> getStagedFiles() const;
    Commit createCommit(const std::string& message,
                        const std::string& parentHash,
                        const std::string& workingDir) const;

private:
    std::string indexPath_;
    std::vector<std::string> stagedFiles_;
    void load();
    void save() const;
};
