#pragma once
#include <string>
#include <stdexcept>

enum class OrderStatus {
    RESERVED,
    PRODUCING,
    CONFIRMED,
    RELEASE,
    REJECTED
};

inline std::string orderStatusToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::RESERVED:  return "RESERVED";
        case OrderStatus::PRODUCING: return "PRODUCING";
        case OrderStatus::CONFIRMED: return "CONFIRMED";
        case OrderStatus::RELEASE:   return "RELEASE";
        case OrderStatus::REJECTED:  return "REJECTED";
        default: throw std::invalid_argument("Unknown OrderStatus");
    }
}

inline OrderStatus orderStatusFromString(const std::string& s) {
    if (s == "RESERVED")  return OrderStatus::RESERVED;
    if (s == "PRODUCING") return OrderStatus::PRODUCING;
    if (s == "CONFIRMED") return OrderStatus::CONFIRMED;
    if (s == "RELEASE")   return OrderStatus::RELEASE;
    if (s == "REJECTED")  return OrderStatus::REJECTED;
    throw std::invalid_argument("Unknown OrderStatus string: " + s);
}

struct Order {
    std::string id;
    std::string sampleId;
    std::string customerName;
    int quantity{0};
    OrderStatus status{OrderStatus::RESERVED};

    bool operator==(const Order& o) const {
        return id == o.id && sampleId == o.sampleId
            && customerName == o.customerName
            && quantity == o.quantity && status == o.status;
    }
};
