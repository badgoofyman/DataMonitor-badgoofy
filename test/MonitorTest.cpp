#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <sstream>
#include <filesystem>
#include "../reader/IReader.h"
#include "../reader/JsonReader.h"
#include "../monitor/DataMonitor.h"

using ::testing::Return;

// ── Mock ────────────────────────────────────────────────────────────────────

class MockReader : public IReader {
public:
    MOCK_METHOD(std::vector<Sample>, readSamples, (), (const, override));
    MOCK_METHOD(std::vector<Order>,  readOrders,  (), (const, override));
};

// ── DataMonitor: fetchSnapshot ───────────────────────────────────────────────

TEST(DataMonitorTest, FetchSnapshotCallsReader) {
    auto mock = std::make_shared<MockReader>();
    std::vector<Sample> samples{{"S-001", "웨이퍼", 30.0, 0.92, 100}};
    std::vector<Order>  orders{{"ORD-001", "S-001", "고객A", 10, OrderStatus::RESERVED}};

    EXPECT_CALL(*mock, readSamples()).WillOnce(Return(samples));
    EXPECT_CALL(*mock, readOrders()).WillOnce(Return(orders));

    DataMonitor monitor(mock);
    auto snap = monitor.fetchSnapshot();

    ASSERT_EQ(snap.samples.size(), 1u);
    EXPECT_EQ(snap.samples[0].id, "S-001");
    ASSERT_EQ(snap.orders.size(), 1u);
    EXPECT_EQ(snap.orders[0].id, "ORD-001");
}

// ── DataMonitor: hasChanged ──────────────────────────────────────────────────

TEST(DataMonitorTest, HasChangedReturnsFalseForIdenticalSnapshots) {
    auto mock = std::make_shared<MockReader>();
    DataMonitor monitor(mock);

    DataMonitor::Snapshot a;
    a.samples = {{"S-001", "웨이퍼", 30.0, 0.92, 100}};
    a.orders  = {{"ORD-001", "S-001", "고객A", 10, OrderStatus::RESERVED}};

    DataMonitor::Snapshot b = a;

    EXPECT_FALSE(monitor.hasChanged(a, b));
}

TEST(DataMonitorTest, HasChangedReturnsTrueWhenSampleStockChanges) {
    auto mock = std::make_shared<MockReader>();
    DataMonitor monitor(mock);

    DataMonitor::Snapshot prev;
    prev.samples = {{"S-001", "웨이퍼", 30.0, 0.92, 100}};

    DataMonitor::Snapshot curr;
    curr.samples = {{"S-001", "웨이퍼", 30.0, 0.92, 50}}; // 재고 변경

    EXPECT_TRUE(monitor.hasChanged(prev, curr));
}

TEST(DataMonitorTest, HasChangedReturnsTrueWhenOrderAdded) {
    auto mock = std::make_shared<MockReader>();
    DataMonitor monitor(mock);

    DataMonitor::Snapshot prev;
    prev.orders = {};

    DataMonitor::Snapshot curr;
    curr.orders = {{"ORD-001", "S-001", "고객A", 10, OrderStatus::RESERVED}};

    EXPECT_TRUE(monitor.hasChanged(prev, curr));
}

TEST(DataMonitorTest, HasChangedReturnsTrueWhenOrderStatusChanges) {
    auto mock = std::make_shared<MockReader>();
    DataMonitor monitor(mock);

    DataMonitor::Snapshot prev;
    prev.orders = {{"ORD-001", "S-001", "고객A", 10, OrderStatus::RESERVED}};

    DataMonitor::Snapshot curr;
    curr.orders = {{"ORD-001", "S-001", "고객A", 10, OrderStatus::CONFIRMED}};

    EXPECT_TRUE(monitor.hasChanged(prev, curr));
}

// ── DataMonitor: render (smoke test) ────────────────────────────────────────

TEST(DataMonitorTest, RenderDoesNotCrashWithEmptySnapshot) {
    auto mock = std::make_shared<MockReader>();
    DataMonitor monitor(mock);

    std::ostringstream oss;
    auto* old = std::cout.rdbuf(oss.rdbuf());
    monitor.render(DataMonitor::Snapshot{}, false);
    std::cout.rdbuf(old);

    EXPECT_FALSE(oss.str().empty());
}

