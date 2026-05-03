/*
 * memory.c
 *
 *  Created on: Apr 4, 2026
 *      Author: acer
 */

#include <stdio.h>
#include "stm32f407xx.h"


volatile uint32_t msTicks = 0;
void SysTick_Handler(){
	msTicks++;
}

void msDelay(uint32_t ms){
	uint32_t s = msTicks;
	while((msTicks - s) < ms);
	}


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

void uart_print(const char *s){

 while(*s){

	 while(!(USART2->SR & USART_SR_TXE));
	 USART2->DR = *s++;

 }

}

void uart_hex32(uint32_t x){

	const char h[] = "0123456789ABCDEF";
	uart_print("0x");
	for(int8_t i = 28; i>=0; i-=4){
		char c[2] = {h[(x >> i) & 0xF],0};
		uart_print(c);
	}

}

void uart_int(int32_t n){

	char b[12]; uint8_t i = 0;
	if(n == 0) { uart_print("0"); return; }
	if(n < 0) {
		if(n == INT32_MIN){
			uart_print("-2147483648");
			return;
		}
		uart_print("-"); n=-n;
	}
	while(n > 0){b[i++]='0' + n%10; n/=10;}
	while(i > 0){char c[2] = {b[--i], 0}; uart_print(c);}

}

//.rodata -> Flash Memory

const uint32_t flash_data = 0xCEDFBEEA ;
const char flash_str[] = "HI I AM FROM FLASH";

//.data -> Flash to RAM at startup

uint32_t init_global = 0xCEDFBEEA ;
uint8_t arr[4] = {1, 2, 3, 4};

//.bss -> RAM

uint32_t uninit_global;
uint8_t buf[12];

// STACK DEPTH

void stack_depth_testing(uint32_t Depth){

    volatile uint8_t local_data[32];
    local_data[0] = (uint8_t)Depth;
    (void)local_data;

    uart_print("Depth ");
    uart_int((int32_t)Depth);
    uart_print(": SP =");
    volatile uint32_t sp;
    __asm volatile ("MOV %0, SP" : "=r" (sp));
    uart_hex32(sp);
    uart_print("\r\n");


   if(Depth < 5){

	   stack_depth_testing(Depth+1);
	   msDelay(100);

   }
}



int main(){

	SysTick_Config(16000);

    uart_init();
	msDelay(500);

	RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
	GPIOD->MODER &= ~(0xFFU << 24);
	GPIOD->MODER |= (0x55U << 24);

	volatile uint32_t stack_var = 0x12345678;

    uart_print("\r\n========================================\r\n");
    uart_print("   STM32F407 Memory Layout Explorer\r\n");
    uart_print("========================================\r\n\r\n");

    //.text -> In Flash memory

    uart_print("[.text] FLASH - Code\r\n");
    uart_print("main() at: ");
    uart_hex32((uint32_t)(uintptr_t)&main);
    uart_print("\r\n\r\n");

    //.rodata -> In Flash memory

    uart_print("[.rodata] FLASH - Constants\r\n");
    uart_print("flash_data at: ");
    uart_hex32((uint32_t)(uintptr_t)&flash_data);
    uart_print(" = ");
    uart_hex32(flash_data);
    uart_print("\r\n");
    uart_print("flash_str at: ");
    uart_hex32((uint32_t)(uintptr_t)flash_str);
    uart_print("\r\n\r\n");

    // .data section (RAM, init from Flash)
      uart_print("[.data] RAM - Initialized globals\r\n");
      uart_print("  initialized_global: ");
      uart_hex32((uint32_t)(uintptr_t)&init_global);
      uart_print(" = "); uart_hex32(init_global);
      uart_print("\r\n");
      uart_print("  init_array at:    ");
      uart_hex32((uint32_t)(uintptr_t)arr);
      uart_print("\r\n\r\n");

      // .bss section (RAM, zeroed)
       uart_print("[.bss] RAM - Zero-initialized\r\n");
       uart_print("  uninit_global at: ");
       uart_hex32((uint32_t)(uintptr_t)&uninit_global);
       uart_print(" = "); uart_hex32(uninit_global);
       uart_print(" (should be 0!)\r\n");
       uart_print("  zero_buffer at:   ");
       uart_hex32((uint32_t)(uintptr_t)buf);
       uart_print("\r\n\r\n");

       // Stack (RAM, grows downward)
       uart_print("[STACK] RAM - Local variables\r\n");
       uart_print("  stack_var at:     ");
       uart_hex32((uint32_t)(uintptr_t)&stack_var);
       uart_print("\r\n");
       uart_print("  Stack grows DOWN -watch SP decrease:\r\n");
       stack_depth_testing(1);

       uart_print("\r\n");

       // Peripherals
       uart_print("[PERIPH] Memory-mapped I/O\r\n");
       uart_print("  GPIOD at:         ");
       uart_hex32((uint32_t)(uintptr_t)GPIOD);
       uart_print("\r\n");
       uart_print("  RCC at:           ");
       uart_hex32((uint32_t)(uintptr_t)RCC);
       uart_print("\r\n\r\n");

       uint8_t all_ok = 1;
       if(uninit_global != 0) all_ok = 0;
       if(init_global != 0xCEDFBEEA) all_ok = 0;

       if(all_ok){
    	   uart_print("All memory sections OK!\r\n");
           GPIOD->BSRR |= (1U << 12);
       }
       else{
    	   uart_print("ERROR in memory init!\r\n");
    	   GPIOD->BSRR |= (1U << 14);
       }


while(1){
   msDelay(1000);
	}
}
