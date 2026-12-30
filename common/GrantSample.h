#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <type_traits>

struct GrantSample {
    static constexpr char uuid[] = "9b653a6c-af19-491c-8412-43049934539a";
    // Exclude any padding after z from the notification.
    static constexpr std::size_t wireSize = 10;

    std::uint32_t timeUs;
    std::int16_t x;
    std::int16_t y;
    std::int16_t z;
};

static_assert(std::endian::native == std::endian::little);
static_assert(std::is_standard_layout_v<GrantSample>);
static_assert(std::is_trivially_copyable_v<GrantSample>);
static_assert(offsetof(GrantSample, x) == 4 && offsetof(GrantSample, y) == 6);
static_assert(offsetof(GrantSample, z) + sizeof(GrantSample::z) == GrantSample::wireSize);
