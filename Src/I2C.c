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
	while(i > 0){ char c[2] = {b[--i], 0}; uart_print(c);
	}
}

void uart_hex(uint8_t v){


	const char h[] = "0123456789ABCDEF";
	char c[3] = {h[v >> 4], h[0xF & v], 0};
	uart_print(c);

}

void i2c_init(){

	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

	GPIOB->MODER &= ~(0xFU << 12);
	GPIOB->MODER |= (0xAU << 12);
	GPIOB->OSPEEDR |= (0xAU << 12);
	GPIOB->OTYPER |= (0x3U << 6);   // open-drain configuration
	GPIOB->PUPDR &= ~(0xFU << 12);  // pull-up
	GPIOB->PUPDR |= (0x5U << 12);
	GPIOB->AFR[0] &= ~(0xFFU << 24);
	GPIOB->AFR[0] |= (0x44U << 24);

	I2C1->CR1 = I2C_CR1_SWRST;
	I2C1->CR1 = 0;
	I2C1->CR2 = 16; // Set clock frequency
	I2C1->CCR = 80; // configure clock  Fi2c = 100kHz
    I2C1->TRISE = 17;
    I2C1->CR1 |= I2C_CR1_ACK;
    I2C1->CR1 |= I2C_CR1_PE; // enable I2C
}

static uint8_t i2c_start(uint8_t addr, uint8_t rw){

          I2C1->CR1 |= I2C_CR1_START;
          uint16_t t = 50000;
          while(!(I2C1->SR1 & I2C_SR1_SB) && t--);
          if(!t)  return 0;
          I2C1->DR = (addr<<1) | (rw & 0x01);
          t = 50000;
          while(t--){

        	  if(I2C1->SR1 & I2C_SR1_ADDR){
        		  (void)I2C1->SR2;
				  return 1; // success
        	  }

				       if(I2C1->SR1 & I2C_SR1_AF){

				    	   I2C1->SR1 &= ~(I2C_SR1_AF);
				    	   I2C1->CR1 |= I2C_CR1_STOP;
				    	   return 0;
				       }
          }


       I2C1->CR1 |= I2C_CR1_STOP;
	   return 0;

}

static void i2c_stop(){

    I2C1->CR1 |= I2C_CR1_STOP;

}

static uint8_t i2c_write(uint8_t data){

	uint16_t t = 50000;
	while(!(I2C1->SR1 & I2C_SR1_TXE) && t--);
	if(!(I2C1->SR1 & I2C_SR1_TXE)) return 0;

	I2C1->DR = data;
	return 1;
}

static uint8_t i2c_read(uint8_t ack){

	if(ack) I2C1->CR1 |= I2C_CR1_ACK;
	else I2C1->CR1 &= ~I2C_CR1_ACK;
	uint16_t t = 50000;
	while(!(I2C1->SR1 & I2C_SR1_RXNE) && t--);
	if(!(I2C1->SR1 & I2C_SR1_RXNE)) return 0xFF;

	return (uint8_t)I2C1->DR;
}

// =========================================
// LIS3DSH I2C Driver
// =========================================

// I2C address: SA0/SDO=GND → 0x1D  (was 0x18 on LIS3DH)
//              SA0/SDO=VCC → 0x1E  (was 0x19 on LIS3DH)
#define LIS3DSH_ADDR        0x1D

// Register map — RENAMED AND RESHUFFLED vs LIS3DH
#define LIS3DSH_WHO_AM_I    0x0F  // Returns 0x3F (LIS3DH returned 0x33)
#define LIS3DSH_CTRL_REG4   0x20  // ODR + BDU + axis en  ← LIS3DH had CTRL_REG1 here
#define LIS3DSH_CTRL_REG5   0x24  // AA filter BW + full-scale ← LIS3DH had CTRL_REG4 at 0x23
#define LIS3DSH_CTRL_REG6   0x25  // IF_ADD_INC + FIFO/INT config (NO LIS3DH equivalent)
#define LIS3DSH_STATUS      0x27  // Same address as LIS3DH; bit3=ZYXDA
#define LIS3DSH_OUT_X_L     0x28  // Same as LIS3DH

// Full-scale selection: CTRL_REG5 bits [5:3]
// LIS3DSH gains a ±6g range that LIS3DH does NOT have
typedef enum {
    LIS3DSH_RANGE_2G  = 0x00,  // ±2g   (0.061 mg/digit) — was 1   mg/digit on LIS3DH
    LIS3DSH_RANGE_4G  = 0x08,  // ±4g   (0.122 mg/digit) — was 2   mg/digit
    LIS3DSH_RANGE_6G  = 0x10,  // ±6g   (0.183 mg/digit) — NEW, not on LIS3DH
    LIS3DSH_RANGE_8G  = 0x18,  // ±8g   (0.244 mg/digit) — was 4   mg/digit
    LIS3DSH_RANGE_16G = 0x20   // ±16g  (0.732 mg/digit) — was ~12 mg/digit
} LIS3DSH_Range_t;

typedef struct {
	int16_t x;
	int16_t y;
	int16_t z;
}LIS3DSH_Axis_t;

void lis3dsh_write(uint8_t reg, uint8_t val){

	i2c_start(LIS3DSH_ADDR, 0);  //write -> 0
	i2c_write(reg);
	i2c_write(val);
	i2c_stop();

}

