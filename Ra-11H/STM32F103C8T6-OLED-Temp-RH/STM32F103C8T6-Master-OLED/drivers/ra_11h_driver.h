/*
 * Ra-11H (LoRa) - 安信可
 * 芯片: LR1121 | 接口: SPI | 频段/速率: 860-930MHz / 2400-2500MHz
 */
#ifndef BSP_DRIVER_RA_11H_H
#define BSP_DRIVER_RA_11H_H

#include "bsp_hal.h"
#include <stdio.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

/* Ra-11H: LR1121 SPI 命令驱动（LR1121 双频 Sub-GHz + 2.4GHz） */
typedef void (*TileMCU_Ra_11H_Callback)(void);
static const char *TileMCU_Ra_11H_g_spi = "SPI1";
static const char *TileMCU_Ra_11H_g_cs = "PA4";
static const char *TileMCU_Ra_11H_g_irq = "PB0";
static const char *TileMCU_Ra_11H_g_rst = "PB1";
static const char *TileMCU_Ra_11H_g_busy = "-";
static int TileMCU_Ra_11H_g_rx_wait = 1000;
static TileMCU_Ra_11H_Callback TileMCU_Ra_11H_g_on_receive = NULL;
static TileMCU_Ra_11H_Callback TileMCU_Ra_11H_g_on_event = NULL;
static int TileMCU_Ra_11H_g_event = 0;

static void TileMCU_Ra_11H_WaitBusy(void)
{
    unsigned guard = 0;
    if (!TileMCU_Ra_11H_g_busy || TileMCU_Ra_11H_g_busy[0] == 0 || strcmp(TileMCU_Ra_11H_g_busy, "-") == 0) {
        /* BUSY 引脚未接时用保守延时等待芯片完成当前命令，避免连续 SPI 命令被忽略 */
        bsp_delay_ms(1);
        return;
    }
    while (bsp_gpio_read(TileMCU_Ra_11H_g_busy) && guard++ < 2000U) bsp_delay_ms(1);
}

static void TileMCU_Ra_11H_Cs(int level)
{
    if (level == 0) TileMCU_Ra_11H_WaitBusy();
    bsp_gpio_write(TileMCU_Ra_11H_g_cs, level);
}

static uint8_t TileMCU_Ra_11H_SpiXfer(uint8_t v)
{
    return bsp_spi_transfer(TileMCU_Ra_11H_g_spi, v);
}

static void TileMCU_Ra_11H_Init(const char *spi, const char *cs, const char *irq, const char *rst, const char *busy)
{
    if (spi && spi[0]) TileMCU_Ra_11H_g_spi = spi;
    if (cs && cs[0]) TileMCU_Ra_11H_g_cs = cs;
    if (irq && irq[0]) TileMCU_Ra_11H_g_irq = irq;
    if (rst && rst[0]) TileMCU_Ra_11H_g_rst = rst;
    if (busy && busy[0]) TileMCU_Ra_11H_g_busy = busy;
    bsp_gpio_init(TileMCU_Ra_11H_g_cs, BSP_GPIO_OUT_PP);
    bsp_gpio_write(TileMCU_Ra_11H_g_cs, 1);
    bsp_gpio_init(TileMCU_Ra_11H_g_irq, BSP_GPIO_IN_PULLDOWN);
    if (TileMCU_Ra_11H_g_busy[0] && strcmp(TileMCU_Ra_11H_g_busy, "-") != 0) bsp_gpio_init(TileMCU_Ra_11H_g_busy, BSP_GPIO_IN_PULLUP);
    if (TileMCU_Ra_11H_g_rst[0] && strcmp(TileMCU_Ra_11H_g_rst, "-") != 0) {
        bsp_gpio_init(TileMCU_Ra_11H_g_rst, BSP_GPIO_OUT_PP);
        bsp_gpio_write(TileMCU_Ra_11H_g_rst, 0);
        bsp_delay_ms(10);
        bsp_gpio_write(TileMCU_Ra_11H_g_rst, 1);
        bsp_delay_ms(20);
    }
    TileMCU_Ra_11H_WaitBusy();
}

