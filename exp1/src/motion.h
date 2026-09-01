#pragma once

#include <array>
#include <cstdint>
#include <ctime>
#include <stdexcept>

struct Motion {
    using I64 = std::int64_t;
    static constexpr I64 second = 1'000'000'000;
    static constexpr I64 track = 200 * second;
    static constexpr I64 period = 16'666'667;
    static constexpr std::array<int, 4> speed{10, 20, 30, 40};
    static constexpr int width = 1120, height = 520;
    static constexpr int x0 = 62, y0 = 46;
    static constexpr int dx = width - 2*x0, dy = height - 2*y0;

    static I64 now() {
        timespec t{};
        if (clock_gettime(CLOCK_MONOTONIC, &t) != 0)
            throw std::runtime_error("clock_gettime failed");
        return t.tv_sec * second + t.tv_nsec;
    }

    I64 started = 0, elapsed = 0, distance = 0, background = 0;
    std::uint64_t ticks = 0, callbacks = 0, paints = 0, maxBatch = 0;
    int gear = 1;
    bool hidden = false;

    void advance(I64 timestamp) {
        const I64 next = timestamp - started;
        const I64 dt = next - elapsed;
        distance += speed[gear] * dt;
        if (hidden) background += dt;
        elapsed = next;
    }
    I64 laps() const { return distance / track; }
    double progress() const { return double(distance % track) / track; }
    double x() const { return x0 + dx * progress(); }
    double y() const { return y0 + dy * progress(); }
    double seconds() const { return double(elapsed) / second; }
    int kmh() const { return speed[gear] * 36 / 10; }
};
