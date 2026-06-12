#pragma once
#include <vector>
#include "../model/Sample.h"
#include "../model/Order.h"

class IReader {
public:
    virtual ~IReader() = default;
    virtual std::vector<Sample> readSamples() const = 0;
    virtual std::vector<Order> readOrders() const = 0;
};
