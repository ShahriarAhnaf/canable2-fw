/* No flash programming on the host. Skip the ARM-only RAM section attribute. */
#define STM32G4xx_FLASH_RAMFUNC_H
#include <assert.h>
#include <string.h>
#include "stm32g4xx_hal.h"
#include "error.h"
#include "led.h"
#include "usbd_cdc_if.h"
#undef __HAL_RCC_FDCAN_CLK_ENABLE
#undef __HAL_RCC_GPIOB_CLK_ENABLE
#undef __HAL_RCC_GPIOC_CLK_ENABLE
#undef __HAL_RCC_GPIOA_CLK_ENABLE
#define __HAL_RCC_FDCAN_CLK_ENABLE()
#define __HAL_RCC_GPIOB_CLK_ENABLE()
#define __HAL_RCC_GPIOC_CLK_ENABLE()
#define __HAL_RCC_GPIOA_CLK_ENABLE()
#undef FDCAN1
static FDCAN_GlobalTypeDef registers;
#define FDCAN1 (&registers)
#include "../src/can.c"
#undef snprintf
#undef vsnprintf
#undef sprintf
#include "../src/slcan.c"
static int connected, high, starts, fail;
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState value) {
    if (p==GPIOB && pin==GPIO_PIN_9) high=value;
}
void HAL_GPIO_Init(GPIO_TypeDef *p, GPIO_InitTypeDef *pin) {
    if (p==GPIOB && pin->Pin==GPIO_PIN_9) {
        assert(high);
        connected=pin->Mode==GPIO_MODE_AF_PP;
    }
}
HAL_StatusTypeDef HAL_FDCAN_Init(FDCAN_HandleTypeDef *h) {
    assert(!connected && h->Init.NominalPrescaler==20);
    registers.CCCR=h->Init.Mode==FDCAN_MODE_BUS_MONITORING && !fail ? FDCAN_CCCR_MON : 0;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_FDCAN_Start(FDCAN_HandleTypeDef *h) {starts++;return HAL_OK;}
HAL_StatusTypeDef HAL_FDCAN_Stop(FDCAN_HandleTypeDef *h) {assert(!connected);return HAL_OK;}
void led_green_on(void){}
void led_blue_on(void){}
void error_assert(error_t e){assert(0);}
uint32_t error_reg(void){return 0;}
void cdc_transmit(uint8_t *b,uint16_t n){}
int snprintf_(char *b,size_t n,const char *f,...){return 0;}
static void send_cmd(char *s){uint8_t b[32]={0};memcpy(b,s,strlen(s));slcan_parse_str(b,strlen(s));}
int main(void) {
    can_init();
    assert(high && !connected && !starts && bus_state==OFF_BUS);
    send_cmd("O");
    assert(starts==1 && !connected && (registers.CCCR & FDCAN_CCCR_MON));
    send_cmd("t1232A55A");assert(txqueue.head==0);
    send_cmd("C");send_cmd("S6");send_cmd("A0");send_cmd("M1");send_cmd("O");
    assert(!connected && monitor && starts==2);
    send_cmd("C");send_cmd("M0");send_cmd("O");send_cmd("t1232A55A");
#ifdef SLIPSTREAM_ALLOW_ACTIVE
    assert(connected && !monitor && txqueue.head==1);
#else
    assert(!connected && monitor && !txqueue.head);
#endif
    send_cmd("C");send_cmd("O");
    assert(!connected && monitor && !txqueue.head);
    send_cmd("C");send_cmd("M0");send_cmd("M2");send_cmd("O");
    assert(!connected && monitor);
    send_cmd("C");fail=1;send_cmd("O");
    assert(!connected && bus_state==OFF_BUS);
    fail=0;send_cmd("M0");send_cmd("O");can_usb_reset();
    assert(!connected && monitor && reset_pending);
}
