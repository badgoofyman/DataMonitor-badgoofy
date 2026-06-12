#pragma once
#include <memory>
#include <vector>
#include "../reader/IReader.h"
#include "../model/Sample.h"
#include "../model/Order.h"

class DataMonitor {
public:
    static constexpr int DEFAULT_POLL_INTERVAL_MS = 3000;

    struct Snapshot {
        std::vector<Sample> samples;
        std::vector<Order> orders;

        bool operator==(const Snapshot& other) const {
            return samples == other.samples && orders == other.orders;
        }
    };

    explicit DataMonitor(std::shared_ptr<IReader> reader,
                         int pollIntervalMs = DEFAULT_POLL_INTERVAL_MS);

    // 폴링 루프 (Ctrl+C 까지 블로킹)
    void run();

    // 테스트 가능 단위
    Snapshot    fetchSnapshot()                                    const;
    bool        hasChanged(const Snapshot& prev,
                           const Snapshot& curr)                   const;
    void        render(const Snapshot& snap, bool changed)         const;

private:
    std::shared_ptr<IReader> reader_;
    int pollIntervalMs_;

    void renderHeader(bool changed) const;
    void renderSamples(const std::vector<Sample>& samples)         const;
    void renderOrders(const std::vector<Order>& orders)            const;
};
