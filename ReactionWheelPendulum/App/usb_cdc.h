/*
 * usb_cdc.h — USB 가상 시리얼 포트 (CDC-ACM)
 *
 * 보드의 USB-C 케이블 하나로 PC 에 /dev/ttyACM0 이 생기고, printf 출력이 그리로 간다.
 * (UART 핀 PA9 로도 동시에 나감)
 */
#ifndef USB_CDC_H
#define USB_CDC_H

#include <stdbool.h>
#include <stdint.h>

void usb_cdc_init(void);                            /* 클럭/USB 초기화 후 PC 에 연결 */
/* 버퍼에 통째로 넣는다. 자리가 없으면 최대 50 ms 기다리고, 그래도 없으면 통째로 버림 (반쪽 줄 방지).
 * main 루프에서만 부를 것 (인터럽트 안에서 부르면 안 됨). */
bool usb_cdc_write(const uint8_t *data, uint32_t len);
bool usb_cdc_connected(void);                       /* PC 에서 포트를 열었으면 true */
bool usb_cdc_read(uint8_t *c);                      /* PC 가 보낸 글자 하나 꺼내기. 없으면 false */

#endif /* USB_CDC_H */
