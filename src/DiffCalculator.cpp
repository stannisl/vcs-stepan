#include "DiffCalculator.h"

#include <sstream>

std::vector<std::string> DiffCalculator::splitLines(const std::string& text) const {
    std::vector<std::string> lines;
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line)) {
        lines.push_back(line);
    }
    return lines;
}

std::vector<std::vector<int>> DiffCalculator::buildLCSTable(const std::vector<std::string>& a,
                                                            const std::vector<std::string>& b) const {
    std::vector<std::vector<int>> table(a.size() + 1, std::vector<int>(b.size() + 1, 0));
    for (size_t row = 1; row <= a.size(); ++row) {
        for (size_t col = 1; col <= b.size(); ++col) {
            if (a[row - 1] == b[col - 1]) {
                table[row][col] = table[row - 1][col - 1] + 1;
            } else {
                table[row][col] = std::max(table[row - 1][col], table[row][col - 1]);
            }
        }
    }
    return table;
}

std::vector<DiffCalculator::DiffLine> DiffCalculator::calculate(const std::string& oldContent,
                                                                const std::string& newContent) const {
    const auto oldLines = splitLines(oldContent);
    const auto newLines = splitLines(newContent);
    const auto lcs = buildLCSTable(oldLines, newLines);
    std::vector<DiffLine> reversed;
    size_t row = oldLines.size();
    size_t col = newLines.size();
    while (row > 0 || col > 0) {
        if (row > 0 && col > 0 && oldLines[row - 1] == newLines[col - 1]) {
            reversed.push_back({DiffLine::Type::Unchanged, oldLines[row - 1]});
            --row;
            --col;
        } else if (col > 0 && (row == 0 || lcs[row][col - 1] >= lcs[row - 1][col])) {
            reversed.push_back({DiffLine::Type::Added, newLines[col - 1]});
            --col;
        } else {
            reversed.push_back({DiffLine::Type::Removed, oldLines[row - 1]});
            --row;
        }
    }
    return std::vector<DiffLine>(reversed.rbegin(), reversed.rend());
}

std::string DiffCalculator::format(const std::vector<DiffLine>& diff) const {
    std::ostringstream output;
    for (const DiffLine& line : diff) {
        char prefix = ' ';
        if (line.type == DiffLine::Type::Added) prefix = '+';
        if (line.type == DiffLine::Type::Removed) prefix = '-';
        output << prefix << " " << line.text << "\n";
    }
    return output.str();
}

bool DiffCalculator::hasChanges(const std::vector<DiffLine>& diff) const {
    for (const DiffLine& line : diff) {
        if (line.type != DiffLine::Type::Unchanged) {
            return true;
        }
    }
    return false;
}
