#include <memory>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#ifdef _DEBUG
#include <gmock/gmock.h>
#endif
#include "reader/JsonReader.h"
#include "monitor/DataMonitor.h"

static const std::string SAMPLES_FILE = "data/samples.json";
static const std::string ORDERS_FILE  = "data/orders.json";

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

#ifdef _DEBUG
    ::testing::InitGoogleMock(&argc, argv);
    return RUN_ALL_TESTS();
#else
    auto reader = std::make_shared<JsonReader>(SAMPLES_FILE, ORDERS_FILE);
    DataMonitor monitor(reader);
    monitor.run();
    return 0;
#endif
}
