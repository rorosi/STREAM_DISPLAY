#include "App_LatencyAnalyzer.h"
#include <QDebug>
using namespace std::chrono;

// =====================================================
// 🔹 Decoding Start
// =====================================================
void LatencyAnalyzer::markDecodeInput() {
    tDecodeStart = steady_clock::now();
}

// =====================================================
// 🔹 Decoding End
// =====================================================
void LatencyAnalyzer::markDecodeOutput() {
    tDecodeEnd = steady_clock::now();
    decodeLatencyMs =
        duration_cast<nanoseconds>(tDecodeEnd - tDecodeStart).count() / 1e6f;

    // Display Input = Decode Output 기준
    tDisplayStart = tDecodeEnd;
}

// =====================================================
// 🔹 Display Input = 화면 그리기 직전 시점
// =====================================================
void LatencyAnalyzer::markDisplayInput() {
    tDisplayStart = steady_clock::now();
}

// =====================================================
// 🔹 Display Latency = (Decode End → Appsink new-sample)
// =====================================================
void LatencyAnalyzer::markDisplayOutput() {
    tDisplayEnd = steady_clock::now();
    displayLatencyMs =
        duration_cast<nanoseconds>(tDisplayEnd - tDisplayStart).count() / 1e6f;
}

// =====================================================
// 🔹 Getter
// =====================================================
float LatencyAnalyzer::getDecodeLatencyMs() const {
    return decodeLatencyMs;
}

float LatencyAnalyzer::getDisplayLatencyMs() const {
    return displayLatencyMs;
}
