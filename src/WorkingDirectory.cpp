#include "WorkingDirectory.h"

#include <filesystem>

#include "Utils.h"

WorkingDirectory::WorkingDirectory(const std::string& rootPath) : rootPath_(rootPath) {}

std::vector<std::string> WorkingDirectory::getAllFiles() const {
    std::vector<std::string> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(rootPath_)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto relative = std::filesystem::relative(entry.path(), rootPath_).generic_string();
        if (relative.rfind(".vcs/", 0) == 0) {
            continue;
        }
        files.push_back(relative);
    }
    return files;
}

std::string WorkingDirectory::readFile(const std::string& relativePath) const {
    return Utils::readFile(rootPath_ + "/" + relativePath);
}

void WorkingDirectory::writeFile(const std::string& relativePath, const std::string& content) const {
    Utils::writeFile(rootPath_ + "/" + relativePath, content);
}

void WorkingDirectory::removeFile(const std::string& relativePath) const {
    std::filesystem::path path = std::filesystem::path(rootPath_) / relativePath;
    std::error_code error;
    std::filesystem::remove(path, error);

    std::filesystem::path parent = path.parent_path();
    const std::filesystem::path root = std::filesystem::path(rootPath_);
    while (!parent.empty() && parent != root) {
        if (!std::filesystem::is_empty(parent, error)) {
            break;
        }
        std::filesystem::remove(parent, error);
        parent = parent.parent_path();
    }
}

void WorkingDirectory::restoreFromCommit(const Commit& commit) const {
    for (const FileSnapshot& file : commit.files) {
        writeFile(file.path, file.content);
    }
}

bool WorkingDirectory::fileExists(const std::string& relativePath) const {
    return std::filesystem::exists(rootPath_ + "/" + relativePath);
}
