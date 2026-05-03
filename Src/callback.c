// ============================================
// FLASH THIS: Function Pointers & Callbacks
// UART command dispatcher — type a key, runs a function
// Demonstrates dispatch tables, callbacks, and
// runtime function registration
// Board: STM32F407 Discovery
// ============================================
#include "stm32f407xx.h"
#include <stdint.h>

volatile uint32_t msTicks = 0;
void SysTick_Handler(void) { msTicks++; }
void delay_ms(uint32_t ms) {
    uint32_t s = msTicks; while ((msTicks - s) < ms);
}

// UART
void uart_init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    GPIOA->MODER &= ~((3U<<4)|(3U<<6));
    GPIOA->MODER |=  ((2U<<4)|(2U<<6));
    GPIOA->AFR[0] &= ~((0xFU<<8)|(0xFU<<12));
    GPIOA->AFR[0] |=  ((7U<<8)|(7U<<12));
    USART2->CR1 = 0; USART2->BRR = 1667;
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}
void uart_print(const char *s) {
    while (*s) { while (!(USART2->SR & USART_SR_TXE)); USART2->DR = *s++; }
}
void uart_char(char c) {
    while (!(USART2->SR & USART_SR_TXE)); USART2->DR = c;
}

// ===== TYPEDEF for function pointer =====
typedef void (*CommandFunc_t)(void);

// ===== Command functions =====
void cmd_green_toggle(void) {
    GPIOD->ODR ^= (1U << 12);
    uart_print("Green toggled\r\n");
}
void cmd_orange_toggle(void) {
    GPIOD->ODR ^= (1U << 13);
    uart_print("Orange toggled\r\n");
}
void cmd_red_toggle(void) {
    GPIOD->ODR ^= (1U << 14);
    uart_print("Red toggled\r\n");
}
void cmd_blue_toggle(void) {
    GPIOD->ODR ^= (1U << 15);
    uart_print("Blue toggled\r\n");
}
void cmd_all_on(void) {
    GPIOD->ODR |= (0xFU << 12);
    uart_print("All LEDs ON\r\n");
}
void cmd_all_off(void) {
    GPIOD->ODR &= ~(0xFU << 12);
    uart_print("All LEDs OFF\r\n");
}
void cmd_chase(void) {
    uart_print("Chase pattern...\r\n");
    for (int round = 0; round < 3; round++) {
        for (int pin = 12; pin <= 15; pin++) {
            GPIOD->ODR = (1U << pin);
            delay_ms(100);
        }
    }
    GPIOD->ODR &= ~(0xFU << 12);
}

// ===== DISPATCH TABLE: maps char -> function =====
typedef struct {
    char key;                // Key to press
    CommandFunc_t handler;   // Function to call
    const char *description; // Help text
} Command_t;

const Command_t command_table[] = {
    { 'g', cmd_green_toggle,  "Toggle green LED" },
    { 'o', cmd_orange_toggle, "Toggle orange LED" },
    { 'r', cmd_red_toggle,    "Toggle red LED" },
    { 'b', cmd_blue_toggle,   "Toggle blue LED" },
    { '1', cmd_all_on,        "All LEDs ON" },
    { '0', cmd_all_off,       "All LEDs OFF" },
    { 'c', cmd_chase,         "Chase pattern" },
};
#define NUM_COMMANDS (sizeof(command_table) / sizeof(command_table[0]))

// ===== CALLBACK: Runtime-registered function =====
// A "slot" where user can register a custom callback
static CommandFunc_t user_callback = (void *)0;  // NULL = no callback

void register_callback(CommandFunc_t func) {
    user_callback = func;
    uart_print("Custom callback registered!\r\n");
}

// Example custom function
void my_custom_blink(void) {
    for (int i = 0; i < 6; i++) {
        GPIOD->ODR ^= (1U << 12) | (1U << 14);  // Toggle green+red
        delay_ms(100);
    }
    uart_print("Custom blink done!\r\n");
}

void print_help(void) {
    uart_print("\r\n=== Command List ===\r\n");
    for (uint32_t i = 0; i < NUM_COMMANDS; i++) {
        uart_print("  '");
        uart_char(command_table[i].key);
        uart_print("' - ");
        uart_print(command_table[i].description);
        uart_print("\r\n");
    }
    uart_print("  'x' - Run custom callback\r\n");
    uart_print("  'h' - Show this help\r\n");
    uart_print("========================\r\n\r\n");
}

// ===== LOOKUP: Find and execute command =====
void execute_command(char key) {
    // Search dispatch table
    for (uint32_t i = 0; i < NUM_COMMANDS; i++) {
        if (command_table[i].key == key) {
            // Call via function pointer!
            command_table[i].handler();
            return;
        }
    }

    // Special commands
    if (key == 'x') {
        if (user_callback != (void *)0) {
            user_callback();  // Call registered callback
        } else {
            uart_print("No callback registered!\r\n");
        }
        return;
    }
    if (key == 'h') { print_help(); return; }

    uart_print("Unknown command. Press 'h' for help.\r\n");
}

int main(void) {
    SysTick_Config(16000);

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    GPIOD->MODER &= ~(0xFFU << 24);
    GPIOD->MODER |=  (0x55U << 24);

    uart_init();
    delay_ms(100);

    // Register our custom callback
    register_callback(my_custom_blink);

    uart_print("\r\n=== Function Pointer Demo ===\r\n");
    print_help();

    while (1) {
        // Check for UART input
        if (USART2->SR & USART_SR_RXNE) {
            char c = (char)(USART2->DR & 0xFF);
            uart_print("> ");
            uart_char(c);
            uart_print("\r\n");
            execute_command(c);
        }
    }
}
