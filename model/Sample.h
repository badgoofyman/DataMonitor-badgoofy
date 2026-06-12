#pragma once
#include <string>

struct Sample {
    std::string id;
    std::string name;
    double avgProductionTime{0.0};
    double yield{1.0};
    int stock{0};

    bool operator==(const Sample& o) const {
        return id == o.id && name == o.name
            && avgProductionTime == o.avgProductionTime
            && yield == o.yield && stock == o.stock;
    }
};
