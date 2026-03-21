#pragma once
#include <chrono>

class LatencyAnalyzer {
public:
    // 🔹 디코더 지연 측정용
    void markDecodeInput();
    void markDecodeOutput();

    // 🔹 디스플레이 지연 측정용
    void markDisplayInput();
    void markDisplayOutput();

    float getDecodeLatencyMs() const;
    float getDisplayLatencyMs() const;

private:
    std::chrono::steady_clock::time_point
        tDecodeStart, tDecodeEnd,
        tDisplayStart, tDisplayEnd,
        tDisplay;

    float decodeLatencyMs = 0.0f;
    float displayLatencyMs = 0.0f;
};
