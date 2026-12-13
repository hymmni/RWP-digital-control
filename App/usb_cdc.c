/*
 * usb_cdc.c — 최소 USB CDC-ACM 장치 (HAL PCD 위에 직접 구현)
 *
 * 엔드포인트: EP0 제어(64B), EP1 OUT/IN 벌크(64B, 데이터), EP2 IN 인터럽트(8B, 사용 안 함)
 * USB 클럭: PSI(144 MHz) / 3 = 48 MHz
 */
#include "usb_cdc.h"
#include "main.h"
#include "stm32c5xx_hal_pcd.h"
#include "stm32c5xx_ll_bus.h"
#include "stm32c5xx_ll_rcc.h"
#include <string.h>

#define EP0_MPS     64U
#define DATA_MPS    64U
#define USB_VID     0x0483U     /* STMicroelectronics */
#define USB_PID     0x5740U     /* ST Virtual COM Port */

static hal_pcd_handle_t hpcd;

/* ---------------- 디스크립터 ---------------- */
static const uint8_t dev_desc[18] = {
    18, 0x01, 0x00, 0x02,           /* bcdUSB 2.00 */
    0x02, 0x00, 0x00,               /* class CDC */
    EP0_MPS,
    USB_VID & 0xFF, USB_VID >> 8, USB_PID & 0xFF, USB_PID >> 8,
    0x00, 0x01,                     /* bcdDevice 1.00 */
    1, 2, 3,                        /* 문자열 인덱스 */
    1                               /* 설정 개수 */
};

static const uint8_t cfg_desc[67] = {
    9, 0x02, 67, 0, 2, 1, 0, 0x80, 50,          /* 설정: 인터페이스 2개, 100 mA */
    /* 인터페이스 0: CDC 통신 */
    9, 0x04, 0, 0, 1, 0x02, 0x02, 0x01, 0,
    5, 0x24, 0x00, 0x10, 0x01,                  /* Header */
    5, 0x24, 0x01, 0x00, 0x01,                  /* Call management */
    4, 0x24, 0x02, 0x02,                        /* ACM */
    5, 0x24, 0x06, 0, 1,                        /* Union */
    7, 0x05, 0x82, 0x03, 8, 0, 16,              /* EP2 IN 인터럽트 */
    /* 인터페이스 1: CDC 데이터 */
    9, 0x04, 1, 0, 2, 0x0A, 0x00, 0x00, 0,
    7, 0x05, 0x01, 0x02, DATA_MPS, 0, 0,        /* EP1 OUT 벌크 */
    7, 0x05, 0x81, 0x02, DATA_MPS, 0, 0,        /* EP1 IN 벌크 */
};

static const char *const str_desc[] = { NULL, "WeAct", "Reaction Wheel Pendulum", "RWP0001" };

/* ---------------- EP0 제어 전송 상태 ---------------- */
typedef enum { EP0_IDLE, EP0_DATA_IN, EP0_DATA_OUT, EP0_STATUS_IN } ep0_state_t;
static ep0_state_t ep0_state;
static uint8_t  ep0_buf[128];
static const uint8_t *ep0_ptr;
static uint16_t ep0_rem;
static bool     ep0_zlp;
static uint8_t  line_coding[7] = { 0x00, 0xC2, 0x01, 0x00, 0, 0, 8 };   /* 115200 8N1 (의미 없음) */

/* ---------------- 송신 링버퍼 ---------------- */
#define TX_RING 4096U
static uint8_t  tx_ring[TX_RING];
static volatile uint32_t tx_head, tx_tail;
static uint8_t  tx_pkt[DATA_MPS];
static uint8_t  rx_pkt[DATA_MPS];
#define RX_RING 256U
static uint8_t  rx_ring[RX_RING];
static volatile uint32_t rx_head, rx_tail;
static volatile bool tx_busy, configured, dtr;

static void ep0_send_chunk(void)
{
    uint16_t n = ep0_rem > EP0_MPS ? EP0_MPS : ep0_rem;
    HAL_PCD_SetEndpointTransmit(&hpcd, 0x80, (uint8_t *)ep0_ptr, n);
    ep0_ptr += n;
    ep0_rem -= n;
}