TEST(DataMonitorTest, RenderContainsChangedNoticeWhenFlagSet) {
    auto mock = std::make_shared<MockReader>();
    DataMonitor monitor(mock);

    std::ostringstream oss;
    auto* old = std::cout.rdbuf(oss.rdbuf());
    monitor.render(DataMonitor::Snapshot{}, true);
    std::cout.rdbuf(old);

    EXPECT_NE(oss.str().find("변경이 감지"), std::string::npos);
}

TEST(DataMonitorTest, RenderContainsSampleAndOrderHeaders) {
    auto mock = std::make_shared<MockReader>();
    DataMonitor monitor(mock);

    DataMonitor::Snapshot snap;
    snap.samples = {{"S-001", "웨이퍼A", 30.0, 0.92, 100}};
    snap.orders  = {{"ORD-001", "S-001", "고객A", 5, OrderStatus::RESERVED}};

    std::ostringstream oss;
    auto* old = std::cout.rdbuf(oss.rdbuf());
    monitor.render(snap, false);
    std::cout.rdbuf(old);

    EXPECT_NE(oss.str().find("시료"), std::string::npos);
    EXPECT_NE(oss.str().find("주문"), std::string::npos);
    EXPECT_NE(oss.str().find("S-001"), std::string::npos);
    EXPECT_NE(oss.str().find("ORD-001"), std::string::npos);
}

// ── JsonReader: 파일 I/O ─────────────────────────────────────────────────────

class JsonReaderTest : public ::testing::Test {
protected:
    std::string samplesFile_{"temp_dm_samples.json"};
    std::string ordersFile_{"temp_dm_orders.json"};

    void SetUp() override {
        std::filesystem::remove(samplesFile_);
        std::filesystem::remove(ordersFile_);
    }
    void TearDown() override {
        std::filesystem::remove(samplesFile_);
        std::filesystem::remove(ordersFile_);
    }
};

TEST_F(JsonReaderTest, ReturnEmptyWhenFilesAbsent) {
    JsonReader reader(samplesFile_, ordersFile_);
    EXPECT_TRUE(reader.readSamples().empty());
    EXPECT_TRUE(reader.readOrders().empty());
}

TEST_F(JsonReaderTest, ReadsSamplesFromFile) {
    std::ofstream f(samplesFile_);
    f << R"([{"id":"S-001","name":"웨이퍼","avgProductionTime":30.0,"yield":0.92,"stock":100}])";
    f.close();

    JsonReader reader(samplesFile_, ordersFile_);
    auto samples = reader.readSamples();
    ASSERT_EQ(samples.size(), 1u);
    EXPECT_EQ(samples[0].id, "S-001");
    EXPECT_EQ(samples[0].stock, 100);
}

TEST_F(JsonReaderTest, ReadsOrdersFromFile) {
    std::ofstream f(ordersFile_);
    f << R"([{"id":"ORD-001","sampleId":"S-001","customerName":"고객A","quantity":10,"status":"RESERVED"}])";
    f.close();

    JsonReader reader(samplesFile_, ordersFile_);
    auto orders = reader.readOrders();
    ASSERT_EQ(orders.size(), 1u);
    EXPECT_EQ(orders[0].id, "ORD-001");
    EXPECT_EQ(orders[0].status, OrderStatus::RESERVED);
}

TEST_F(JsonReaderTest, ReturnEmptyOnMalformedJson) {
    std::ofstream f(samplesFile_);
    f << "{ not valid json [[[";
    f.close();

    JsonReader reader(samplesFile_, ordersFile_);
    EXPECT_TRUE(reader.readSamples().empty());
}

TEST_F(JsonReaderTest, ReadsMultipleOrders) {
    std::ofstream f(ordersFile_);
    f << R"([
        {"id":"ORD-001","sampleId":"S-001","customerName":"A","quantity":10,"status":"RESERVED"},
        {"id":"ORD-002","sampleId":"S-002","customerName":"B","quantity":20,"status":"CONFIRMED"},
        {"id":"ORD-003","sampleId":"S-001","customerName":"C","quantity":5,"status":"PRODUCING"}
    ])";
    f.close();

    JsonReader reader(samplesFile_, ordersFile_);
    auto orders = reader.readOrders();
    ASSERT_EQ(orders.size(), 3u);
    EXPECT_EQ(orders[1].status, OrderStatus::CONFIRMED);
    EXPECT_EQ(orders[2].status, OrderStatus::PRODUCING);
}
