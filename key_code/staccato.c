#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"

int main() {
    stdio_init_all();
    adc_init();

    // Make sure GPIO is high-impedance, no pullups etc
    adc_gpio_init(28);
    // Select ADC input 2 (GPIO 28)
    adc_select_input(2);

    while (true) {
        // Read the raw 12-bit value (0-4095)
        uint16_t result = adc_read();
        
        // Print to Serial for the VS Code Grapher
        printf("%u\n", result);

        // Delay for a few ms (e.g., 20ms = 50Hz)
        sleep_ms(20);
    }
}