uint8_t lis3dsh_read(uint8_t reg){

   i2c_start(LIS3DSH_ADDR, 0);  //write -> 0
   i2c_write(reg);
   i2c_start(LIS3DSH_ADDR, 1);  //read -> 1
   uint8_t val = i2c_read(0);   // NACK for 1 data
   i2c_stop();
   return val;

}

void lis3dsh_xyz_read(uint8_t *buf){

	i2c_start(LIS3DSH_ADDR, 0);
	i2c_write(LIS3DSH_OUT_X_L);
	i2c_start(LIS3DSH_ADDR, 1);
	for(int8_t i = 0; i < 5 ; i++){ buf[i] = i2c_read(1); }  // ACK continuously
	buf[5] = i2c_read(0);  // NACK after last data
	i2c_stop();

}

uint8_t lis3dsh_init(LIS3DSH_Range_t range){

	if(lis3dsh_read(LIS3DSH_WHO_AM_I)!=0x3F) return 0;


	lis3dsh_write(LIS3DSH_CTRL_REG4 , 0x6F);


	lis3dsh_write(LIS3DSH_CTRL_REG5, (uint8_t)range);


	lis3dsh_write(LIS3DSH_CTRL_REG6, 0x10);


	return 1;
}

LIS3DSH_Axis_t lis3dsh_read_msg(LIS3DSH_Range_t range){

      uint8_t buf[6]; // 0 - 5
      lis3dsh_xyz_read(buf);

      int16_t raw_x = (int16_t)(buf[0] | (buf[1] << 8));
      int16_t raw_y = (int16_t)(buf[2] | (buf[3] << 8));
      int16_t raw_z = (int16_t)(buf[4] | (buf[5] << 8));

      int32_t num;
      switch (range) {
		case LIS3DSH_RANGE_2G : num = 61; break;
		case LIS3DSH_RANGE_4G : num = 122; break;
		case LIS3DSH_RANGE_6G : num = 183; break;
		case LIS3DSH_RANGE_8G : num = 244; break;
		case LIS3DSH_RANGE_16G : num = 732; break;
		default: num = 61; break;
	}


  LIS3DSH_Axis_t d;
  d.x = (int16_t) ((int32_t)raw_x * num /1000);
  d.y = (int16_t) ((int32_t)raw_y * num /1000);
  d.z = (int16_t) ((int32_t)raw_z * num /1000);

  return d;
}

uint8_t lis3dsh_data_ready(void){

	return (lis3dsh_read(LIS3DSH_STATUS) & 0x08 ) ? 1 : 0;

}

int main(){

   SysTick_Config(16000);

   RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
   GPIOD->MODER &= ~(0xFFU << 24);
   GPIOD->MODER |=  (0x55U << 24);

   uart_init();
   i2c_init();

   msDelay(20);

  uint8_t who = lis3dsh_read(LIS3DSH_WHO_AM_I);
  uart_print("WHO_AM_I: 0x");
  uart_hex(who);
  uart_print("\r\n");
  if(who == 0x3F)  uart_print("LIS3DSH-mems found\r\n");
  else {
	  uart_print("LIS3DSH-mems not found\r\n");
	  GPIOD->BSRR = (1U<<14);
	  while(1);
  }

  LIS3DSH_Range_t range = LIS3DSH_RANGE_2G;
  if(!lis3dsh_init(range)) {
	  uart_print("LIS3DSH-mems Initialize Error\r\n");
	  GPIOD->BSRR = (1U<<14);
	  while(1);
  }


  	  uart_print("Range: +/-2g, ODR: 100Hz, BW: 800Hz\r\n");
      uart_print("\r\nReading acceleration...\r\n\r\n");
      msDelay(100);

      uint32_t sample = 0;
      while(1){

    	  if(!lis3dsh_data_ready()){ msDelay(1); continue;}

    	  LIS3DSH_Axis_t accel_data = lis3dsh_read_msg(range);

    	  if(sample % 5 == 0){  // output every 5 sample once

    	   uart_print("X=");
           if(accel_data.x >= 0) uart_print("");
           uart_int(accel_data.x);
           uart_print("\tmg  Y=");
           if(accel_data.y >= 0) uart_print("");
           uart_int(accel_data.y);
           uart_print("\tmg  Z=");
           if(accel_data.z >= 0) uart_print("");
           uart_int(accel_data.z);
           uart_print("\tmg | ");

           if(accel_data.z > 800)       uart_print("FLAT     ");
           else if(accel_data.x > 500)  uart_print("TILT FWD ");
           else if(accel_data.x < -500) uart_print("TILT BACK");
           else if(accel_data.y > 500)  uart_print("TILT RIGHT");
           else if(accel_data.y < -500) uart_print("TILT LEFT");
           else                  uart_print("ANGLED   ");
           uart_print("\r\n");

    	  }

    	  GPIOD->ODR &= ~(0xFU << 12);
          int16_t THR = 200;

          if(accel_data.y > THR)  GPIOD->ODR |= (1U << 12);
          if(accel_data.y < -THR)  GPIOD->ODR |= (1U << 13);
          if(accel_data.x > THR)  GPIOD->ODR |= (1U << 14);
          if(accel_data.x < -THR)  GPIOD->ODR |= (1U << 15);


          if(accel_data.z > 800){

        	  if((sample % 20) < 10) GPIOD->ODR |= (0xFU << 12);
        	  else  GPIOD->ODR &= ~(0xFU << 12);

          }

          sample++;
          msDelay(10);

      }



}
