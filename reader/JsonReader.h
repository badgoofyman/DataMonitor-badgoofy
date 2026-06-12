#pragma once
#include <fstream>
#include <string>
#include <nlohmann/json.hpp>
#include "IReader.h"
#include "../model/Serializers.h"

class JsonReader : public IReader {
public:
    explicit JsonReader(std::string samplesPath, std::string ordersPath)
        : samplesPath_(std::move(samplesPath))
        , ordersPath_(std::move(ordersPath)) {}

    std::vector<Sample> readSamples() const override {
        return readFile<Sample>(samplesPath_);
    }

    std::vector<Order> readOrders() const override {
        return readFile<Order>(ordersPath_);
    }

private:
    std::string samplesPath_;
    std::string ordersPath_;

    template<typename T>
    std::vector<T> readFile(const std::string& path) const {
        std::ifstream f(path);
        if (!f.is_open()) return {};
        try {
            nlohmann::json j = nlohmann::json::parse(f);
            return j.get<std::vector<T>>();
        } catch (const nlohmann::json::parse_error&) {
            return {};
        }
    }
};
