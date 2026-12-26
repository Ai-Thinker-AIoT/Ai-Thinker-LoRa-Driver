/*
 * Ra-20H (LoRa) - 安信可
 * 芯片: LR2021 | 接口: SPI | 频段/速率: 860-930MHz / 2400-2500MHz
 */
#ifndef BSP_DRIVER_RA_20H_H
#define BSP_DRIVER_RA_20H_H

#include "bsp_hal.h"
#include <stdio.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

/* Ra-20H: LR2021 SPI 命令驱动（LR2021 双频 Sub-GHz + 2.4GHz） */
typedef void (*TileMCU_Ra_20H_Callback)(void);
static const char *TileMCU_Ra_20H_g_spi = "SPI1";
static const char *TileMCU_Ra_20H_g_cs = "PA4";
static const char *TileMCU_Ra_20H_g_irq = "PB0";
static const char *TileMCU_Ra_20H_g_rst = "PB1";
static const char *TileMCU_Ra_20H_g_busy = "-";
static int TileMCU_Ra_20H_g_rx_wait = 1000;
static TileMCU_Ra_20H_Callback TileMCU_Ra_20H_g_on_receive = NULL;
static TileMCU_Ra_20H_Callback TileMCU_Ra_20H_g_on_event = NULL;
static int TileMCU_Ra_20H_g_event = 0;

static void TileMCU_Ra_20H_WaitBusy(void)
{
    unsigned guard = 0;
    if (!TileMCU_Ra_20H_g_busy || TileMCU_Ra_20H_g_busy[0] == 0 || strcmp(TileMCU_Ra_20H_g_busy, "-") == 0) {
        /* BUSY 引脚未接时用保守延时等待芯片完成当前命令，避免连续 SPI 命令被忽略 */
        bsp_delay_ms(1);
        return;
    }
    while (bsp_gpio_read(TileMCU_Ra_20H_g_busy) && guard++ < 2000U) bsp_delay_ms(1);
}

static void TileMCU_Ra_20H_Cs(int level)
{
    if (level == 0) TileMCU_Ra_20H_WaitBusy();
    bsp_gpio_write(TileMCU_Ra_20H_g_cs, level);
}

static uint8_t TileMCU_Ra_20H_SpiXfer(uint8_t v)
{
    return bsp_spi_transfer(TileMCU_Ra_20H_g_spi, v);
}

static void TileMCU_Ra_20H_Init(const char *spi, const char *cs, const char *irq, const char *rst, const char *busy)
{
    if (spi && spi[0]) TileMCU_Ra_20H_g_spi = spi;
    if (cs && cs[0]) TileMCU_Ra_20H_g_cs = cs;
    if (irq && irq[0]) TileMCU_Ra_20H_g_irq = irq;
    if (rst && rst[0]) TileMCU_Ra_20H_g_rst = rst;
    if (busy && busy[0]) TileMCU_Ra_20H_g_busy = busy;
    bsp_gpio_init(TileMCU_Ra_20H_g_cs, BSP_GPIO_OUT_PP);
    bsp_gpio_write(TileMCU_Ra_20H_g_cs, 1);
    bsp_gpio_init(TileMCU_Ra_20H_g_irq, BSP_GPIO_IN_PULLDOWN);
    if (TileMCU_Ra_20H_g_busy[0] && strcmp(TileMCU_Ra_20H_g_busy, "-") != 0) bsp_gpio_init(TileMCU_Ra_20H_g_busy, BSP_GPIO_IN_PULLUP);
    if (TileMCU_Ra_20H_g_rst[0] && strcmp(TileMCU_Ra_20H_g_rst, "-") != 0) {
        bsp_gpio_init(TileMCU_Ra_20H_g_rst, BSP_GPIO_OUT_PP);
        bsp_gpio_write(TileMCU_Ra_20H_g_rst, 0);
        bsp_delay_ms(10);
        bsp_gpio_write(TileMCU_Ra_20H_g_rst, 1);
        bsp_delay_ms(20);
    }
    TileMCU_Ra_20H_WaitBusy();
}

