#include "FunctionDB.h"
#include "FileHandler.h"

#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>

int main() {
    try {
        FunctionDB database(2);

        std::string input;

        while (true) {
            std::cout << "Query or command (:save <file>, :load <file>, :switch <file>, q): ";

            if (!std::getline(std::cin, input) || input == "q" || input == "Q") {
                break;
            }

            if (input == ":save" || input.rfind(":save ", 0) == 0) {
                const std::string path = input.size() > 6 ? input.substr(6) : "";
                if (path.empty()) {
                    std::cerr << "Usage: :save <file>\n";
                    continue;
                }
                try {
                    FileHandler::save(database, path);
                    std::cout << "Database saved to " << path << '\n';
                } catch (const std::exception &error) {
                    std::cerr << "Error: " << error.what() << '\n';
                }
                continue;
            }

            if (input == ":load" || input.rfind(":load ", 0) == 0 ||
                input == ":switch" || input.rfind(":switch ", 0) == 0) {
                const bool switching = input.rfind(":switch", 0) == 0;
                const std::size_t prefixLength = switching ? 8 : 6;
                const std::string path = input.size() > prefixLength ? input.substr(prefixLength) : "";
                if (path.empty()) {
                    std::cerr << "Usage: " << (switching ? ":switch" : ":load") << " <file>\n";
                    continue;
                }
                try {
                    FunctionDB loadedDatabase = FileHandler::load(path);
                    database = std::move(loadedDatabase);
                    std::cout << "Database loaded from " << path << " (dimension "
                              << database.getDimension() << ")\n";
                } catch (const std::exception &error) {
                    std::cerr << "Error: " << error.what() << '\n';
                }
                continue;
            }

            try {
                const auto results = database.executeQuery(input);

                if (!results) {
                    continue;
                }

                std::cout << results->size() << " result(s)\n";
                if (results->empty()) {
                    continue;
                }

                std::cout << "+------+";
                for (std::size_t i = 0; i < database.getDimension(); ++i) {
                    std::cout << "----------+";
                }
                std::cout << "----------+\n";

                std::cout << "| ID   |";
                for (std::size_t i = 0; i < database.getDimension(); ++i) {
                    std::cout << " Coord. " << i + 1 << " |";
                }
                std::cout << " Score    |\n";

                std::cout << "+------+";
                for (std::size_t i = 0; i < database.getDimension(); ++i) {
                    std::cout << "----------+";
                }
                std::cout << "----------+\n";

                for (const auto &result : *results) {
                    std::cout << "| " << std::setw(4) << result.point().id << " |";
                    for (const auto &value : result.point().values) {
                        std::cout << ' ' << std::setw(8) << value << " |";
                    }
                    std::cout << ' ' << std::setw(8) << result.score() << " |\n";
                }

                std::cout << "+------+";
                for (std::size_t i = 0; i < database.getDimension(); ++i) {
                    std::cout << "----------+";
                }
                std::cout << "----------+\n";
            } catch (const std::exception &error) {
                std::cerr << "Error: " << error.what() << '\n';
            }
        }

        std::cout << "Database contents:\n";
        for (const auto &point : database.getPointsAll()) {
            for (const auto &value : point.values) {
                std::cout << value << ' ';
            }
            std::cout << '\n';
        }
    } catch (const std::exception &error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
