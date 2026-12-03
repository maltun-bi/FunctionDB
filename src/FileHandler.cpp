#include "FileHandler.h"

#include <fstream>
#include <map>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using json = nlohmann::json;
constexpr int INDENT = 4;

namespace {
json readJsonFile(const std::filesystem::path &path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open file for reading: " + path.string());
    }

    json jsonFile;
    input >> jsonFile;
    return jsonFile;
}
void writeJsonFile(const std::filesystem::path &path, const json &jsonFile) {
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Could not open file for writing: " + path.string());
    }

    output << jsonFile.dump(INDENT) << '\n';
    if (!output) {
        throw std::runtime_error("Could not write JSON file: " + path.string());
    }
}
} // namespace

void FileHandler::save(const FunctionDB &db, const std::filesystem::path &path) {
    json jsonFile = {{"Dimension", db.getDimension()},
                     {"ID Counter", db.getCounter()},
                     {"DataPoints", json::object()},
                     {"Functions", json::object()}};

    for (const DataPoint &point : db.getPointsAll()) {
        const std::string key = "DataPoint " + std::to_string(point.id);
        jsonFile["DataPoints"][key] = point.values;
    }

    for (const auto &[name, registeredFunction] : db.getFunctions()) {
        if (registeredFunction.registrationQuery) {
            jsonFile["Functions"][name] = *registeredFunction.registrationQuery;
        }
    }

    writeJsonFile(path, jsonFile);
}

void FileHandler::loadDataPoints(FunctionDB &db, const std::filesystem::path &path) {
    const json jsonFile = readJsonFile(path);
    if (jsonFile.at("Dimension").get<std::size_t>() != db.getDimension()) {
        throw std::invalid_argument("Saved database dimension does not match FunctionDB");
    }
    if (db.getCounter() != 0 || !db.getPointsAll().empty()) {
        throw std::invalid_argument("Data points can only be loaded into an empty FunctionDB");
    }

    const std::uint64_t counter = jsonFile.at("ID Counter").get<std::uint64_t>();
    std::map<std::uint64_t, std::vector<double>> points;
    for (const auto &[key, values] : jsonFile.at("DataPoints").items()) {
        constexpr char prefix[] = "DataPoint ";
        if (key.rfind(prefix, 0) != 0) {
            throw std::invalid_argument("Invalid datapoint key in saved database: " + key);
        }

        const std::uint64_t id = std::stoull(key.substr(sizeof(prefix) - 1));
        if (id >= counter || values.get<std::vector<double>>().size() != db.getDimension()) {
            throw std::invalid_argument("Invalid datapoint ID or dimension in saved database");
        }
        if (!points.emplace(id, values.get<std::vector<double>>()).second) {
            throw std::invalid_argument("Duplicate datapoint ID in saved database");
        }
    }

    std::vector<DataPoint> dataPoints;
    dataPoints.reserve(points.size());
    for (auto &[id, values] : points) {
        dataPoints.push_back({std::move(values), id});
    }
    db.restoreDataPoints(std::move(dataPoints), counter);
}

void FileHandler::loadFunction(FunctionDB &db, const std::filesystem::path &path) {
    const json jsonFile = readJsonFile(path);
    for (const auto &[name, query] : jsonFile.at("Functions").items()) {
        (void)db.executeQuery(query.get<std::string>());
        if (db.findFunction(name) == nullptr) {
            throw std::invalid_argument("Saved function query did not register: " + name);
        }
    }
}

void FileHandler::load(FunctionDB &db, const std::filesystem::path &path) {
    loadDataPoints(db, path);
    loadFunction(db, path);
}

FunctionDB FileHandler::load(const std::filesystem::path &path) {
    const json jsonFile = readJsonFile(path);
    FunctionDB db(jsonFile.at("Dimension").get<std::size_t>());
    load(db, path);
    return db;
}
