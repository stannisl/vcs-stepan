#include "Repository.h"

#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "Branch.h"
#include "CommitHistory.h"
#include "DiffCalculator.h"
#include "StagingArea.h"
#include "Utils.h"
#include "WorkingDirectory.h"

namespace {
// Возвращает checksum текстового файла из рабочей директории.
std::string getWorkingChecksum(const WorkingDirectory& workingDir, const std::string& path) {
    if (!workingDir.fileExists(path)) {
        return "";
    }
    return Utils::hashString(workingDir.readFile(path));
}

std::map<std::string, FileSnapshot> buildSnapshotMap(const Commit& commit) {
    std::map<std::string, FileSnapshot> snapshots;
    for (const FileSnapshot& file : commit.files) {
        snapshots[file.path] = file;
    }
    return snapshots;
}

const FileSnapshot* findSnapshot(const std::map<std::string, FileSnapshot>& snapshots, const std::string& path) {
    const auto it = snapshots.find(path);
    return it == snapshots.end() ? nullptr : &it->second;
}

bool sameSnapshot(const FileSnapshot* left, const FileSnapshot* right) {
    if (left == nullptr || right == nullptr) {
        return left == right;
    }
    return left->checksum == right->checksum;
}

bool matchesSnapshot(const WorkingDirectory& workingDir, const std::string& path, const FileSnapshot* snapshot) {
    if (snapshot == nullptr) {
        return !workingDir.fileExists(path);
    }
    return workingDir.fileExists(path) && getWorkingChecksum(workingDir, path) == snapshot->checksum;
}

std::string formatPathList(const std::vector<std::string>& paths) {
    std::ostringstream output;
    for (const std::string& path : paths) {
        output << "\t" << path << "\n";
    }
    return output.str();
}
}  // namespace

Repository& Repository::getInstance(const std::string& workingDir) {
    static Repository instance;
    if (!workingDir.empty()) {
        if (instance.workingDir_.empty()) {
            instance.workingDir_ = std::filesystem::absolute(workingDir).string();
            instance.vcsDir_ = instance.workingDir_ + "/.vcs";
        } else if (instance.workingDir_ != std::filesystem::absolute(workingDir).string()) {
            throw std::runtime_error("Singleton уже инициализирован другим путём.");
        }
    }
    return instance;
}

void Repository::init() {
    if (isInitialized()) throw std::runtime_error("Репозиторий уже инициализирован.");
    std::filesystem::create_directories(vcsDir_ + "/refs");
    std::filesystem::create_directories(vcsDir_ + "/commits");
    currentBranch_ = "main";
    saveCurrentBranch();
    Utils::writeFile(vcsDir_ + "/index.json", nlohmann::json({{"staged", nlohmann::json::array()}}).dump(2));
    Utils::writeFile(vcsDir_ + "/refs/main", "");
    std::cout << "Инициализирован пустой репозиторий в .vcs/\n";
}

void Repository::add(const std::string& filepath) {
    assertInitialized();
    WorkingDirectory workdir(workingDir_);
    if (!workdir.fileExists(filepath)) {
        throw std::runtime_error("fatal: pathspec '" + filepath + "' did not match any files");
    }
    StagingArea(vcsDir_).addFile(filepath);
    std::cout << "Файл '" << filepath << "' добавлен в индекс\n";
}

void Repository::commit(const std::string& message) {
    assertInitialized();
    loadCurrentBranch();
    StagingArea staging(vcsDir_);
    auto staged = staging.getStagedFiles();
    if (staged.empty()) throw std::runtime_error("nothing to commit");
    CommitHistory history(vcsDir_);
    Commit commitObject = staging.createCommit(message, history.getHeadHash(currentBranch_), workingDir_);
    history.saveCommit(commitObject);
    Branch(vcsDir_).updateBranch(currentBranch_, commitObject.hash);
    staging.clear();
    std::cout << "[" << currentBranch_ << " " << commitObject.hash << "] " << message << "\n";
    std::cout << staged.size() << " files changed\n";
}

