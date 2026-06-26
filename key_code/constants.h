#pragma once
#include <array>
#include <cstdint>

/* 
WIRING CONSTANTS
*/
inline constexpr int LOCAL_MUX_ADDRESS {4};
inline constexpr std::array<int, 4> PINS_LOCAL_MUX_SELECT {{0, 1, 2, 3}};
inline constexpr std::uint32_t LOCAL_MUX_MASK = 0xF; // first 4 bits for GPIO 0-3
struct SpiPins {
    int miso;
    int cs;
    int clk;
    int mosi;
};
inline constexpr SpiPins PINS_GLOBAL_MUX_SPI {12, 13, 14, 15};
