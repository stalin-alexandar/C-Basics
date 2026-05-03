
#include "stdint.h"
#include <stm32f407xx.h>

volatile uint32_t msTicks;
void SysTick_Handler(){msTicks++;}

void msDelay(uint16_t ms){ uint32_t s = msTicks; while((msTicks - s) < ms);  }

void uart_init(){

	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
	GPIOA->MODER &= ~(0xFU << 4);
	GPIOA->MODER |= (0xAU << 4);
	GPIOA->AFR[0] &= ~(0xFFU << 8);
	GPIOA->AFR[0] |= (0x77U << 8);
	USART2->CR1 = 0;
	USART2->BRR = 1667;
	USART2->CR1 |= USART_CR1_UE;
	USART2->CR1 |= (USART_CR1_TE | USART_CR1_RE);

	}

void uart_str(const char *s){while(*s){while(!(USART2->SR & USART_SR_TXE)); USART2->DR = *s++;}}
void uart_char(char c){while(!(USART2->SR & USART_SR_TXE)); USART2->DR = c;}

typedef void (*CommandFunc_t) (void);

// ===== Command functions =====
void cmd_green_led(void) {
    GPIOD->ODR ^= (1U << 12);
    uart_str("Green toggled\r\n");
}
void cmd_orange_led(void) {
    GPIOD->ODR ^= (1U << 13);
    uart_str("Orange toggled\r\n");
}
void cmd_red_led(void) {
    GPIOD->ODR ^= (1U << 14);
    uart_str("Red toggled\r\n");
}
void cmd_blue_led(void) {
    GPIOD->ODR ^= (1U << 15);
    uart_str("Blue toggled\r\n");
}
void cmd_all_on(void) {
    GPIOD->ODR |= (0xFU << 12);
    uart_str("All LEDs ON\r\n");
}
void cmd_all_off(void) {
    GPIOD->ODR &= ~(0xFU << 12);
    uart_str("All LEDs OFF\r\n");
}
void cmd_chase(void) {
    uart_str("Chase pattern...\r\n");
    for (int round = 0; round < 3; round++) {
        for (int pin = 12; pin <= 15; pin++) {
            GPIOD->ODR = (1U << pin);
            msDelay(100);
        }
    }
    GPIOD->ODR &= ~(0xFU << 12);
}

typedef struct{

	char key;
    CommandFunc_t handler;
    const char *description;

}command_t;

const command_t cmd_table[] = {

		{ 'g', cmd_green_led, "Toggle green LED"},
		{ 'r', cmd_red_led, "Toggle red LED"},
		{ 'b', cmd_blue_led, "Toggle blue LED"},
		{ 'o', cmd_orange_led, "Toggle orange LED"},
		{ '1', cmd_all_on, "On all LED"},
		{ '0', cmd_all_off, "Off all LED"},
		{ 'c', cmd_chase, "Chase all LED"},

};

#define NUM_OF_CMDS (sizeof(cmd_table)/sizeof(cmd_table[0]))

static CommandFunc_t user_callback = (void*)0; //NULL

void register_callback(CommandFunc_t func){

	user_callback = func;
	uart_str("user callback registered !\r\n");

}

void custom_blink(void){

	for(int i=0; i <= 6; i++){

		GPIOD->ODR ^= ((1U<<12) | (1U<<14));
		msDelay(100);
	}
	uart_str("Custom LED Started\r\n");
}

void print_help(){

	 uart_str("\r\n=== Command List ===\r\n");

	 for(uint32_t i=0; i < NUM_OF_CMDS; i++){

			uart_str("  '");
			uart_char(cmd_table[i].key);
			uart_str(" - ");
			uart_str(cmd_table[i].description);
			uart_str("\r\n");

	 }
	    uart_str("  'x' - Run custom callback\r\n");
	    uart_str("  'h' - Show this help\r\n");
	    uart_str("========================\r\n\r\n");

}

void excute_cmd(char key){

	 for(uint32_t i=0; i < NUM_OF_CMDS; i++){

		 if(cmd_table[i].key == key){

			 cmd_table[i].handler();
			 return;
		 }

	 }

	 if(key == 'x'){
		 if(user_callback != (void*)0)
			 user_callback();
		 else
			 uart_str("user callback not registered \r\n");
	 }
	 else if(key == 'h'){
		 print_help();
	 }
	 else{
		 uart_str("Unknown command. Press 'h' for help.\r\n");
	 }
}



int main(){

SysTick_Config(16000);

uart_init();
msDelay(500);

RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
GPIOD->MODER &= ~(0xFFU << 24);
GPIOD->MODER |= (0x55U << 24);

register_callback(custom_blink);

uart_str("\r\n=== POINTER FUNCTION DEMO ===\r\n");
print_help();

while(1){
if(USART2->SR & USART_SR_RXNE){

	char c = (char)(USART2->DR & 0xFF);
    uart_str("> ");
    uart_char(c);
    uart_str("\r\n");
    excute_cmd(c);

		}

	}

}
