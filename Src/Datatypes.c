// ============================================
// FLASH THIS: Data Types Demo on STM32F407
// Blinks LEDs based on sizeof() results
// Board: STM32F407 Discovery
// ============================================
#include "stm32f407xx.h"
#include <stdint.h>

// Delay using software loop
void delay(volatile uint32_t count) {
    while (count--);
}

// Blink PD12 (green LED) N times
void blink_n(uint8_t n) {
    for (uint8_t i = 0; i < n; i++) {
        GPIOD->BSRR = (1U << 12);        // LED ON
        delay(300000);
        GPIOD->BSRR = (1U << (12 + 16)); // LED OFF
        delay(300000);
    }
    delay(1000000);  // pause between groups
}

int main(void) {
    // Enable GPIOD clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;

    // PD12 as output
    GPIOD->MODER &= ~(3U << 24);
    GPIOD->MODER |=  (1U << 24);

    // Verify data sizes — LED blinks show sizeof()
    // uint8_t  = 1 byte  -> 1 blink
    // uint16_t = 2 bytes -> 2 blinks
    // uint32_t = 4 bytes -> 4 blinks
    // float    = 4 bytes -> 4 blinks
    // pointer  = 4 bytes -> 4 blinks (32-bit MCU!)
    volatile uint8_t  a = 0xFF;
    volatile uint16_t b = 0xFFFF;
    volatile uint32_t c = 0xFFFFFFFF;
    volatile float    d = 3.14f;
    volatile uint32_t *ptr = &c;

    // Suppress unused warnings
    (void)a; (void)b; (void)c; (void)d; (void)ptr;

    while (1) {
        blink_n(sizeof(a));    // 1 blink
        blink_n(sizeof(b));    // 2 blinks
        blink_n(sizeof(c));    // 4 blinks
        blink_n(sizeof(d));    // 4 blinks
        blink_n(sizeof(ptr));  // 4 blinks (32-bit ARM!)
        delay(3000000);        // long pause, then repeat
    }
}