#ifndef BSP_LORA_RX_GRACE_MS_DEFAULT
#define BSP_LORA_RX_GRACE_MS_DEFAULT 500
#endif
static int TileMCU_Ra_20H_g_rx_grace = BSP_LORA_RX_GRACE_MS_DEFAULT;
static int TileMCU_Ra_20H_g_rx_continuous = 0;
static inline void TileMCU_Ra_20H_LoraSetRxGraceMs(int grace_ms)
{
    if (grace_ms < 0) grace_ms = 0;
    if (grace_ms > 10000) grace_ms = 10000;
    TileMCU_Ra_20H_g_rx_grace = grace_ms;
}
static inline void TileMCU_Ra_20H_LoraSetRxWaitMs(int wait_ms)
{
    if (wait_ms < 0) wait_ms = 0;
    if (wait_ms > 600000) wait_ms = 600000;
    TileMCU_Ra_20H_g_rx_wait = wait_ms; /* 0 = 持续阻塞等待（由接收模式/硬件超时结束） */
}
static uint8_t TileMCU_Ra_20H_g_sync = 0x12;
static float TileMCU_Ra_20H_g_freq = 470.5f;
static int TileMCU_Ra_20H_g_bw = 125, TileMCU_Ra_20H_g_sf = 9, TileMCU_Ra_20H_g_cr = 1, TileMCU_Ra_20H_g_power = 22;
static int TileMCU_Ra_20H_g_preamble = 8;
static int TileMCU_Ra_20H_g_crc = 1;
static int TileMCU_Ra_20H_g_rssi = -120, TileMCU_Ra_20H_g_snr = 0;
static int TileMCU_Ra_20H_g_sleep = 0;
static int TileMCU_Ra_20H_g_configured = 0;

static void TileMCU_Ra_20H_LoRaWake(void);

/* LR2021（LR20xx）SPI 写命令：NSS 拉低后连续发送 opcode(2B)+参数+数据 */
static void TileMCU_Ra_20H_SpiCmd(uint16_t op, const uint8_t *data, int n)
{
    int i;
    TileMCU_Ra_20H_Cs(0);
    TileMCU_Ra_20H_SpiXfer((uint8_t)(op >> 8));
    TileMCU_Ra_20H_SpiXfer((uint8_t)(op & 0xFF));
    for (i = 0; i < n; ++i) TileMCU_Ra_20H_SpiXfer(data ? data[i] : 0);
    TileMCU_Ra_20H_Cs(1);
}

/* LR20xx 读命令：第一帧发 opcode+参数，第二帧先发 2 个 dummy 字节再读数据 */
static void TileMCU_Ra_20H_SpiReadCmd(uint16_t op, const uint8_t *data, int dn, uint8_t *out, int n)
{
    int i;
    TileMCU_Ra_20H_Cs(0);
    TileMCU_Ra_20H_SpiXfer((uint8_t)(op >> 8));
    TileMCU_Ra_20H_SpiXfer((uint8_t)(op & 0xFF));
    for (i = 0; i < dn; ++i) TileMCU_Ra_20H_SpiXfer(data ? data[i] : 0);
    TileMCU_Ra_20H_Cs(1);
    TileMCU_Ra_20H_WaitBusy();
    TileMCU_Ra_20H_Cs(0);
    (void)TileMCU_Ra_20H_SpiXfer(0x00);
    (void)TileMCU_Ra_20H_SpiXfer(0x00); /* LR20xx 读数据前固定 2 个 dummy 字节 */
    for (i = 0; i < n; ++i) out[i] = TileMCU_Ra_20H_SpiXfer(0x00);
    TileMCU_Ra_20H_Cs(1);
}

/* GET_STATUS 直接读 6 字节：stat1, stat2, irq(4B 大端) */
static uint32_t TileMCU_Ra_20H_IrqStatus(void)
{
    uint8_t b[6];
    int i;
    TileMCU_Ra_20H_Cs(0);
    for (i = 0; i < 6; ++i) b[i] = TileMCU_Ra_20H_SpiXfer(0x00);
    TileMCU_Ra_20H_Cs(1);
    return ((uint32_t)b[2] << 24) | ((uint32_t)b[3] << 16) | ((uint32_t)b[4] << 8) | (uint32_t)b[5];
}

