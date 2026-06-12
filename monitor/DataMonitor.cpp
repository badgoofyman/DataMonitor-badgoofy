#include "DataMonitor.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <chrono>
#include <thread>
#include <ctime>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// ── 유틸리티 ────────────────────────────────────────────────────────────────

static void clearScreen() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(h, &csbi)) {
        std::cout << "\n\n";
        return;
    }
    DWORD size = static_cast<DWORD>(csbi.dwSize.X) * static_cast<DWORD>(csbi.dwSize.Y);
    COORD origin{0, 0};
    DWORD written{};
    FillConsoleOutputCharacterA(h, ' ', size, origin, &written);
    FillConsoleOutputAttribute(h, csbi.wAttributes, size, origin, &written);
    SetConsoleCursorPosition(h, origin);
#else
    std::cout << "\033[2J\033[H" << std::flush;
#endif
}

static std::string currentTimeStr() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm tm_info{};
#ifdef _WIN32
    localtime_s(&tm_info, &t);
#else
    localtime_r(&t, &tm_info);
#endif
    char buf[32]{};
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm_info);
    return buf;
}

// ── DataMonitor ─────────────────────────────────────────────────────────────

DataMonitor::DataMonitor(std::shared_ptr<IReader> reader, int pollIntervalMs)
    : reader_(std::move(reader))
    , pollIntervalMs_(pollIntervalMs) {}

DataMonitor::Snapshot DataMonitor::fetchSnapshot() const {
    return { reader_->readSamples(), reader_->readOrders() };
}

bool DataMonitor::hasChanged(const Snapshot& prev, const Snapshot& curr) const {
    return !(prev == curr);
}

void DataMonitor::run() {
    Snapshot prev{};
    bool firstRun = true;

    while (true) {
        Snapshot curr = fetchSnapshot();
        bool changed = !firstRun && hasChanged(prev, curr);

        clearScreen();
        render(curr, changed);

        prev = std::move(curr);
        firstRun = false;

        std::this_thread::sleep_for(std::chrono::milliseconds(pollIntervalMs_));
    }
}

// ── 렌더링 ──────────────────────────────────────────────────────────────────

void DataMonitor::render(const Snapshot& snap, bool changed) const {
    renderHeader(changed);
    renderSamples(snap.samples);
    std::cout << '\n';
    renderOrders(snap.orders);
    std::cout << "\n  [Ctrl+C 로 종료]\n";
}

void DataMonitor::renderHeader(bool changed) const {
    std::cout << "+=============================================================+\n";
    std::cout << "|          S-Semi DataMonitor                                 |\n";
    std::cout << "+=============================================================+\n";
    std::cout << "  갱신 시각 : " << currentTimeStr() << "\n";
    if (changed)
        std::cout << "  [!] 변경이 감지되었습니다.\n";
    std::cout << '\n';
}

// 한글 문자열은 터미널에서 2열을 차지하지만 std::setw 는 바이트 기준이다.
// 표시 너비를 맞추려면 displayPad(s, width) 로 공백 보정한다.
static std::string displayPad(const std::string& s, int displayWidth) {
    // UTF-8: 3바이트 시퀀스(0xE0~0xEF) = 한글 1자 → 화면 2열
    int extraBytes = 0;
    for (unsigned char c : s) {
        if ((c & 0xF0) == 0xE0) ++extraBytes; // 3-byte lead = CJK
    }
    int padCount = displayWidth - static_cast<int>(s.size()) - extraBytes;
    if (padCount < 0) padCount = 0;
    return s + std::string(padCount, ' ');
}

void DataMonitor::renderSamples(const std::vector<Sample>& samples) const {
    std::cout << "[ 시료 목록 ]  " << samples.size() << "건\n";
    std::cout << "+--------+--------------------------+----------+------+------+\n";
    std::cout << "| ID     | 이름                     | 생산(min) | 수율 | 재고 |\n";
    std::cout << "+--------+--------------------------+----------+------+------+\n";

    for (const auto& s : samples) {
        std::cout
            << "| " << std::left  << std::setw(6)  << s.id
            << " | " << displayPad(s.name, 24)
            << " | " << std::right << std::setw(8) << std::fixed << std::setprecision(1) << s.avgProductionTime
            << " | " << std::setw(4) << std::fixed << std::setprecision(2) << s.yield
            << " | " << std::setw(4) << s.stock
            << " |\n";
    }

    if (samples.empty())
        std::cout << "|               (데이터 없음)                              |\n";

    std::cout << "+--------+--------------------------+----------+------+------+\n";
}

void DataMonitor::renderOrders(const std::vector<Order>& orders) const {
    std::cout << "[ 주문 목록 ]  " << orders.size() << "건\n";
    std::cout << "+---------------------+--------+----------------+------+----------+\n";
    std::cout << "| 주문번호            | 시료ID | 고객명         | 수량 | 상태     |\n";
    std::cout << "+---------------------+--------+----------------+------+----------+\n";

    for (const auto& o : orders) {
        std::cout
            << "| " << std::left  << std::setw(19) << o.id
            << " | " << std::setw(6)  << o.sampleId
            << " | " << displayPad(o.customerName, 14)
            << " | " << std::right << std::setw(4) << o.quantity
            << " | " << std::left  << std::setw(8) << orderStatusToString(o.status)
            << " |\n";
    }

    if (orders.empty())
        std::cout << "|               (데이터 없음)                                    |\n";

    std::cout << "+---------------------+--------+----------------+------+----------+\n";
}