static void ep0_send(const uint8_t *data, uint16_t len, uint16_t w_length)
{
    if (len > w_length) len = w_length;
    ep0_ptr   = data;
    ep0_rem   = len;
    ep0_zlp   = (len < w_length) && (len % EP0_MPS == 0U) && (len > 0U);
    ep0_state = EP0_DATA_IN;
    ep0_send_chunk();
}

static void ep0_status_in(void)
{
    ep0_state = EP0_STATUS_IN;
    HAL_PCD_SetEndpointTransmit(&hpcd, 0x80, NULL, 0);
}

static void ep0_stall(void)
{
    HAL_PCD_SetEndpointStall(&hpcd, 0x80);
    HAL_PCD_SetEndpointStall(&hpcd, 0x00);
    ep0_state = EP0_IDLE;
}

static uint16_t make_string(uint8_t idx)
{
    if (idx == 0U) {                                    /* 언어 ID: 영어(미국) */
        ep0_buf[0] = 4; ep0_buf[1] = 0x03; ep0_buf[2] = 0x09; ep0_buf[3] = 0x04;
        return 4;
    }
    if (idx >= sizeof str_desc / sizeof str_desc[0]) return 0;
    const char *s = str_desc[idx];
    uint16_t n = 2;
    while (*s != '\0' && n + 2U <= sizeof ep0_buf) { ep0_buf[n++] = (uint8_t)*s++; ep0_buf[n++] = 0; }
    ep0_buf[0] = (uint8_t)n;
    ep0_buf[1] = 0x03;
    return n;
}

static void start_tx(void)              /* tx_busy 가 false 일 때만 부름 */
{
    uint32_t head = tx_head, tail = tx_tail;
    if (!configured || head == tail) return;
    uint32_t n = 0;
    while (tail != head && n < DATA_MPS - 1U) {         /* 63B 이하: 짧은 패킷이라 PC 가 바로 받음 */
        tx_pkt[n++] = tx_ring[tail];
        tail = (tail + 1U) % TX_RING;
    }
    tx_tail = tail;
    tx_busy = true;
    HAL_PCD_SetEndpointTransmit(&hpcd, 0x81, tx_pkt, n);
}

/* ---------------- HAL PCD 콜백 ---------------- */
void HAL_PCD_ResetCallback(hal_pcd_handle_t *h)
{
    (void)h;
    configured = false;
    dtr        = false;
    tx_busy    = false;
    ep0_state  = EP0_IDLE;
    HAL_PCD_OpenEndpoint(&hpcd, 0x00, EP0_MPS, HAL_PCD_EP_TYPE_CTRL);
    HAL_PCD_OpenEndpoint(&hpcd, 0x80, EP0_MPS, HAL_PCD_EP_TYPE_CTRL);
}