void Repository::status() const {
    assertInitialized();
    const std::string branchName = Utils::readFile(vcsDir_ + "/HEAD");
    const WorkingDirectory workingDir(workingDir_);
    const StagingArea staging(vcsDir_);
    const auto stagedFiles = staging.getStagedFiles();
    const std::set<std::string> stagedSet(stagedFiles.begin(), stagedFiles.end());

    Commit headCommit;
    bool hasHeadCommit = false;
    const std::string headHash = CommitHistory(vcsDir_).getHeadHash(branchName);
    if (!headHash.empty()) {
        headCommit = CommitHistory(vcsDir_).loadCommit(headHash);
        hasHeadCommit = true;
    }

    std::vector<std::string> stagedAdded;
    std::vector<std::string> stagedModified;
    for (const std::string& path : stagedFiles) {
        const FileSnapshot* committed = hasHeadCommit ? headCommit.findFile(path) : nullptr;
        if (committed == nullptr) {
            stagedAdded.push_back(path);
            continue;
        }
        if (getWorkingChecksum(workingDir, path) != committed->checksum) {
            stagedModified.push_back(path);
        }
    }

    std::vector<std::string> unstagedModified;
    std::set<std::string> trackedInCommit;
    if (hasHeadCommit) {
        for (const auto& file : headCommit.files) {
            trackedInCommit.insert(file.path);
            if (stagedSet.count(file.path) > 0 || !workingDir.fileExists(file.path)) {
                continue;
            }
            if (getWorkingChecksum(workingDir, file.path) != file.checksum) {
                unstagedModified.push_back(file.path);
            }
        }
    }

    std::vector<std::string> untracked;
    for (const std::string& path : workingDir.getAllFiles()) {
        if (stagedSet.count(path) == 0 && trackedInCommit.count(path) == 0) {
            untracked.push_back(path);
        }
    }

    std::cout << "На ветке " << branchName << "\n\n";
    std::cout << "Изменения для коммита (проиндексированы):\n";
    if (stagedAdded.empty() && stagedModified.empty()) {
        std::cout << "  нет\n";
    } else {
        for (const std::string& path : stagedAdded) std::cout << "  добавлен: " << path << "\n";
        for (const std::string& path : stagedModified) std::cout << "  изменён:  " << path << "\n";
    }

    std::cout << "\nИзменения не проиндексированы:\n";
    if (unstagedModified.empty()) {
        std::cout << "  нет\n";
    } else {
        for (const std::string& path : unstagedModified) std::cout << "  изменён:  " << path << "\n";
    }

    std::cout << "\nНеотслеживаемые файлы:\n";
    if (untracked.empty()) {
        std::cout << "  нет\n";
    } else {
        for (const std::string& path : untracked) std::cout << "  " << path << "\n";
    }
}

void Repository::log() const {
    assertInitialized();
    const std::string branchName = Utils::readFile(vcsDir_ + "/HEAD");
    for (const Commit& commit : CommitHistory(vcsDir_).getHistory(branchName)) {
        std::cout << "commit " << commit.hash << "\nDate: " << commit.timestamp << "\n\n    " << commit.message << "\n\n";
    }
}

void Repository::branch(const std::string& name) {
    assertInitialized();
    Branch branches(vcsDir_);
    const std::string current = Utils::readFile(vcsDir_ + "/HEAD");
    if (name.empty()) {
        for (const std::string& branchName : branches.listBranches()) {
            std::cout << (branchName == current ? "* " : "  ") << branchName << "\n";
        }
        return;
    }
    branches.createBranch(name, CommitHistory(vcsDir_).getHeadHash(current));
    std::cout << "Создана ветка '" << name << "'\n";
}

