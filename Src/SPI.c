#include <stdint.h>
#include "stm32f407xx.h"


volatile uint32_t msTicks;
void SysTick_Handler(){ msTicks++; }

void msDelay(uint16_t ms){ uint32_t s = msTicks; while((msTicks - s) < ms); }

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

void uart_print(const char *s){while(*s){while(!(USART2->SR & USART_SR_TXE)); USART2->DR = *s++;}}

void uart_int(int16_t n){

	char b[12]; uint8_t i = 0;
	if(n < 0){ uart_print("-"); n=-n;}
	if(n == 0) {uart_print("0"); return;}
	while(n > 0){ b[i++] = '0' + n%10; n/=10;}
	while(i > 0){ char c[2] = {b[i--], 0}; uart_print(c);
	}
}

void spi1_init(){

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOEEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    GPIOA->MODER &= ~(0x3FU << 10);
    GPIOA->MODER |= (0x2AU << 10);

    GPIOA->AFR[0] &= ~(0xFFFU << 20);
    GPIOA->AFR[0] |= (0x555U << 20);

    GPIOE->MODER &= ~(3U << 6);
    GPIOE->MODER |=  (1U << 6);
    GPIOE->BSRR = (1U << 3);

    SPI1->CR1 |= (SPI_CR1_MSTR |(3U << 3)| SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_SPE);

}

uint8_t spirw(uint8_t d){

	while(!(SPI1->SR & SPI_SR_TXE));
	SPI1->DR = d;

	while(!(SPI1->SR & SPI_SR_RXNE));
	return (uint8_t)SPI1->DR;

}

uint8_t accel_read(uint8_t reg){

 GPIOE->BSRR = (1U << (16+3));
 spirw(reg | 0x80);
 uint8_t val = spirw(0);
 GPIOE->BSRR = (1U << 3);
 return val;

}

void accel_write(uint8_t reg, uint8_t val){

	 GPIOE->BSRR = (1U << (16+3));
	 spirw(reg & 0x7F);
	 spirw(val);
	 GPIOE->BSRR = (1U << 3);

}

void PWM_init(){

	RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
	RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

	GPIOD->MODER &= ~(0xFFU << 24);
	GPIOD->MODER |= (0xAAU << 24);
	GPIOD->AFR[1] &= ~(0xFFFF << 16);
	GPIOD->AFR[1] |= (0x2222 << 16);

	TIM4->PSC = 16 - 1;
	TIM4->ARR = 1000 - 1;
	TIM4->CCMR1 |= ((6U << 4) | (6U << 12) | TIM_CCMR1_OC1PE | TIM_CCMR1_OC2PE); //Pre-load to shadow register avoid sudden glitch
	TIM4->CCMR2 |= ((6U << 4) | (6U << 12) | TIM_CCMR2_OC3PE | TIM_CCMR2_OC4PE);
	TIM4->CCER |= (TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E | TIM_CCER_CC4E);
	TIM4->CR1 |= (TIM_CR1_ARPE | TIM_CR1_CEN);


}

int main(){

SysTick_Config(16000);

uart_init();
spi1_init();
PWM_init();

msDelay(100);

uint8_t who_am_i = accel_read(0x0FU);

if(who_am_i == 0x3FU)  accel_write(0x20U, 0x67U);
else accel_write(0x20U, 0x47U);

uart_print("\r\nTilt-o-Meter Started!\r\n");
uart_print("Tilt the board, watch LEDs glow!\r\n\r\n");


while(1){


int8_t x = (int8_t)accel_read(0x29U);
int8_t y = (int8_t)accel_read(0x2BU);


int16_t ax = (x > 0) ? x : 0;
int16_t bx = (x < 0) ?-x : 0;
int16_t ay = (y > 0) ? y : 0;
int16_t by = (y < 0) ?-y : 0;

TIM4->CCR1 = (uint16_t)bx * 15;
TIM4->CCR2 = (uint16_t)ay * 15;
TIM4->CCR3 = (uint16_t)ax * 15;
TIM4->CCR4 = (uint16_t)by * 15;

// UART output (every 200ms)
uart_print("X=");
uart_int(x);
uart_print("\tY=");
uart_int(y);
uart_print("\r\n");

msDelay(100);


	}
}
