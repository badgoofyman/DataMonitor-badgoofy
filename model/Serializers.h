#pragma once
#include <nlohmann/json.hpp>
#include "Sample.h"
#include "Order.h"

inline void to_json(nlohmann::json& j, const Sample& s) {
    j = nlohmann::json{
        {"id",                s.id},
        {"name",              s.name},
        {"avgProductionTime", s.avgProductionTime},
        {"yield",             s.yield},
        {"stock",             s.stock}
    };
}

inline void from_json(const nlohmann::json& j, Sample& s) {
    j.at("id").get_to(s.id);
    j.at("name").get_to(s.name);
    j.at("avgProductionTime").get_to(s.avgProductionTime);
    j.at("yield").get_to(s.yield);
    j.at("stock").get_to(s.stock);
}

inline void to_json(nlohmann::json& j, const Order& o) {
    j = nlohmann::json{
        {"id",           o.id},
        {"sampleId",     o.sampleId},
        {"customerName", o.customerName},
        {"quantity",     o.quantity},
        {"status",       orderStatusToString(o.status)}
    };
}

inline void from_json(const nlohmann::json& j, Order& o) {
    j.at("id").get_to(o.id);
    j.at("sampleId").get_to(o.sampleId);
    j.at("customerName").get_to(o.customerName);
    j.at("quantity").get_to(o.quantity);
    o.status = orderStatusFromString(j.at("status").get<std::string>());
}