#ifndef BSP_LORA_RX_GRACE_MS_DEFAULT
#define BSP_LORA_RX_GRACE_MS_DEFAULT 500
#endif
static int TileMCU_Ra_11H_g_rx_grace = BSP_LORA_RX_GRACE_MS_DEFAULT;
static int TileMCU_Ra_11H_g_rx_continuous = 0;
static inline void TileMCU_Ra_11H_LoraSetRxGraceMs(int grace_ms)
{
    if (grace_ms < 0) grace_ms = 0;
    if (grace_ms > 10000) grace_ms = 10000;
    TileMCU_Ra_11H_g_rx_grace = grace_ms;
}
static inline void TileMCU_Ra_11H_LoraSetRxWaitMs(int wait_ms)
{
    if (wait_ms < 0) wait_ms = 0;
    if (wait_ms > 600000) wait_ms = 600000;
    TileMCU_Ra_11H_g_rx_wait = wait_ms; /* 0 = 持续阻塞等待（由接收模式/硬件超时结束） */
}
static uint8_t TileMCU_Ra_11H_g_sync = 0x12;
static float TileMCU_Ra_11H_g_freq = 470.5f;
static int TileMCU_Ra_11H_g_bw = 125, TileMCU_Ra_11H_g_sf = 9, TileMCU_Ra_11H_g_cr = 1, TileMCU_Ra_11H_g_power = 22;
static int TileMCU_Ra_11H_g_preamble = 8;
static int TileMCU_Ra_11H_g_crc = 1;
static int TileMCU_Ra_11H_g_rssi = -120, TileMCU_Ra_11H_g_snr = 0;
static int TileMCU_Ra_11H_g_sleep = 0;
static int TileMCU_Ra_11H_g_configured = 0;

static void TileMCU_Ra_11H_LoRaWake(void);

/* LR1121（LR11xx）2 字节 SPI 命令帧：NSS 拉低后连续发送 opcode(2B)+参数 */
static void TileMCU_Ra_11H_SpiCmd(uint16_t op, const uint8_t *data, int n)
{
    int i;
    TileMCU_Ra_11H_Cs(0);
    TileMCU_Ra_11H_SpiXfer((uint8_t)(op >> 8));
    TileMCU_Ra_11H_SpiXfer((uint8_t)(op & 0xFF));
    for (i = 0; i < n; ++i) TileMCU_Ra_11H_SpiXfer(data ? data[i] : 0);
    TileMCU_Ra_11H_Cs(1);
}

/* LR11xx 读命令：第一帧发 opcode+参数，第二帧先 dummy 再读数据 */
static void TileMCU_Ra_11H_SpiReadCmd(uint16_t op, const uint8_t *data, int dn, uint8_t *out, int n)
{
    int i;
    TileMCU_Ra_11H_Cs(0);
    TileMCU_Ra_11H_SpiXfer((uint8_t)(op >> 8));
    TileMCU_Ra_11H_SpiXfer((uint8_t)(op & 0xFF));
    for (i = 0; i < dn; ++i) TileMCU_Ra_11H_SpiXfer(data ? data[i] : 0);
    TileMCU_Ra_11H_Cs(1);
    TileMCU_Ra_11H_WaitBusy();
    TileMCU_Ra_11H_Cs(0);
    (void)TileMCU_Ra_11H_SpiXfer(0x00); /* LR11xx 读数据前固定 1 个 dummy 字节 */
    for (i = 0; i < n; ++i) out[i] = TileMCU_Ra_11H_SpiXfer(0x00);
    TileMCU_Ra_11H_Cs(1);
}

/* GET_STATUS 直接读 6 字节：stat1, stat2, irq(4B 大端) */
static uint32_t TileMCU_Ra_11H_IrqStatus(void)
{
    uint8_t b[6];
    int i;
    TileMCU_Ra_11H_Cs(0);
    for (i = 0; i < 6; ++i) b[i] = TileMCU_Ra_11H_SpiXfer(0x00);
    TileMCU_Ra_11H_Cs(1);
    return ((uint32_t)b[2] << 24) | ((uint32_t)b[3] << 16) | ((uint32_t)b[4] << 8) | (uint32_t)b[5];
}