void HAL_PCD_SetupStageCallback(hal_pcd_handle_t *h)
{
    (void)h;
    const uint8_t *s = (const uint8_t *)hpcd.setup;
    uint8_t  bm_req   = s[0];
    uint8_t  b_req    = s[1];
    uint16_t w_value  = (uint16_t)(s[2] | (s[3] << 8));
    uint16_t w_length = (uint16_t)(s[6] | (s[7] << 8));

    if ((bm_req & 0x60U) == 0x00U) {                    /* 표준 요청 */
        switch (b_req) {
        case 0x06: {                                    /* GET_DESCRIPTOR */
            uint8_t type = (uint8_t)(w_value >> 8);
            if (type == 1)      ep0_send(dev_desc, sizeof dev_desc, w_length);
            else if (type == 2) ep0_send(cfg_desc, sizeof cfg_desc, w_length);
            else if (type == 3) {
                uint16_t n = make_string((uint8_t)w_value);
                if (n) ep0_send(ep0_buf, n, w_length); else ep0_stall();
            } else ep0_stall();                         /* 퀄리파이어 등: 풀스피드 전용이라 없음 */
            return;
        }
        case 0x05:                                      /* SET_ADDRESS: 상태 단계 후 적용 */
            HAL_PCD_SetDeviceAddress(&hpcd, (uint8_t)(w_value & 0x7FU));
            ep0_status_in();
            return;
        case 0x09:                                      /* SET_CONFIGURATION */
            if ((w_value & 0xFFU) == 1U) {
                HAL_PCD_OpenEndpoint(&hpcd, 0x81, DATA_MPS, HAL_PCD_EP_TYPE_BULK);
                HAL_PCD_OpenEndpoint(&hpcd, 0x01, DATA_MPS, HAL_PCD_EP_TYPE_BULK);
                HAL_PCD_OpenEndpoint(&hpcd, 0x82, 8, HAL_PCD_EP_TYPE_INTR);
                HAL_PCD_SetEndpointReceive(&hpcd, 0x01, rx_pkt, DATA_MPS);
                configured = true;
                tx_busy = false;
            } else {
                configured = false;
            }
            ep0_status_in();
            return;
        case 0x08:                                      /* GET_CONFIGURATION */
            ep0_buf[0] = configured ? 1U : 0U;
            ep0_send(ep0_buf, 1, w_length);
            return;
        case 0x00:                                      /* GET_STATUS */
            ep0_buf[0] = 0; ep0_buf[1] = 0;
            ep0_send(ep0_buf, 2, w_length);
            return;
        case 0x0A:                                      /* GET_INTERFACE */
            ep0_buf[0] = 0;
            ep0_send(ep0_buf, 1, w_length);
            return;
        case 0x01:                                      /* CLEAR_FEATURE */
        case 0x03:                                      /* SET_FEATURE */
        case 0x0B:                                      /* SET_INTERFACE */
            ep0_status_in();
            return;
        default:
            ep0_stall();
            return;
        }
    }

    if ((bm_req & 0x60U) == 0x20U) {                    /* CDC 클래스 요청 */
        switch (b_req) {
        case 0x20:                                      /* SET_LINE_CODING: 7바이트 받기 */
            ep0_state = EP0_DATA_OUT;
            HAL_PCD_SetEndpointReceive(&hpcd, 0x00, ep0_buf, 7);
            return;
        case 0x21:                                      /* GET_LINE_CODING */
            ep0_send(line_coding, sizeof line_coding, w_length);
            return;
        case 0x22:                                      /* SET_CONTROL_LINE_STATE (DTR) */
            dtr = (w_value & 0x01U) != 0U;
            ep0_status_in();
            return;
        case 0x23:                                      /* SEND_BREAK */
            ep0_status_in();
            return;
        default:
            break;
        }
    }
    ep0_stall();
}

void HAL_PCD_DataInStageCallback(hal_pcd_handle_t *h, uint8_t ep_num)
{
    (void)h;
    if (ep_num == 0U) {
        if (ep0_state != EP0_DATA_IN) { ep0_state = EP0_IDLE; return; }
        if (ep0_rem > 0U) { ep0_send_chunk(); return; }
        if (ep0_zlp)      { ep0_zlp = false; HAL_PCD_SetEndpointTransmit(&hpcd, 0x80, NULL, 0); return; }
        ep0_state = EP0_IDLE;
        HAL_PCD_SetEndpointReceive(&hpcd, 0x00, NULL, 0);   /* 상태 단계(호스트의 빈 OUT) 받기 */
    } else if (ep_num == 1U) {
        tx_busy = false;
        start_tx();
    }
}

void HAL_PCD_DataOutStageCallback(hal_pcd_handle_t *h, uint8_t ep_num)
{
    (void)h;
    if (ep_num == 0U) {
        if (ep0_state == EP0_DATA_OUT) {
            memcpy(line_coding, ep0_buf, sizeof line_coding);
            ep0_status_in();
        }
    } else if (ep_num == 1U) {
        /* PC → 보드 데이터: 링버퍼에 넣고 다음 패킷 받을 준비 */
        uint32_t n = hpcd.out_ep[1].xfer_count;
        uint32_t h = rx_head;
        for (uint32_t i = 0; i < n && i < DATA_MPS; i++) {
            uint32_t next = (h + 1U) % RX_RING;
            if (next == rx_tail) break;
            rx_ring[h] = rx_pkt[i];
            h = next;
        }
        __DMB();
        rx_head = h;
        HAL_PCD_SetEndpointReceive(&hpcd, 0x01, rx_pkt, DATA_MPS);
    }
}

