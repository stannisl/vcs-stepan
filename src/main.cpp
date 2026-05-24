#include <iostream>
#include <string>

#include "Repository.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Команды: init, add <file>, commit -m <msg>, status, log, branch [name], checkout <name>, diff <h1> <h2>\n";
        return 0;
    }
    std::string command = argv[1];
    auto& repo = Repository::getInstance(".");
    try {
        if (command == "init") repo.init();
        else if (command == "add" && argc == 3) repo.add(argv[2]);
        else if (command == "commit" && argc == 4 && std::string(argv[2]) == "-m") repo.commit(argv[3]);
        else if (command == "status") repo.status();
        else if (command == "log") repo.log();
        else if (command == "branch" && argc == 2) repo.branch();
        else if (command == "branch" && argc == 3) repo.branch(argv[2]);
        else if (command == "checkout" && argc == 3) repo.checkout(argv[2]);
        else if (command == "diff" && argc == 4) repo.diff(argv[2], argv[3]);
        else {
            std::cerr << "Неизвестная команда или неверные аргументы\n";
            return 1;
        }
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