void Repository::checkout(const std::string& branchName) {
    assertInitialized();
    loadCurrentBranch();
    Branch branches(vcsDir_);
    if (!branches.branchExists(branchName)) {
        throw std::runtime_error("error: pathspec '" + branchName + "' did not match any branch");
    }
    if (branchName == currentBranch_) {
        std::cout << "Уже на ветке '" << branchName << "'\n";
        return;
    }

    CommitHistory history(vcsDir_);
    Commit currentCommit;
    Commit targetCommit;
    const std::string currentHeadHash = history.getHeadHash(currentBranch_);
    const std::string targetHeadHash = branches.getBranchHead(branchName);
    if (!currentHeadHash.empty()) {
        currentCommit = history.loadCommit(currentHeadHash);
    }
    if (!targetHeadHash.empty()) {
        targetCommit = history.loadCommit(targetHeadHash);
    }

    const auto currentSnapshots = buildSnapshotMap(currentCommit);
    const auto targetSnapshots = buildSnapshotMap(targetCommit);
    WorkingDirectory workingDir(workingDir_);
    const auto workingFiles = workingDir.getAllFiles();
    const auto stagedFiles = StagingArea(vcsDir_).getStagedFiles();
    const std::set<std::string> stagedSet(stagedFiles.begin(), stagedFiles.end());

    std::set<std::string> allPaths;
    for (const auto& [path, snapshot] : currentSnapshots) allPaths.insert(path);
    for (const auto& [path, snapshot] : targetSnapshots) allPaths.insert(path);
    for (const std::string& path : workingFiles) allPaths.insert(path);
    for (const std::string& path : stagedFiles) allPaths.insert(path);

    std::vector<std::string> trackedConflicts;
    std::vector<std::string> untrackedConflicts;
    for (const std::string& path : allPaths) {
        const FileSnapshot* currentSnapshot = findSnapshot(currentSnapshots, path);
        const FileSnapshot* targetSnapshot = findSnapshot(targetSnapshots, path);
        const bool locallyModified = !matchesSnapshot(workingDir, path, currentSnapshot);
        const bool hasStagedChange = stagedSet.count(path) > 0;
        const bool targetDiffersFromCurrent = !sameSnapshot(currentSnapshot, targetSnapshot);

        if ((!locallyModified && !hasStagedChange) || !targetDiffersFromCurrent) {
            continue;
        }
        if (currentSnapshot == nullptr && workingDir.fileExists(path) && targetSnapshot != nullptr) {
            untrackedConflicts.push_back(path);
        } else {
            trackedConflicts.push_back(path);
        }
    }

    if (!trackedConflicts.empty()) {
        throw std::runtime_error(
            "error: Your local changes to the following files would be overwritten by checkout:\n" +
            formatPathList(trackedConflicts) +
            "Please commit your changes or stash them before you switch branches.");
    }
    if (!untrackedConflicts.empty()) {
        throw std::runtime_error(
            "error: The following untracked working tree files would be overwritten by checkout:\n" +
            formatPathList(untrackedConflicts) +
            "Please move or remove them before you switch branches.");
    }

    for (const auto& [path, snapshot] : targetSnapshots) {
        const FileSnapshot* currentSnapshot = findSnapshot(currentSnapshots, path);
        const bool preserveLocalChanges =
            sameSnapshot(currentSnapshot, &snapshot) && !matchesSnapshot(workingDir, path, currentSnapshot);
        if (!preserveLocalChanges) {
            workingDir.writeFile(path, snapshot.content);
        }
    }

    for (const auto& [path, snapshot] : currentSnapshots) {
        if (targetSnapshots.count(path) == 0) {
            workingDir.removeFile(path);
        }
    }

    currentBranch_ = branchName;
    saveCurrentBranch();
    StagingArea(vcsDir_).clear();
    std::cout << "Переключено на ветку '" << branchName << "'\n";
}

void Repository::diff(const std::string& hash1, const std::string& hash2) const {
    assertInitialized();
    const Commit oldCommit = CommitHistory(vcsDir_).loadCommit(hash1);
    const Commit newCommit = CommitHistory(vcsDir_).loadCommit(hash2);
    std::set<std::string> paths;
    for (const auto& file : oldCommit.files) paths.insert(file.path);
    for (const auto& file : newCommit.files) paths.insert(file.path);
    DiffCalculator diffTool;
    for (const std::string& path : paths) {
        const FileSnapshot* oldFile = oldCommit.findFile(path);
        const FileSnapshot* newFile = newCommit.findFile(path);
        const auto diffLines = diffTool.calculate(oldFile ? oldFile->content : "", newFile ? newFile->content : "");
        if (!diffTool.hasChanges(diffLines)) continue;
        std::cout << "diff " << path << "\n--- " << hash1 << "\n+++ " << hash2 << "\n" << diffTool.format(diffLines);
    }
}

void Repository::loadCurrentBranch() { currentBranch_ = Utils::readFile(vcsDir_ + "/HEAD"); }
void Repository::saveCurrentBranch() const { Utils::writeFile(vcsDir_ + "/HEAD", currentBranch_); }
bool Repository::isInitialized() const { return std::filesystem::exists(vcsDir_); }
void Repository::assertInitialized() const {
    if (!isInitialized()) throw std::runtime_error("Репозиторий не инициализирован. Запустите 'vcs init'.");
}