void USB_DRD_FS_IRQHandler(void);
void USB_DRD_FS_IRQHandler(void)
{
    HAL_PCD_IRQHandler(&hpcd);
}

/* ---------------- 공개 함수 ---------------- */
void usb_cdc_init(void)
{
    /* 48 MHz USB 클럭 = PSI 144 MHz / 3 */
    LL_RCC_PSIDIV3_Enable();
    while (LL_RCC_PSIDIV3_IsReady() == 0U) { }
    LL_RCC_SetCK48ClockSource(LL_RCC_CK48_CLKSOURCE_PSIDIV3);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USB);

    hal_pcd_config_t cfg = {0};
    cfg.pcd_speed     = HAL_PCD_SPEED_FS;
    cfg.phy_interface = HAL_PCD_PHY_EMBEDDED_FS;
    HAL_PCD_Init(&hpcd, HAL_PCD_DRD_FS);
    HAL_PCD_SetConfig(&hpcd, &cfg);

    /* 패킷 메모리(PMA) 배치: 앞 64B 는 버퍼 디스크립터 테이블 */
    HAL_PCD_PMAConfig(&hpcd, 0x00, HAL_PCD_SNG_BUF, 0x040);
    HAL_PCD_PMAConfig(&hpcd, 0x80, HAL_PCD_SNG_BUF, 0x080);
    HAL_PCD_PMAConfig(&hpcd, 0x01, HAL_PCD_SNG_BUF, 0x0C0);
    HAL_PCD_PMAConfig(&hpcd, 0x81, HAL_PCD_SNG_BUF, 0x100);
    HAL_PCD_PMAConfig(&hpcd, 0x82, HAL_PCD_SNG_BUF, 0x140);

    NVIC_SetPriority(USB_DRD_FS_IRQn, 6);               /* 제어 루프(TIM6=2)보다 낮게 */
    NVIC_EnableIRQ(USB_DRD_FS_IRQn);
    HAL_PCD_Start(&hpcd);                               /* D+ 풀업 → PC 가 장치 인식 */
}

static uint32_t tx_free(void)
{
    return (tx_tail + TX_RING - tx_head - 1U) % TX_RING;
}

bool usb_cdc_write(const uint8_t *data, uint32_t len)
{
    if (!configured || !dtr) return false;              /* PC 에서 포트를 안 열었으면 버림 */
    if (len == 0U) return true;
    if (len > TX_RING - 1U) return false;

    /* PC 가 가져갈 때까지 잠깐 기다림. 한 번 시간 초과가 나면 (케이블만 뽑힌 경우 등)
     * 자리가 다시 날 때까지는 기다리지 않고 버린다 → 메인 루프와 버튼이 느려지지 않음 */
    static bool stalled;
    uint32_t t0 = HAL_GetTick();
    while (tx_free() < len) {
        if (!configured || !dtr) return false;
        if (stalled || HAL_GetTick() - t0 > 50U) {
            stalled = true;
            return false;
        }
    }
    stalled = false;
    /* 데이터를 먼저 다 쓰고, 메모리 장벽 뒤에 head 를 한 번에 옮긴다.
     * (순서가 바뀌면 USB 인터럽트가 아직 안 쓴 칸의 옛 글자를 보낼 수 있음) */
    uint32_t h = tx_head;
    for (uint32_t i = 0; i < len; i++) {
        tx_ring[h] = data[i];
        h = (h + 1U) % TX_RING;
    }
    __DMB();
    tx_head = h;
    NVIC_DisableIRQ(USB_DRD_FS_IRQn);
    if (!tx_busy) start_tx();
    NVIC_EnableIRQ(USB_DRD_FS_IRQn);
    return true;
}

bool usb_cdc_read(uint8_t *c)
{
    if (rx_tail == rx_head) return false;
    __DMB();
    *c = rx_ring[rx_tail];
    rx_tail = (rx_tail + 1U) % RX_RING;
    return true;
}

bool usb_cdc_connected(void)
{
    return configured && dtr;
}
