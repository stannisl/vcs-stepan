#pragma once

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

// Набор простых утилит для работы с хэшами, временем и файлами.
namespace Utils {

// Возвращает 8-символьный хэш строки (djb2).
inline std::string hashString(const std::string& data) {
    unsigned long hash = 5381;
    for (char c : data) {
        hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
    }
    std::ostringstream output;
    output << std::hex << std::setw(8) << std::setfill('0') << (hash & 0xFFFFFFFF);
    return output.str();
}

// Читает файл целиком как текстовую строку.
inline std::string readFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл для чтения: " + path);
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

// Записывает строку в файл, создавая директории при необходимости.
inline void writeFile(const std::string& path, const std::string& content) {
    std::filesystem::path filePath(path);
    if (filePath.has_parent_path()) {
        std::filesystem::create_directories(filePath.parent_path());
    }
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Не удалось открыть файл для записи: " + path);
    }
    output << content;
}

// Возвращает текущее локальное время в формате YYYY-MM-DD HH:MM:SS.
inline std::string getCurrentTime() {
    std::time_t now = std::time(nullptr);
    std::tm localTime = *std::localtime(&now);
    std::ostringstream output;
    output << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return output.str();
}

}  // namespace Utils