static void TileMCU_Ra_20H_ClearIrq(void)
{
    uint8_t m[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    TileMCU_Ra_20H_SpiCmd(0x0116, m, 4); /* CLEAR_IRQ_STATUS */
}

static void TileMCU_Ra_20H_SetStandby(void)
{
    uint8_t p = 0x00; /* STDBY_RC */
    TileMCU_Ra_20H_SpiCmd(0x0128, &p, 1); /* SET_STANDBY_MODE */
}

static int TileMCU_Ra_20H_BwCode(int bw_khz)
{
    if (bw_khz <= 31) return 0x02;
    if (bw_khz <= 41) return 0x0A;
    if (bw_khz <= 62) return 0x03;
    if (bw_khz <= 83) return 0x0B;
    if (bw_khz <= 101) return 0x0C;
    if (bw_khz <= 125) return 0x04;
    if (bw_khz <= 203) return 0x0D;
    if (bw_khz <= 250) return 0x05;
    if (bw_khz <= 406) return 0x0E;
    if (bw_khz <= 500) return 0x06;
    if (bw_khz <= 812) return 0x0F;
    if (bw_khz <= 1000) return 0x07;
    return 0x0F; /* 超出芯片 LoRa 带宽范围时回退到 812.5kHz */
}

static void TileMCU_Ra_20H_SetPacketParams(int payload_len)
{
    uint8_t pkt[4];
    int pre = TileMCU_Ra_20H_g_preamble;
    int len = payload_len < 0 ? 0 : (payload_len > 255 ? 255 : payload_len);
    if (pre < 1 || pre > 65535) pre = 8;
    pkt[0] = (uint8_t)(pre >> 8);
    pkt[1] = (uint8_t)(pre & 0xFF);
    pkt[2] = (uint8_t)len;
    pkt[3] = (uint8_t)((TileMCU_Ra_20H_g_crc ? 1 : 0) << 1); /* 显式变长包头 + CRC + IQ 正常 */
    TileMCU_Ra_20H_SpiCmd(0x0221, pkt, 4); /* SET_PACKET_PARAMS */
}

static void TileMCU_Ra_20H_InitProbe(void)
{
    uint8_t simo[9] = {0x01, 0x04, 0x80, 0x00, 0x4C, 0x00, 0x2C, 0xCD, 0x8C}; /* SIMO workaround 0x80004C */
    uint8_t regmode = 0x02; /* DCDC */
    uint8_t standby = 0x00;
    uint8_t fallback = 0x01; /* STDBY_RC */
    uint8_t dio8[2] = {0x08, 0x10}; /* DIO8 = IRQ */
    uint8_t dio9[2] = {0x09, 0x10}; /* DIO9 = IRQ（老款 EVK 默认 IRQ 引脚） */
    uint32_t mask = (1UL << 18) | (1UL << 19) | (1UL << 20) | (1UL << 21) | (1UL << 22) |
                    (1UL << 7) | (1UL << 16) | (1UL << 17) | (1UL << 23) | (1UL << 24);
    uint8_t irq8[5] = {0x08, (uint8_t)(mask >> 24), (uint8_t)(mask >> 16), (uint8_t)(mask >> 8), (uint8_t)mask};
    uint8_t irq9[5] = {0x09, (uint8_t)(mask >> 24), (uint8_t)(mask >> 16), (uint8_t)(mask >> 8), (uint8_t)mask};
    uint8_t lora = 0x00; /* LoRa */
    int i;
    bsp_delay_ms(20);
    /* 直接写 9 字节寄存器命令，避免依赖通用 P_SpiCmd 长度限制 */
    TileMCU_Ra_20H_Cs(0);
    for (i = 0; i < 9; ++i) TileMCU_Ra_20H_SpiXfer(simo[i]);
    TileMCU_Ra_20H_Cs(1);
    TileMCU_Ra_20H_SpiCmd(0x0121, &regmode, 1); /* SET_REG_MODE: DCDC */
    TileMCU_Ra_20H_SpiCmd(0x0128, &standby, 1); /* SET_STANDBY_MODE: STDBY_RC */
    TileMCU_Ra_20H_SpiCmd(0x0206, &fallback, 1); /* SET_RX_TX_FALLBACK_MODE */
    TileMCU_Ra_20H_SpiCmd(0x0112, dio8, 2); /* SET_DIO_FUNC */
    TileMCU_Ra_20H_SpiCmd(0x0112, dio9, 2);
    TileMCU_Ra_20H_SpiCmd(0x0115, irq8, 5); /* SET_DIO_IRQ_CFG */
    TileMCU_Ra_20H_SpiCmd(0x0115, irq9, 5);
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_SpiCmd(0x0207, &lora, 1); /* SET_PKT_TYPE: LoRa */
    bsp_trace("Ra-20H SPI LR2021 probe");
}

static void TileMCU_Ra_20H_ApplyConfig(void)
{
    uint32_t hz = (uint32_t)((double)TileMCU_Ra_20H_g_freq * 1000000.0 + 0.5);
    uint32_t f4 = (hz + 3999999UL) / 4000000UL;
    uint8_t cal[2];
    uint8_t rf[4] = {(uint8_t)(hz >> 24), (uint8_t)(hz >> 16), (uint8_t)(hz >> 8), (uint8_t)hz};
    uint8_t path[2];
    uint8_t pa[3];
    uint8_t txp[2];
    uint8_t mod[2];
    uint8_t sync = TileMCU_Ra_20H_g_sync;
    uint8_t lora = 0x00;
    uint8_t fb = 0x01;
    uint8_t dio8[2];
    uint8_t dio9[2];
    uint32_t irqmask;
    uint8_t irq8[5];
    uint8_t irq9[5];
    int sf = TileMCU_Ra_20H_g_sf;
    int power = TileMCU_Ra_20H_g_power;
    int hf = (hz >= 1600000000UL) ? 1 : 0;
    int max_power = hf ? 12 : 22;
    int min_power = hf ? -18 : -17;
    if (sf < 5) sf = 5;
    if (sf > 12) sf = 12;
    if (power > max_power) power = max_power;
    if (power < min_power) power = min_power;

    TileMCU_Ra_20H_SetStandby();
    TileMCU_Ra_20H_SpiCmd(0x0207, &lora, 1); /* LoRa packet engine */
    TileMCU_Ra_20H_SpiCmd(0x0206, &fb, 1);   /* RX/TX 完成回 STDBY_RC */
    dio8[0] = 0x08; dio8[1] = 0x10; dio9[0] = 0x09; dio9[1] = 0x10;
    TileMCU_Ra_20H_SpiCmd(0x0112, dio8, 2); TileMCU_Ra_20H_SpiCmd(0x0112, dio9, 2);
    irqmask = (1UL << 18) | (1UL << 19) | (1UL << 20) | (1UL << 21) | (1UL << 22) |
              (1UL << 7) | (1UL << 16) | (1UL << 17) | (1UL << 23) | (1UL << 24);
    irq8[0] = 0x08; irq8[1] = (uint8_t)(irqmask >> 24); irq8[2] = (uint8_t)(irqmask >> 16); irq8[3] = (uint8_t)(irqmask >> 8); irq8[4] = (uint8_t)irqmask;
    irq9[0] = 0x09; irq9[1] = (uint8_t)(irqmask >> 24); irq9[2] = (uint8_t)(irqmask >> 16); irq9[3] = (uint8_t)(irqmask >> 8); irq9[4] = (uint8_t)irqmask;
    TileMCU_Ra_20H_SpiCmd(0x0115, irq8, 5); TileMCU_Ra_20H_SpiCmd(0x0115, irq9, 5);
    path[0] = (uint8_t)hf; /* 0 LF / 1 HF */
    path[1] = 0x00;        /* boost: NONE */
    TileMCU_Ra_20H_SpiCmd(0x0201, path, 2); /* SET_RX_PATH */
    cal[0] = (uint8_t)((f4 >> 8) & 0xFF);
    cal[1] = (uint8_t)(f4 & 0xFF);
    if (hf) cal[0] = (uint8_t)(cal[0] | 0x80); /* 最高位选择 HF 通路校准 */
    TileMCU_Ra_20H_SpiCmd(0x0123, cal, 2); /* CALIBRATE_FRONT_END */
    TileMCU_Ra_20H_SpiCmd(0x0200, rf, 4);  /* SET_RF_FREQ: Hz 大端 */
    pa[0] = (uint8_t)(hf ? 0x80 : 0x00); /* bit7 PA_SEL：0 LF / 1 HF，低 7 位 LF 模式 FSM=0 */
    pa[1] = (uint8_t)((5 << 4) | 4);     /* LF duty=5, slices=4 */
    pa[2] = 16;                          /* HF duty */
    TileMCU_Ra_20H_SpiCmd(0x0202, pa, 3); /* SET_PA_CFG */
    txp[0] = (uint8_t)(int8_t)(power * 2); /* 单位 0.5dBm */
    txp[1] = 0x05; /* 48us ramp */
    TileMCU_Ra_20H_SpiCmd(0x0203, txp, 2); /* SET_TX_PARAMS */
    mod[0] = (uint8_t)((sf << 4) | TileMCU_Ra_20H_BwCode(TileMCU_Ra_20H_g_bw));
    mod[1] = (uint8_t)((TileMCU_Ra_20H_g_cr & 0x0F) << 4); /* CR + PPM=0 */
    TileMCU_Ra_20H_SpiCmd(0x0220, mod, 2); /* SET_MODULATION_PARAMS */
    TileMCU_Ra_20H_SpiCmd(0x0223, &sync, 1); /* SET_SYNCWORD */
    TileMCU_Ra_20H_SetPacketParams(255);
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_g_rx_continuous = 0;
    TileMCU_Ra_20H_g_configured = 1;
}

static void TileMCU_Ra_20H_LoraConfig(float freq_mhz, int bw_khz, int sf, int cr, int power_dbm, int sync_word, int crc_on, int preamble)
{
    TileMCU_Ra_20H_InitProbe();
    TileMCU_Ra_20H_g_freq = freq_mhz;
    TileMCU_Ra_20H_g_bw = bw_khz;
    TileMCU_Ra_20H_g_sf = sf;
    TileMCU_Ra_20H_g_cr = cr;
    TileMCU_Ra_20H_g_power = power_dbm;
    TileMCU_Ra_20H_g_sync = (uint8_t)sync_word;
    TileMCU_Ra_20H_g_crc = crc_on ? 1 : 0;
    TileMCU_Ra_20H_g_preamble = (preamble > 0 && preamble <= 65535) ? preamble : 8;
    TileMCU_Ra_20H_ApplyConfig();
}

static void TileMCU_Ra_20H_LoraStartReceive(int timeout_ms)
{
    uint32_t ticks;
    uint8_t rx[3];
    if (TileMCU_Ra_20H_g_sleep) TileMCU_Ra_20H_LoRaWake();
    if (timeout_ms <= 0 && TileMCU_Ra_20H_g_rx_continuous) {
        /* 已处于持续接收：直接复用，禁止反复配置/重启 RX 制造收包盲区 */
        return;
    }
    TileMCU_Ra_20H_SetPacketParams(255); /* 接收前恢复最大负载长度 */
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_g_rx_wait = (timeout_ms > 0) ? timeout_ms : 0; /* 0=持续阻塞等待，直到 RxDone 或硬件超时 */
    TileMCU_Ra_20H_g_rx_continuous = (timeout_ms <= 0) ? 1 : 0;
    if (timeout_ms > 0) {
        ticks = (uint32_t)timeout_ms * 32768UL / 1000UL;
        if (ticks > 0xFFFFFEUL) ticks = 0xFFFFFEUL;
    } else {
        ticks = 0xFFFFFFUL; /* 连续接收 */
    }
    rx[0] = (uint8_t)(ticks >> 16);
    rx[1] = (uint8_t)(ticks >> 8);
    rx[2] = (uint8_t)ticks;
    TileMCU_Ra_20H_SpiCmd(0x020C, rx, 3); /* SET_RX */
}

static void TileMCU_Ra_20H_LoRaSleep(int sleep)
{
    TileMCU_Ra_20H_g_rx_continuous = 0;
    if (sleep) {
        uint8_t p[5] = {0x02, 0x00, 0x00, 0x00, 0x00}; /* 保留 RAM 的 warm sleep */
        TileMCU_Ra_20H_SpiCmd(0x0127, p, 5); /* SET_SLEEP_MODE */
        TileMCU_Ra_20H_g_sleep = 1;
        bsp_delay_ms(1);
    } else {
        TileMCU_Ra_20H_SetStandby();
        TileMCU_Ra_20H_g_sleep = 0;
    }
}

static void TileMCU_Ra_20H_LoRaDeepSleep(int duration_ms)
{
    uint8_t p[5] = {0x00, 0x00, 0x00, 0x00, 0x00}; /* cold sleep */
    TileMCU_Ra_20H_g_rx_continuous = 0;
    TileMCU_Ra_20H_SpiCmd(0x0127, p, 5);
    TileMCU_Ra_20H_g_sleep = 1;
    if (duration_ms > 0) bsp_delay_ms((unsigned)duration_ms);
}

static void TileMCU_Ra_20H_LoRaWake(void)
{
    if (TileMCU_Ra_20H_g_sleep) {
        /* LR20xx 睡眠时 BUSY 为高，NSS 拉低保持 1ms 再拉高唤醒 */
        bsp_gpio_write(TileMCU_Ra_20H_g_cs, 0);
        bsp_delay_ms(1);
        bsp_gpio_write(TileMCU_Ra_20H_g_cs, 1);
        bsp_delay_ms(5);
        TileMCU_Ra_20H_g_sleep = 0;
    }
    TileMCU_Ra_20H_ApplyConfig();
}

static int TileMCU_Ra_20H_LoRaCAD(int timeout_ms)
{
    uint8_t cad[7] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38}; /* 2 符号，peak=0x38(56) */
    uint32_t irq = 0;
    int waited = 0;
    if (timeout_ms <= 0) timeout_ms = 20;
    if (TileMCU_Ra_20H_g_sleep) TileMCU_Ra_20H_LoRaWake();
    TileMCU_Ra_20H_g_rx_continuous = 0;
    TileMCU_Ra_20H_SetStandby();
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_SpiCmd(0x0227, cad, 7); /* CONFIGURE_CAD_PARAMS */
    TileMCU_Ra_20H_SpiCmd(0x0228, NULL, 0); /* SET_CAD */
    while (waited < timeout_ms) {
        irq = TileMCU_Ra_20H_IrqStatus();
        if (irq & (1UL << 20)) { /* CAD_DONE */
            int detected = (irq & (1UL << 7)) ? 1 : 0; /* CAD_DETECTED */
            TileMCU_Ra_20H_ClearIrq();
            TileMCU_Ra_20H_SetStandby();
            return detected;
        }
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_SetStandby();
    return 0;
}

static void TileMCU_Ra_20H_LoRaReadSignal(int *rssi_dbm, int *snr_db)
{
    uint8_t st[6] = {0, 0, 0, 0, 0, 0};
    TileMCU_Ra_20H_SpiReadCmd(0x022A, NULL, 0, st, 6); /* GET_PACKET_STATUS */
    TileMCU_Ra_20H_g_rssi = -((int)st[3]);
    TileMCU_Ra_20H_g_snr = ((int)(int8_t)st[2]) / 4;
    if (rssi_dbm) *rssi_dbm = TileMCU_Ra_20H_g_rssi;
    if (snr_db) *snr_db = TileMCU_Ra_20H_g_snr;
}

static void TileMCU_Ra_20H_Send(const uint8_t *data, int len)
{
    uint8_t tx[3] = {0x00, 0x00, 0x00};
    uint32_t irq = 0;
    int i, waited = 0;
    if (!data || len <= 0) return;
    if (len > 255) len = 255;
    TileMCU_Ra_20H_g_rx_continuous = 0;
    if (TileMCU_Ra_20H_g_sleep) TileMCU_Ra_20H_LoRaWake();
    TileMCU_Ra_20H_SetStandby();
    TileMCU_Ra_20H_SetPacketParams(len);
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_SpiCmd(0x011F, NULL, 0); /* CLEAR_TX_FIFO */
    /* WRITE_TX_FIFO：opcode 0x0002 后直接跟数据，不在栈上开大数组 */
    TileMCU_Ra_20H_Cs(0);
    TileMCU_Ra_20H_SpiXfer(0x00);
    TileMCU_Ra_20H_SpiXfer(0x02);
    for (i = 0; i < len; ++i) TileMCU_Ra_20H_SpiXfer(data[i]);
    TileMCU_Ra_20H_Cs(1);
    TileMCU_Ra_20H_SpiCmd(0x020D, tx, 3); /* SET_TX */
    while (waited < 2000) {
        irq = TileMCU_Ra_20H_IrqStatus();
        if (irq & (1UL << 19)) break; /* TX_DONE */
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_SetStandby();
}

static void TileMCU_Ra_20H_SendText(const char *text)
{
    if (text) TileMCU_Ra_20H_Send((const uint8_t *)text, (int)strlen(text));
}

static int TileMCU_Ra_20H_Receive(uint8_t *buf, int max_len)
{
    uint32_t irq = 0;
    uint32_t term;
    uint32_t active = (1UL << 5) | (1UL << 6); /* PREAMBLE_DETECTED / LORA_HEADER_VALID */
    uint8_t pl[2] = {0, 0};
    int len = 0, i, waited = 0, grace = 0;
    if (!buf || max_len <= 0) return 0;
    term = (1UL << 18) | (1UL << 21) | (1UL << 9) | (1UL << 22); /* RX_DONE / TIMEOUT / HEADER_ERR / CRC_ERROR */
    irq = TileMCU_Ra_20H_IrqStatus();
    while (!(irq & term) && (TileMCU_Ra_20H_g_rx_wait == 0 || waited < TileMCU_Ra_20H_g_rx_wait)) {
        bsp_delay_ms(1);
        waited++;
        irq = TileMCU_Ra_20H_IrqStatus();
    }
    if (!(irq & (1UL << 18)) && !(irq & (1UL << 21)) && (irq & active)) {
        /* 软件等待到期但正在收包：额外宽限，避免把正在飞来的包掐断 */
        grace = TileMCU_Ra_20H_g_rx_grace;
        while (!(irq & term) && grace > 0) {
            bsp_delay_ms(1);
            grace--;
            irq = TileMCU_Ra_20H_IrqStatus();
        }
    }
    if (!(irq & (1UL << 18))) { /* 无 RX_DONE */
        if (irq & (term & ~(1UL << 18))) {
            TileMCU_Ra_20H_ClearIrq();
            TileMCU_Ra_20H_g_rx_continuous = 0; /* 硬件超时/错误已退出 RX，下次重新进入 */
        }
        return 0;
    }
    TileMCU_Ra_20H_SpiReadCmd(0x0212, NULL, 0, pl, 2); /* GET_RX_PACKET_LENGTH */
    len = ((int)pl[0] << 8) | (int)pl[1];
    if (len > max_len) len = max_len;
    if (len > 255) len = 255;
    if (len > 0) {
        TileMCU_Ra_20H_Cs(0);
        TileMCU_Ra_20H_SpiXfer(0x00);
        TileMCU_Ra_20H_SpiXfer(0x01); /* READ_RX_FIFO：同一次 NSS 帧内直接输出数据 */
        for (i = 0; i < len; ++i) buf[i] = TileMCU_Ra_20H_SpiXfer(0x00);
        TileMCU_Ra_20H_Cs(1);
    }
    TileMCU_Ra_20H_LoRaReadSignal(NULL, NULL);
    TileMCU_Ra_20H_ClearIrq();
    TileMCU_Ra_20H_SpiCmd(0x011E, NULL, 0); /* CLEAR_RX_FIFO */
    if (TileMCU_Ra_20H_g_on_event) TileMCU_Ra_20H_g_on_event();
    if (TileMCU_Ra_20H_g_on_receive) TileMCU_Ra_20H_g_on_receive();
    if (irq & (1UL << 22)) return 0; /* CRC_ERROR */
    return len;
}

static void TileMCU_Ra_20H_IrqHandler(void)
{
    uint32_t irq = TileMCU_Ra_20H_IrqStatus();
    if (irq & (1UL << 18)) { int r = -120, s = 0; TileMCU_Ra_20H_LoRaReadSignal(&r, &s); }
    TileMCU_Ra_20H_ClearIrq();
    if (TileMCU_Ra_20H_g_on_event) TileMCU_Ra_20H_g_on_event();
    if ((irq & (1UL << 18)) && TileMCU_Ra_20H_g_on_receive) TileMCU_Ra_20H_g_on_receive();
}

static void TileMCU_Ra_20H_OnReceive(TileMCU_Ra_20H_Callback handler)
{
    TileMCU_Ra_20H_g_on_receive = handler;
    bsp_exti_attach(TileMCU_Ra_20H_g_irq, BSP_EDGE_RISING, TileMCU_Ra_20H_IrqHandler);
}

static void TileMCU_Ra_20H_OnEvent(int event, TileMCU_Ra_20H_Callback handler)
{
    TileMCU_Ra_20H_g_on_event = handler;
    TileMCU_Ra_20H_g_event = event;
    bsp_exti_attach(TileMCU_Ra_20H_g_irq, BSP_EDGE_RISING, TileMCU_Ra_20H_IrqHandler);
    (void)TileMCU_Ra_20H_g_event;
}

static void TileMCU_Ra_20H_Command(const char *cmd)
{
    if (cmd) TileMCU_Ra_20H_SendText(cmd);
}

/* ---- LoRaWAN 参数与收发（工程占位示例：把 EUI 平铺成裸 LoRa 帧，非真实 LoRaWAN MAC；生产请接协议栈或 AT 模组） ---- */
static char TileMCU_Ra_20H_g_region[8] = "CN470";
static int TileMCU_Ra_20H_g_activation = 1;
static char TileMCU_Ra_20H_g_dev_eui[17] = "0011223344556677";
static char TileMCU_Ra_20H_g_join_eui[17] = "70B3D57ED0000000";
static char TileMCU_Ra_20H_g_app_key[33] = "00000000000000000000000000000000";
static char TileMCU_Ra_20H_g_dev_addr[9] = "26011BDA";
static char TileMCU_Ra_20H_g_nwk_skey[33] = "";
static char TileMCU_Ra_20H_g_app_skey[33] = "";
static int TileMCU_Ra_20H_g_adr = 1;
static char TileMCU_Ra_20H_g_dr[16] = "ADAPTIVE";

static void TileMCU_Ra_20H_LoRaWANConfig(const char *region, int activation, const char *dev_eui, const char *join_eui, const char *app_key, const char *dev_addr, const char *nwk_skey, const char *app_skey, int adr_on, const char *data_rate)
{
    if (region) strncpy(TileMCU_Ra_20H_g_region, region, sizeof(TileMCU_Ra_20H_g_region)-1);
    TileMCU_Ra_20H_g_activation = activation;
    if (dev_eui) strncpy(TileMCU_Ra_20H_g_dev_eui, dev_eui, sizeof(TileMCU_Ra_20H_g_dev_eui)-1);
    if (join_eui) strncpy(TileMCU_Ra_20H_g_join_eui, join_eui, sizeof(TileMCU_Ra_20H_g_join_eui)-1);
    if (app_key) strncpy(TileMCU_Ra_20H_g_app_key, app_key, sizeof(TileMCU_Ra_20H_g_app_key)-1);
    if (dev_addr) strncpy(TileMCU_Ra_20H_g_dev_addr, dev_addr, sizeof(TileMCU_Ra_20H_g_dev_addr)-1);
    if (nwk_skey) strncpy(TileMCU_Ra_20H_g_nwk_skey, nwk_skey, sizeof(TileMCU_Ra_20H_g_nwk_skey)-1);
    if (app_skey) strncpy(TileMCU_Ra_20H_g_app_skey, app_skey, sizeof(TileMCU_Ra_20H_g_app_skey)-1);
    TileMCU_Ra_20H_g_adr = adr_on;
    if (data_rate) strncpy(TileMCU_Ra_20H_g_dr, data_rate, sizeof(TileMCU_Ra_20H_g_dr)-1);
    TileMCU_Ra_20H_LoraConfig((TileMCU_Ra_20H_g_region[0] == 'E') ? 868.0f : ((TileMCU_Ra_20H_g_region[0] == 'U') ? 915.0f : 470.3f), 125, 9, 1, 17, 0x34, 1, 8);
}

static int TileMCU_Ra_20H_LoRaWANJoin(int timeout_ms)
{
    static uint8_t frame[24];
    int i, len = 0;
    if (timeout_ms <= 0) timeout_ms = 10000;
    frame[len++] = 0x00;
    for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_20H_g_join_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
    for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_20H_g_dev_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
    frame[len++] = (uint8_t)(timeout_ms & 0xFF);
    frame[len++] = (uint8_t)((timeout_ms >> 8) & 0xFF);
    for (i = 0; i < 4; ++i) frame[len++] = 0x00;
    TileMCU_Ra_20H_Send(frame, len);
    TileMCU_Ra_20H_LoraStartReceive(timeout_ms);
    return 1;
}

static int TileMCU_Ra_20H_LoRaWANSendText(const char *text, int port, int confirmed)
{
    static uint8_t frame[256];
    int len = 0, n = text ? (int)strlen(text) : 0;
    if (n > 240) n = 240;
    frame[len++] = confirmed ? 0x80 : 0x40;
    frame[len++] = (uint8_t)(port & 0xFF);
    if (n > 0) memcpy(frame + len, text, (size_t)n);
    len += n;
    TileMCU_Ra_20H_Send(frame, len);
    TileMCU_Ra_20H_LoraStartReceive(3000);
    return 1;
}

static int TileMCU_Ra_20H_LoRaWANReceive(uint8_t *buf, int max_len)
{
    return TileMCU_Ra_20H_Receive(buf, max_len);
}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
#endif /* BSP_DRIVER_RA_20H_H */
