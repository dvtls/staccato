#include "mux.h"
#include "constants.h"

#include <cassert>
#include "hardware/gpio.h"
#include "hardware/spi.h"

/*
LOCAL MULTIPLEXER DECLARATIONS
*/

void LocalMux::init() {
    // Guard against initializing multiple times
    if (initialized_) return;
    // Initialize select pins for local multiplexer
    for (const auto& pin : PINS_LOCAL_MUX_SELECT) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
    }
    initialized_ = true;
}

int LocalMux::getAddress() const {
    assert(initialized_);
    return address_;
}

void LocalMux::setAddress(int channel) {
    assert(initialized_ && channel >= 0 && channel <= 15);
    gpio_put_masked(LOCAL_MUX_MASK, channel);
}

/*
GLOBAL MULTIPLEXER DECLARATIONS
*/

void GlobalMux::init() {
    // Initialize SPI with global multiplexer
    spi_init(spi1, 3600 * 1000); // 3.6Mhz (max at 5V)
    // Match MCP3008 settings: 0,0 mode, MSB first
    spi_set_format(spi1, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(PINS_GLOBAL_MUX_SPI.miso, GPIO_FUNC_SPI);
    gpio_set_function(PINS_GLOBAL_MUX_SPI.clk, GPIO_FUNC_SPI);
    gpio_set_function(PINS_GLOBAL_MUX_SPI.mosi, GPIO_FUNC_SPI);
    // CS is normal GPIO
    gpio_init(PINS_GLOBAL_MUX_SPI.cs);
    gpio_set_dir(PINS_GLOBAL_MUX_SPI.cs, GPIO_OUT);
    gpio_put(PINS_GLOBAL_MUX_SPI.cs, 1); // Default off
    initialized_ = true;
}

void GlobalMux::csSelect() {
    assert(initialized_);
    // Purpose of asm is to give time for select line to settle (per Pico example code)
    asm volatile("nop \n nop \n nop");
    gpio_put(PINS_GLOBAL_MUX_SPI.cs, 0);
    asm volatile("nop \n nop \n nop");
}

void GlobalMux::csDeselect() {
    assert(initialized_);
    asm volatile("nop \n nop \n nop");
    gpio_put(PINS_GLOBAL_MUX_SPI.cs, 1);
    asm volatile("nop \n nop \n nop");
}

int GlobalMux::readChannel(int channel) {
    assert(initialized_ && channel >=0 && channel <= 7);
    std::array<uint8_t, 3> tx {
        0x01,                               // start
        (uint8_t)(0x80 | (channel << 4)),   // single-ended mode, channel address
        0x00                                // dummy byte
    };
    std::array<uint8_t, 3> rx {};

    csSelect();
    spi_write_read_blocking(spi1, tx.data(), rx.data(), 3);
    csDeselect();
    
    int result = ((rx[1] & 0x03) << 8) | rx[2];
    return result;
}
