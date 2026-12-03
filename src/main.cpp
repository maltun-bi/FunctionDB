#include "FunctionDB.h"

#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

int main() {
    try {

        // CHANGE ACCORDINGLY
        std::size_t dimension = 2;
        FunctionDB database(dimension);

        std::string input;

        while (true) {
            std::cout << "Enter query (type q to quit): ";

            if (!std::getline(std::cin, input) || input == "q" || input == "Q") {
                break;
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