static void TileMCU_Ra_11H_ClearIrq(void)
{
    uint8_t m[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    TileMCU_Ra_11H_SpiCmd(0x0114, m, 4);
}

static void TileMCU_Ra_11H_SetStandby(void)
{
    uint8_t p = 0x00; /* STDBY_RC */
    TileMCU_Ra_11H_SpiCmd(0x011C, &p, 1);
}

static int TileMCU_Ra_11H_BwCode(int bw_khz)
{
    if (bw_khz <= 10) return 0x08;
    if (bw_khz <= 15) return 0x01;
    if (bw_khz <= 20) return 0x09;
    if (bw_khz <= 31) return 0x02;
    if (bw_khz <= 41) return 0x0A;
    if (bw_khz <= 62) return 0x03;
    if (bw_khz <= 125) return 0x04;
    if (bw_khz <= 203) return 0x0D;
    if (bw_khz <= 250) return 0x05;
    if (bw_khz <= 406) return 0x0E;
    if (bw_khz <= 500) return 0x06;
    return 0x0F; /* 812.5kHz */
}

static void TileMCU_Ra_11H_SetPacketParams(int payload_len)
{
    uint8_t pkt[6];
    int pre = TileMCU_Ra_11H_g_preamble;
    if (pre < 1 || pre > 65535) pre = 8;
    pkt[0] = (uint8_t)(pre >> 8);
    pkt[1] = (uint8_t)(pre & 0xFF);
    pkt[2] = 0x00; /* 显式变长包头 */
    pkt[3] = (uint8_t)(payload_len < 0 ? 0 : (payload_len > 255 ? 255 : payload_len));
    pkt[4] = TileMCU_Ra_11H_g_crc ? 0x01 : 0x00;
    pkt[5] = 0x00; /* IQ 正常 */
    TileMCU_Ra_11H_SpiCmd(0x0210, pkt, 6);
}

static void TileMCU_Ra_11H_InitProbe(void)
{
    uint8_t regmode = 0x01; /* USE_DCDC */
    uint8_t rfsw[8] = {0x0F, 0x00, 0x01, 0x03, 0x02, 0x00, 0x04, 0x08};
    uint8_t irq[8] = {0x03, 0xC0, 0x0F, 0xFC, 0x00, 0x00, 0x00, 0x00}; /* TX/RX/TIMEOUT/CAD/ERROR 路由到 DIO1 */
    uint8_t lora = 0x02;
    bsp_delay_ms(200); /* LR1121 复位后等待内部固件就绪 */
    TileMCU_Ra_11H_SetStandby();
    TileMCU_Ra_11H_SpiCmd(0x0110, &regmode, 1); /* SET_REG_MODE: DCDC */
    TileMCU_Ra_11H_SpiCmd(0x0112, rfsw, 8);     /* SET_DIO_AS_RF_SWITCH: 官方 EVK 天线开关映射 */
    TileMCU_Ra_11H_SpiCmd(0x0113, irq, 8);      /* SET_DIOIRQPARAMS: DIO1 输出 IRQ */
    TileMCU_Ra_11H_ClearIrq();
    TileMCU_Ra_11H_SpiCmd(0x020E, &lora, 1); /* SET_PKT_TYPE: LoRa */
    bsp_trace("Ra-11H SPI LR1121 probe");
}

static void TileMCU_Ra_11H_ApplyConfig(void)
{
    uint32_t hz = (uint32_t)((double)TileMCU_Ra_11H_g_freq * 1000000.0 + 0.5);
    uint32_t f4lo = hz / 4000000UL;
    uint32_t f4hi = (hz + 3999999UL) / 4000000UL;
    uint8_t cal[2];
    uint8_t rf[4] = {(uint8_t)(hz >> 24), (uint8_t)(hz >> 16), (uint8_t)(hz >> 8), (uint8_t)hz};
    uint8_t mod[4];
    uint8_t pa[4];
    uint8_t txp[2];
    uint8_t lora = 0x02;
    uint8_t fb = 0x01; /* RX/TX 完成回 STDBY_RC */
    uint8_t rfsw[8] = {0x0F, 0x00, 0x01, 0x03, 0x02, 0x00, 0x04, 0x08};
    uint8_t irqcfg[8] = {0x03, 0xC0, 0x0F, 0xFC, 0x00, 0x00, 0x00, 0x00};
    uint8_t sync = TileMCU_Ra_11H_g_sync;
    int sf = TileMCU_Ra_11H_g_sf;
    int power = TileMCU_Ra_11H_g_power;
    int max_power = 22;
    int pa_sel = 0x01; /* HP: Sub-GHz；HF: 2.4GHz */
    if (sf < 5) sf = 5;
    if (sf > 12) sf = 12;
    if (hz >= 1600000000UL) { pa_sel = 0x02; max_power = 13; }
    if (power > max_power) power = max_power;
    if (power < -17) power = -17;

    TileMCU_Ra_11H_SetStandby();
    TileMCU_Ra_11H_SpiCmd(0x020E, &lora, 1); /* LoRa */
    TileMCU_Ra_11H_SpiCmd(0x0112, rfsw, 8); /* 睡眠唤醒后恢复天线开关与 DIO1 IRQ 路由 */
    TileMCU_Ra_11H_SpiCmd(0x0113, irqcfg, 8);
    cal[0] = (uint8_t)(f4lo > 255 ? 255 : f4lo);
    cal[1] = (uint8_t)(f4hi > 255 ? 255 : f4hi);
    TileMCU_Ra_11H_SpiCmd(0x0111, cal, 2); /* CALIBRATE_IMAGE */
    TileMCU_Ra_11H_SpiCmd(0x020B, rf, 4);  /* SET_RF_FREQUENCY: Hz 大端 */
    pa[0] = (uint8_t)pa_sel;
    pa[1] = 0x00; /* VREG */
    pa[2] = 0x04; /* duty cycle */
    pa[3] = 0x07; /* HPA slices */
    TileMCU_Ra_11H_SpiCmd(0x0215, pa, 4);
    txp[0] = (uint8_t)(int8_t)power;
    txp[1] = 0x02; /* ramp */
    TileMCU_Ra_11H_SpiCmd(0x0211, txp, 2);
    mod[0] = (uint8_t)sf;
    mod[1] = (uint8_t)TileMCU_Ra_11H_BwCode(TileMCU_Ra_11H_g_bw);
    mod[2] = (uint8_t)(TileMCU_Ra_11H_g_cr & 0x07);
    mod[3] = (sf >= 11 && TileMCU_Ra_11H_g_bw <= 125) ? 0x01 : 0x00; /* LDRO */
    TileMCU_Ra_11H_SpiCmd(0x020F, mod, 4);
    TileMCU_Ra_11H_SpiCmd(0x022B, &sync, 1); /* SET_LORA_SYNC_WORD */
    TileMCU_Ra_11H_SetPacketParams(255);
    TileMCU_Ra_11H_SpiCmd(0x0213, &fb, 1); /* RX/TX 完成回 STDBY_RC */
    TileMCU_Ra_11H_ClearIrq();
    TileMCU_Ra_11H_g_rx_continuous = 0;
    TileMCU_Ra_11H_g_configured = 1;
}

static void TileMCU_Ra_11H_LoraConfig(float freq_mhz, int bw_khz, int sf, int cr, int power_dbm, int sync_word, int crc_on, int preamble)
{
    TileMCU_Ra_11H_InitProbe();
    TileMCU_Ra_11H_g_freq = freq_mhz;
    TileMCU_Ra_11H_g_bw = bw_khz;
    TileMCU_Ra_11H_g_sf = sf;
    TileMCU_Ra_11H_g_cr = cr;
    TileMCU_Ra_11H_g_power = power_dbm;
    TileMCU_Ra_11H_g_sync = (uint8_t)sync_word;
    TileMCU_Ra_11H_g_crc = crc_on ? 1 : 0;
    TileMCU_Ra_11H_g_preamble = (preamble > 0 && preamble <= 65535) ? preamble : 8;
    TileMCU_Ra_11H_ApplyConfig();
}

static void TileMCU_Ra_11H_LoraStartReceive(int timeout_ms)
{
    uint32_t ticks;
    uint8_t rx[3];
    if (TileMCU_Ra_11H_g_sleep) TileMCU_Ra_11H_LoRaWake();
    if (timeout_ms <= 0 && TileMCU_Ra_11H_g_rx_continuous) {
        /* 已处于持续接收：直接复用，禁止 SetStandby 踢出 RX 制造收包盲区 */
        return;
    }
    TileMCU_Ra_11H_SetStandby();
    TileMCU_Ra_11H_SetPacketParams(255); /* 接收前恢复最大负载长度 */
    TileMCU_Ra_11H_ClearIrq();
    TileMCU_Ra_11H_g_rx_wait = (timeout_ms > 0) ? timeout_ms : 0; /* 0=持续阻塞等待，直到 RX_DONE 或硬件超时 */
    TileMCU_Ra_11H_g_rx_continuous = (timeout_ms <= 0) ? 1 : 0;
    if (timeout_ms > 0) {
        ticks = (uint32_t)timeout_ms * 32768UL / 1000UL;
        if (ticks > 0xFFFFFEUL) ticks = 0xFFFFFEUL;
    } else {
        ticks = 0xFFFFFFUL; /* 连续接收 */
    }
    rx[0] = (uint8_t)(ticks >> 16);
    rx[1] = (uint8_t)(ticks >> 8);
    rx[2] = (uint8_t)ticks;
    TileMCU_Ra_11H_SpiCmd(0x0209, rx, 3); /* SET_RX */
}

static void TileMCU_Ra_11H_LoRaSleep(int sleep)
{
    TileMCU_Ra_11H_g_rx_continuous = 0;
    if (sleep) {
        uint8_t p[5] = {0x01, 0x00, 0x00, 0x00, 0x00}; /* warm start，无 RTC 定时 */
        TileMCU_Ra_11H_SpiCmd(0x011B, p, 5); /* SET_SLEEP */
        TileMCU_Ra_11H_g_sleep = 1;
        bsp_delay_ms(1);
    } else {
        TileMCU_Ra_11H_SetStandby();
        TileMCU_Ra_11H_g_sleep = 0;
    }
}

static void TileMCU_Ra_11H_LoRaDeepSleep(int duration_ms)
{
    uint8_t p[5] = {0x00, 0x00, 0x00, 0x00, 0x00}; /* cold sleep */
    TileMCU_Ra_11H_g_rx_continuous = 0;
    TileMCU_Ra_11H_SpiCmd(0x011B, p, 5);
    TileMCU_Ra_11H_g_sleep = 1;
    if (duration_ms > 0) bsp_delay_ms((unsigned)duration_ms);
}

static void TileMCU_Ra_11H_LoRaWake(void)
{
    if (TileMCU_Ra_11H_g_sleep) {
        /* LR11xx 睡眠时 BUSY 保持高电平，NSS 拉低再拉高唤醒芯片 */
        bsp_gpio_write(TileMCU_Ra_11H_g_cs, 0);
        bsp_delay_ms(1);
        bsp_gpio_write(TileMCU_Ra_11H_g_cs, 1);
        bsp_delay_ms(5);
        TileMCU_Ra_11H_g_sleep = 0;
    }
    TileMCU_Ra_11H_ApplyConfig();
}

static int TileMCU_Ra_11H_LoRaCAD(int timeout_ms)
{
    uint8_t cad[7] = {0x02, 0x32, 0x0A, 0x00, 0x00, 0x00, 0x00};
    uint32_t irq = 0;
    int waited = 0;
    if (timeout_ms <= 0) timeout_ms = 20;
    if (TileMCU_Ra_11H_g_sleep) TileMCU_Ra_11H_LoRaWake();
    TileMCU_Ra_11H_g_rx_continuous = 0;
    TileMCU_Ra_11H_SetStandby();
    TileMCU_Ra_11H_ClearIrq();
    TileMCU_Ra_11H_SpiCmd(0x020D, cad, 7); /* SET_CAD_PARAMS */
    TileMCU_Ra_11H_SpiCmd(0x0218, NULL, 0); /* SET_CAD */
    while (waited < timeout_ms) {
        irq = TileMCU_Ra_11H_IrqStatus();
        if (irq & (1UL << 8)) { /* CAD_DONE */
            int detected = (irq & (1UL << 9)) ? 1 : 0; /* CAD_DETECTED */
            TileMCU_Ra_11H_ClearIrq();
            TileMCU_Ra_11H_SetStandby();
            return detected;
        }
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_11H_ClearIrq();
    TileMCU_Ra_11H_SetStandby();
    return 0;
}

static void TileMCU_Ra_11H_LoRaReadSignal(int *rssi_dbm, int *snr_db)
{
    uint8_t st[3] = {0, 0, 0};
    TileMCU_Ra_11H_SpiReadCmd(0x0204, NULL, 0, st, 3);
    TileMCU_Ra_11H_g_rssi = -((int)(int8_t)(st[0] >> 1));
    TileMCU_Ra_11H_g_snr = (((int)(int8_t)st[1]) + 2) >> 2;
    if (rssi_dbm) *rssi_dbm = TileMCU_Ra_11H_g_rssi;
    if (snr_db) *snr_db = TileMCU_Ra_11H_g_snr;
}

static void TileMCU_Ra_11H_Send(const uint8_t *data, int len)
{
    uint8_t tx[3] = {0x00, 0x00, 0x00};
    uint8_t wr[2] = {0x01, 0x09};
    uint32_t irq = 0;
    int i, waited = 0;
    if (!data || len <= 0) return;
    if (len > 255) len = 255;
    TileMCU_Ra_11H_g_rx_continuous = 0;
    if (TileMCU_Ra_11H_g_sleep) TileMCU_Ra_11H_LoRaWake();
    TileMCU_Ra_11H_SetStandby();
    TileMCU_Ra_11H_SetPacketParams(len);
    TileMCU_Ra_11H_ClearIrq();
    /* WRITE_BUFFER8：opcode 后直接跟数据，避免在栈上再开大数组 */
    TileMCU_Ra_11H_Cs(0);
    for (i = 0; i < 2; ++i) TileMCU_Ra_11H_SpiXfer(wr[i]);
    for (i = 0; i < len; ++i) TileMCU_Ra_11H_SpiXfer(data[i]);
    TileMCU_Ra_11H_Cs(1);
    TileMCU_Ra_11H_SpiCmd(0x020A, tx, 3); /* SET_TX，超时 0 */
    while (waited < 2000) {
        irq = TileMCU_Ra_11H_IrqStatus();
        if (irq & (1UL << 2)) break; /* TX_DONE */
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_11H_ClearIrq();
    TileMCU_Ra_11H_SetStandby();
}

static void TileMCU_Ra_11H_SendText(const char *text)
{
    if (text) TileMCU_Ra_11H_Send((const uint8_t *)text, (int)strlen(text));
}

static int TileMCU_Ra_11H_Receive(uint8_t *buf, int max_len)
{
    uint32_t irq = 0;
    uint32_t term;
    uint32_t active = (1UL << 4) | (1UL << 5); /* PREAMBLE_DETECTED / HEADER_VALID */
    uint8_t st[2] = {0, 0};
    uint8_t rd[2];
    int len = 0, waited = 0, grace = 0;
    if (!buf || max_len <= 0) return 0;
    term = (1UL << 3) | (1UL << 10) | (1UL << 6) | (1UL << 7); /* RX_DONE / RX_TIMEOUT / HEADER_ERR / CRC_ERROR */
    irq = TileMCU_Ra_11H_IrqStatus();
    while (!(irq & term) && (TileMCU_Ra_11H_g_rx_wait == 0 || waited < TileMCU_Ra_11H_g_rx_wait)) {
        bsp_delay_ms(1);
        waited++;
        irq = TileMCU_Ra_11H_IrqStatus();
    }
    if (!(irq & (1UL << 3)) && !(irq & (1UL << 10)) && (irq & active)) {
        /* 软件等待到期但正在收包：额外宽限，避免把正在飞来的包掐断 */
        grace = TileMCU_Ra_11H_g_rx_grace;
        while (!(irq & term) && grace > 0) {
            bsp_delay_ms(1);
            grace--;
            irq = TileMCU_Ra_11H_IrqStatus();
        }
    }
    if (!(irq & (1UL << 3))) { /* 无 RX_DONE */
        if (irq & (term & ~(1UL << 3))) {
            TileMCU_Ra_11H_ClearIrq();
            TileMCU_Ra_11H_g_rx_continuous = 0; /* 硬件超时/错误已退出 RX，下次重新进入 */
        }
        return 0;
    }
    TileMCU_Ra_11H_SpiReadCmd(0x0203, NULL, 0, st, 2); /* GET_RXBUFFER_STATUS: len, start */
    len = st[0];
    if (len > max_len) len = max_len;
    if (len > 0) {
        rd[0] = st[1];
        rd[1] = (uint8_t)len;
        TileMCU_Ra_11H_SpiReadCmd(0x010A, rd, 2, buf, len); /* READ_BUFFER8 */
    }
    TileMCU_Ra_11H_LoRaReadSignal(NULL, NULL);
    TileMCU_Ra_11H_SpiCmd(0x010B, NULL, 0);
    TileMCU_Ra_11H_ClearIrq();
    if (TileMCU_Ra_11H_g_on_event) TileMCU_Ra_11H_g_on_event();
    if (TileMCU_Ra_11H_g_on_receive) TileMCU_Ra_11H_g_on_receive();
    if (irq & (1UL << 7)) return 0; /* CRC_ERROR */
    return len;
}

static void TileMCU_Ra_11H_IrqHandler(void)
{
    uint32_t irq = TileMCU_Ra_11H_IrqStatus();
    if (irq & (1UL << 3)) { int r = -120, s = 0; TileMCU_Ra_11H_LoRaReadSignal(&r, &s); }
    TileMCU_Ra_11H_ClearIrq();
    if (TileMCU_Ra_11H_g_on_event) TileMCU_Ra_11H_g_on_event();
    if ((irq & (1UL << 3)) && TileMCU_Ra_11H_g_on_receive) TileMCU_Ra_11H_g_on_receive();
}

static void TileMCU_Ra_11H_OnReceive(TileMCU_Ra_11H_Callback handler)
{
    TileMCU_Ra_11H_g_on_receive = handler;
    bsp_exti_attach(TileMCU_Ra_11H_g_irq, BSP_EDGE_RISING, TileMCU_Ra_11H_IrqHandler);
}

static void TileMCU_Ra_11H_OnEvent(int event, TileMCU_Ra_11H_Callback handler)
{
    TileMCU_Ra_11H_g_on_event = handler;
    TileMCU_Ra_11H_g_event = event;
    bsp_exti_attach(TileMCU_Ra_11H_g_irq, BSP_EDGE_RISING, TileMCU_Ra_11H_IrqHandler);
    (void)TileMCU_Ra_11H_g_event;
}

static void TileMCU_Ra_11H_Command(const char *cmd)
{
    if (cmd) TileMCU_Ra_11H_SendText(cmd);
}

/* ---- LoRaWAN 参数与收发（工程占位示例：把 EUI 平铺成裸 LoRa 帧，非真实 LoRaWAN MAC；生产请接协议栈或 AT 模组） ---- */
static char TileMCU_Ra_11H_g_region[8] = "CN470";
static int TileMCU_Ra_11H_g_activation = 1;
static char TileMCU_Ra_11H_g_dev_eui[17] = "0011223344556677";
static char TileMCU_Ra_11H_g_join_eui[17] = "70B3D57ED0000000";
static char TileMCU_Ra_11H_g_app_key[33] = "00000000000000000000000000000000";
static char TileMCU_Ra_11H_g_dev_addr[9] = "26011BDA";
static char TileMCU_Ra_11H_g_nwk_skey[33] = "";
static char TileMCU_Ra_11H_g_app_skey[33] = "";
static int TileMCU_Ra_11H_g_adr = 1;
static char TileMCU_Ra_11H_g_dr[16] = "ADAPTIVE";

static void TileMCU_Ra_11H_LoRaWANConfig(const char *region, int activation, const char *dev_eui, const char *join_eui, const char *app_key, const char *dev_addr, const char *nwk_skey, const char *app_skey, int adr_on, const char *data_rate)
{
    if (region) strncpy(TileMCU_Ra_11H_g_region, region, sizeof(TileMCU_Ra_11H_g_region)-1);
    TileMCU_Ra_11H_g_activation = activation;
    if (dev_eui) strncpy(TileMCU_Ra_11H_g_dev_eui, dev_eui, sizeof(TileMCU_Ra_11H_g_dev_eui)-1);
    if (join_eui) strncpy(TileMCU_Ra_11H_g_join_eui, join_eui, sizeof(TileMCU_Ra_11H_g_join_eui)-1);
    if (app_key) strncpy(TileMCU_Ra_11H_g_app_key, app_key, sizeof(TileMCU_Ra_11H_g_app_key)-1);
    if (dev_addr) strncpy(TileMCU_Ra_11H_g_dev_addr, dev_addr, sizeof(TileMCU_Ra_11H_g_dev_addr)-1);
    if (nwk_skey) strncpy(TileMCU_Ra_11H_g_nwk_skey, nwk_skey, sizeof(TileMCU_Ra_11H_g_nwk_skey)-1);
    if (app_skey) strncpy(TileMCU_Ra_11H_g_app_skey, app_skey, sizeof(TileMCU_Ra_11H_g_app_skey)-1);
    TileMCU_Ra_11H_g_adr = adr_on;
    if (data_rate) strncpy(TileMCU_Ra_11H_g_dr, data_rate, sizeof(TileMCU_Ra_11H_g_dr)-1);
    TileMCU_Ra_11H_LoraConfig((TileMCU_Ra_11H_g_region[0] == 'E') ? 868.0f : ((TileMCU_Ra_11H_g_region[0] == 'U') ? 915.0f : 470.3f), 125, 9, 1, 17, 0x34, 1, 8);
}

static int TileMCU_Ra_11H_LoRaWANJoin(int timeout_ms)
{
    static uint8_t frame[24];
    int i, len = 0;
    if (timeout_ms <= 0) timeout_ms = 10000;
    frame[len++] = 0x00;
    for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_11H_g_join_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
    for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_11H_g_dev_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
    frame[len++] = (uint8_t)(timeout_ms & 0xFF);
    frame[len++] = (uint8_t)((timeout_ms >> 8) & 0xFF);
    for (i = 0; i < 4; ++i) frame[len++] = 0x00;
    TileMCU_Ra_11H_Send(frame, len);
    TileMCU_Ra_11H_LoraStartReceive(timeout_ms);
    return 1;
}

static int TileMCU_Ra_11H_LoRaWANSendText(const char *text, int port, int confirmed)
{
    static uint8_t frame[256];
    int len = 0, n = text ? (int)strlen(text) : 0;
    if (n > 240) n = 240;
    frame[len++] = confirmed ? 0x80 : 0x40;
    frame[len++] = (uint8_t)(port & 0xFF);
    if (n > 0) memcpy(frame + len, text, (size_t)n);
    len += n;
    TileMCU_Ra_11H_Send(frame, len);
    TileMCU_Ra_11H_LoraStartReceive(3000);
    return 1;
}

static int TileMCU_Ra_11H_LoRaWANReceive(uint8_t *buf, int max_len)
{
    return TileMCU_Ra_11H_Receive(buf, max_len);
}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
#endif /* BSP_DRIVER_RA_11H_H */
