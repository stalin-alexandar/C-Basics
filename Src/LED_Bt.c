#include <stdint.h>
#include "stm32f407xx.h"


volatile uint32_t msTicks;
void SysTick_Handler(){ msTicks++; }

void msDelay(uint16_t ms){uint32_t s = msTicks; while((msTicks - s) < ms);}


int8_t idx = 0;
uint8_t pins[] = {12, 13, 14, 15};
uint8_t speed = 200;
int8_t dir = 1;
uint8_t prev_btn = 0;
uint32_t hold = 0;


int main(){

SysTick_Config(16000);

RCC->AHB1ENR |= (RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOAEN) ;
GPIOD->MODER &= ~(0xFFU << 24);
GPIOD->MODER |=  (0x55U << 24);
GPIOA->PUPDR &= ~(3U << 0);
GPIOA->PUPDR |=  (2U << 0);  // Pull-down



while(1){
	uint8_t btn = (GPIOA->IDR & (1U << 0)) ? 1 : 0; //PA0


	GPIOD->ODR &= ~(0xFU << 12);
	GPIOD->BSRR = (1U << pins[idx]);

	msDelay(speed);


	if(btn && !prev_btn){
        msDelay(20);
		hold = msTicks;
	    dir = -dir;
	}

	if(btn){

	 uint32_t s = msTicks - hold;

		if(s > 500){

			speed = 50;

		}
		else{

			speed = 200;

		}

	}
	else{

		speed = 200;

	}

	prev_btn = btn;

idx+=dir;
if(idx > 3) idx = 0;
if(idx < 0) idx = 3;


}


}
