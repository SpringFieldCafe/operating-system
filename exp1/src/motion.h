#pragma once

#include <array>
#include <cstdint>
#include <ctime>
#include <stdexcept>

struct Motion {
    using I64 = std::int64_t;
    static constexpr I64 second = 1'000'000'000;
