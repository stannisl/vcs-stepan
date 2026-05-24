#pragma once

#include <string>
#include <vector>

// Вычисляет построчный diff двух текстов через алгоритм LCS.
class DiffCalculator {
public:
    struct DiffLine {
        enum class Type { Added, Removed, Unchanged };
        Type type;
        std::string text;
    };

    std::vector<DiffLine> calculate(const std::string& oldContent,
                                    const std::string& newContent) const;
    std::string format(const std::vector<DiffLine>& diff) const;
    bool hasChanges(const std::vector<DiffLine>& diff) const;

private:
    std::vector<std::string> splitLines(const std::string& text) const;
    std::vector<std::vector<int>> buildLCSTable(const std::vector<std::string>& a,
                                                const std::vector<std::string>& b) const;
};
