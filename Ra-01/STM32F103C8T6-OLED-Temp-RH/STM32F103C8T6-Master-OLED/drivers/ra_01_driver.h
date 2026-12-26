/*
 * Ra-01 (LoRa) - 安信可
 * 芯片: SX1278 | 接口: SPI | 频段/速率: 410-525MHz
 */
#ifndef BSP_DRIVER_RA_01_H
#define BSP_DRIVER_RA_01_H

#include "bsp_hal.h"
#include <stdio.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

/* Ra-01: SX1278 SPI 寄存器驱动（SX1276/SX1278 兼容） */
typedef void (*TileMCU_Ra_01_Callback)(void);
static const char *TileMCU_Ra_01_g_spi = "SPI1";
static const char *TileMCU_Ra_01_g_cs = "PA4";
static const char *TileMCU_Ra_01_g_irq = "PB0";
static const char *TileMCU_Ra_01_g_rst = "PB1";
static const char *TileMCU_Ra_01_g_busy = "-";
static int TileMCU_Ra_01_g_rx_wait = 1000;
static TileMCU_Ra_01_Callback TileMCU_Ra_01_g_on_receive = NULL;
static TileMCU_Ra_01_Callback TileMCU_Ra_01_g_on_event = NULL;
static int TileMCU_Ra_01_g_event = 0;

static void TileMCU_Ra_01_WaitBusy(void)
{
    unsigned guard = 0;
    if (!TileMCU_Ra_01_g_busy || TileMCU_Ra_01_g_busy[0] == 0 || strcmp(TileMCU_Ra_01_g_busy, "-") == 0) {
        return;
    }
    while (bsp_gpio_read(TileMCU_Ra_01_g_busy) && guard++ < 2000U) bsp_delay_ms(1);
}

static void TileMCU_Ra_01_Cs(int level)
{
    if (level == 0) TileMCU_Ra_01_WaitBusy();
    bsp_gpio_write(TileMCU_Ra_01_g_cs, level);
}

static uint8_t TileMCU_Ra_01_SpiXfer(uint8_t v)
{
    return bsp_spi_transfer(TileMCU_Ra_01_g_spi, v);
}

static void TileMCU_Ra_01_Init(const char *spi, const char *cs, const char *irq, const char *rst, const char *busy)
{
    if (spi && spi[0]) TileMCU_Ra_01_g_spi = spi;
    if (cs && cs[0]) TileMCU_Ra_01_g_cs = cs;
    if (irq && irq[0]) TileMCU_Ra_01_g_irq = irq;
    if (rst && rst[0]) TileMCU_Ra_01_g_rst = rst;
    if (busy && busy[0]) TileMCU_Ra_01_g_busy = busy;
    bsp_gpio_init(TileMCU_Ra_01_g_cs, BSP_GPIO_OUT_PP);
    bsp_gpio_write(TileMCU_Ra_01_g_cs, 1);
    bsp_gpio_init(TileMCU_Ra_01_g_irq, BSP_GPIO_IN_PULLDOWN);
    if (TileMCU_Ra_01_g_busy[0] && strcmp(TileMCU_Ra_01_g_busy, "-") != 0) bsp_gpio_init(TileMCU_Ra_01_g_busy, BSP_GPIO_IN_PULLUP);
    if (TileMCU_Ra_01_g_rst[0] && strcmp(TileMCU_Ra_01_g_rst, "-") != 0) {
        bsp_gpio_init(TileMCU_Ra_01_g_rst, BSP_GPIO_OUT_PP);
        bsp_gpio_write(TileMCU_Ra_01_g_rst, 0);
        bsp_delay_ms(10);
        bsp_gpio_write(TileMCU_Ra_01_g_rst, 1);
        bsp_delay_ms(20);
    }
    TileMCU_Ra_01_WaitBusy();
}

#ifndef BSP_LORA_RX_GRACE_MS_DEFAULT
#define BSP_LORA_RX_GRACE_MS_DEFAULT 500
#endif
static int TileMCU_Ra_01_g_rx_grace = BSP_LORA_RX_GRACE_MS_DEFAULT;
static int TileMCU_Ra_01_g_rx_continuous = 0;
static inline void TileMCU_Ra_01_LoraSetRxGraceMs(int grace_ms)
{
    if (grace_ms < 0) grace_ms = 0;
    if (grace_ms > 10000) grace_ms = 10000;
    TileMCU_Ra_01_g_rx_grace = grace_ms;
}
static inline void TileMCU_Ra_01_LoraSetRxWaitMs(int wait_ms)
{
    if (wait_ms < 0) wait_ms = 0;
    if (wait_ms > 600000) wait_ms = 600000;
    TileMCU_Ra_01_g_rx_wait = wait_ms; /* 0 = 持续阻塞等待（由接收模式/硬件超时结束） */
}
static uint8_t TileMCU_Ra_01_g_sync = 0x12;
static float TileMCU_Ra_01_g_freq = 433.0f;
static int TileMCU_Ra_01_g_preamble = 8;
static int TileMCU_Ra_01_g_crc = 1;
static int TileMCU_Ra_01_g_rssi = -120, TileMCU_Ra_01_g_snr = 0;

static uint8_t TileMCU_Ra_01_ReadReg(uint8_t reg)
{
    uint8_t v;
    TileMCU_Ra_01_Cs(0);
    TileMCU_Ra_01_SpiXfer((uint8_t)(reg & 0x7F));
    v = TileMCU_Ra_01_SpiXfer(0x00);
    TileMCU_Ra_01_Cs(1);
    return v;
}

static void TileMCU_Ra_01_WriteReg(uint8_t reg, uint8_t val)
{
    TileMCU_Ra_01_Cs(0);
    TileMCU_Ra_01_SpiXfer((uint8_t)(reg | 0x80));
    TileMCU_Ra_01_SpiXfer(val);
    TileMCU_Ra_01_Cs(1);
}

static void TileMCU_Ra_01_InitProbe(void)
{
    uint8_t version;
    TileMCU_Ra_01_WriteReg(0x01, 0x00);
    bsp_delay_ms(5);
    version = TileMCU_Ra_01_ReadReg(0x42);
    bsp_trace("Ra-01 SPI probe reg 0x42");
    (void)version;
}

static void TileMCU_Ra_01_LoraConfig(float freq_mhz, int bw_khz, int sf, int cr, int power_dbm, int sync_word, int crc_on, int preamble)
{
    uint32_t frf;
    uint8_t bw_code = 7;
    TileMCU_Ra_01_InitProbe();
    TileMCU_Ra_01_g_freq = freq_mhz;
    TileMCU_Ra_01_g_sync = (sync_word == 0x34) ? 0x34 : (uint8_t)sync_word;
    TileMCU_Ra_01_g_preamble = (preamble > 0 && preamble <= 65535) ? preamble : 8;
    TileMCU_Ra_01_g_crc = crc_on ? 1 : 0;
    /* SX127x PLL 步进 = 32MHz / 2^19 = 61.035Hz；frf = freq_Hz * 524288 / 32000000 = freq_MHz * 16384 */
    frf = (uint32_t)((double)freq_mhz * 1000000.0 * 524288.0 / 32000000.0);
    TileMCU_Ra_01_WriteReg(0x01, 0x80); /* SLEEP + LoRa */
    TileMCU_Ra_01_WriteReg(0x06, (uint8_t)((frf >> 16) & 0xFF));
    TileMCU_Ra_01_WriteReg(0x07, (uint8_t)((frf >> 8) & 0xFF));
    TileMCU_Ra_01_WriteReg(0x08, (uint8_t)(frf & 0xFF));
    if (bw_khz >= 500) bw_code = 9; else if (bw_khz >= 250) bw_code = 8; else if (bw_khz >= 125) bw_code = 7; else bw_code = 6;
    if (sf < 6) sf = 6;
    if (sf > 12) sf = 12;
    /* 2026-12-26 核对 SX1276 DS Table 58 + RadioLib SX127x：以下寄存器地址与取值均正确，此处仅补充注释：
       0x1D=BW+CR(CR左移1,bit0显式头), 0x1E=SF+CRC, 0x1F=SymbTimeout, 0x26=ModemConfig3(bit3=LDRO,bit2=AGC),
       0x31=DetectOptimize(0x43), 0x33=InvertIQ(0x27=标准), 0x37=DetectionThreshold(0x0A), 0x39=SyncWord */
    TileMCU_Ra_01_WriteReg(0x1D, (uint8_t)((bw_code << 4) | ((cr & 0x07) << 1))); /* BW + CR + 显式头 */
    TileMCU_Ra_01_WriteReg(0x1E, (uint8_t)(((sf & 0x0F) << 4) | (TileMCU_Ra_01_g_crc ? 0x04 : 0x00))); /* SF + CRC */
    TileMCU_Ra_01_WriteReg(0x1F, 0xFF); /* RegSymbTimeoutLsb（连续接收不用，保留初值） */
    TileMCU_Ra_01_WriteReg(0x26, ((1u << sf) >= 16u * (unsigned)bw_khz) ? 0x0C : 0x04); /* updated 2026-12-26: AGC自动增益+LDRO(bit3);LDRO=2^SF/BW>16ms, 依据 SX1276 DS §4.1.1 */
    TileMCU_Ra_01_WriteReg(0x31, 0x43); /* RegDetectOptimize：SF7~12 推荐值 0x43 */
    TileMCU_Ra_01_WriteReg(0x33, 0x27); /* RegInvertIQ：0x27 = 标准 IQ（非反相） */
    TileMCU_Ra_01_WriteReg(0x37, 0x0A); /* RegDetectionThreshold：0x0A */
    TileMCU_Ra_01_WriteReg(0x39, TileMCU_Ra_01_g_sync); /* RegSyncWord：0x12 私有网络 / 0x34 公共网络 */
    TileMCU_Ra_01_WriteReg(0x20, (uint8_t)((TileMCU_Ra_01_g_preamble >> 8) & 0xFF)); /* RegPreambleMsb */
    TileMCU_Ra_01_WriteReg(0x21, (uint8_t)(TileMCU_Ra_01_g_preamble & 0xFF)); /* RegPreambleLsb */
    if (power_dbm > 20) power_dbm = 20;
    if (power_dbm < 2) power_dbm = 2;
    TileMCU_Ra_01_WriteReg(0x09, (uint8_t)(0x80 | (power_dbm - 2))); /* PA_BOOST */
    /* updated 2026-12-26: PaDac=0x87 仅供 +20dBm 档；20dBm 以下用 0x84 降低 PA 电流。依据 SX1276 DS §5.4.4 */
    TileMCU_Ra_01_WriteReg(0x4D, (power_dbm >= 20) ? 0x87 : 0x84); /* PaDac：+20dBm 高功率 / 常规档 */
    TileMCU_Ra_01_WriteReg(0x0C, 0x23); /* LNA 最大增益 */
    TileMCU_Ra_01_WriteReg(0x12, 0xFF); /* 清中断 */
    TileMCU_Ra_01_WriteReg(0x01, 0x81); /* STANDBY + LoRa */
    TileMCU_Ra_01_g_rx_continuous = 0;
}

static void TileMCU_Ra_01_LoraStartReceive(int timeout_ms)
{
    if (timeout_ms <= 0 && TileMCU_Ra_01_g_rx_continuous) {
        /* 已处于持续接收：直接复用，禁止反复切模式制造收包盲区 */
        return;
    }
    TileMCU_Ra_01_WriteReg(0x12, 0xFF);
    TileMCU_Ra_01_g_rx_wait = (timeout_ms > 0) ? timeout_ms : 0; /* 0=持续阻塞等待，直到 RxDone */
    TileMCU_Ra_01_g_rx_continuous = (timeout_ms <= 0) ? 1 : 0;
    /* SX127x 使用连续接收，由软件轮询超时；避免 RegSymbTimeout 配置错误导致收不到包 */
    TileMCU_Ra_01_WriteReg(0x01, 0x85); /* RX continuous + LoRa */
}

static int TileMCU_Ra_01_LoRaCAD(int timeout_ms)
{
    uint8_t irq;
    int waited = 0;
    if (timeout_ms <= 0) timeout_ms = 20;
    TileMCU_Ra_01_g_rx_continuous = 0;
    TileMCU_Ra_01_WriteReg(0x12, 0xFF);
    TileMCU_Ra_01_WriteReg(0x01, 0x87); /* LoRa CAD 模式 */
    while (waited < timeout_ms) {
        irq = TileMCU_Ra_01_ReadReg(0x12);
        if (irq & 0x04) { /* CadDone */
            int detected = (irq & 0x01) ? 1 : 0; /* CadDetected */
            TileMCU_Ra_01_WriteReg(0x12, 0xFF);
            TileMCU_Ra_01_WriteReg(0x01, 0x81); /* 回到待机 */
            return detected;
        }
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_01_WriteReg(0x12, 0xFF);
    TileMCU_Ra_01_WriteReg(0x01, 0x81);
    return 0; /* 超时：信道空闲 */
}

static void TileMCU_Ra_01_LoRaSleep(int sleep)
{
    TileMCU_Ra_01_g_rx_continuous = 0;
    TileMCU_Ra_01_WriteReg(0x01, sleep ? 0x80 : 0x81);
}

static void TileMCU_Ra_01_LoRaDeepSleep(int duration_ms)
{
    TileMCU_Ra_01_g_rx_continuous = 0;
    TileMCU_Ra_01_WriteReg(0x01, 0x80); /* SLEEP + LoRa 模式，最低功耗 */
    if (duration_ms > 0) bsp_delay_ms((unsigned)duration_ms);
}

static void TileMCU_Ra_01_LoRaWake(void)
{
    TileMCU_Ra_01_g_rx_continuous = 0;
    TileMCU_Ra_01_WriteReg(0x01, 0x81); /* STANDBY */
    bsp_delay_ms(2);
}

static void TileMCU_Ra_01_LoRaReadSignal(int *rssi_dbm, int *snr_db)
{
    int snr = (int)((int8_t)TileMCU_Ra_01_ReadReg(0x19)) / 4;
    int raw = (int)TileMCU_Ra_01_ReadReg(0x1A);
    int offset = (TileMCU_Ra_01_g_freq < 525.0f) ? -164 : -157;
    int val = offset + raw + (raw >> 4);
    if (snr < 0) val += snr;
    TileMCU_Ra_01_g_snr = snr;
    TileMCU_Ra_01_g_rssi = val;
    if (rssi_dbm) *rssi_dbm = val;
    if (snr_db) *snr_db = snr;
}

static void TileMCU_Ra_01_Send(const uint8_t *data, int len)
{
    uint8_t irq;
    int i, waited = 0;
    if (!data || len <= 0) return;
    if (len > 255) len = 255;
    TileMCU_Ra_01_g_rx_continuous = 0;
    TileMCU_Ra_01_WriteReg(0x01, 0x81); /* STANDBY + LoRa */
    /* updated 2026-12-26: 发包前用 RegFifoAddrPtr(0x0D) 指向 TxBase(0)，避免沿用上次读取指针。依据 SX1276 DS + RadioLib startTransmit */
    TileMCU_Ra_01_WriteReg(0x0D, 0x00); /* FifoAddrPtr = TxBase */
    TileMCU_Ra_01_WriteReg(0x0E, 0x00); /* FifoTxBaseAddr */
    TileMCU_Ra_01_Cs(0);
    TileMCU_Ra_01_SpiXfer(0x80); /* FIFO 写 */
    for (i = 0; i < len; ++i) TileMCU_Ra_01_SpiXfer(data[i]);
    TileMCU_Ra_01_Cs(1);
    TileMCU_Ra_01_WriteReg(0x22, (uint8_t)len); /* PayloadLength */
    TileMCU_Ra_01_WriteReg(0x12, 0xFF); /* 清中断 */
    TileMCU_Ra_01_WriteReg(0x01, 0x83); /* TX + LoRa */
    while (waited < 2000) {
        irq = TileMCU_Ra_01_ReadReg(0x12);
        if (irq & 0x08) break; /* TxDone（IRQ bit3） */
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_01_WriteReg(0x12, 0xFF);
    TileMCU_Ra_01_WriteReg(0x01, 0x81); /* 回到待机 */
}

static void TileMCU_Ra_01_SendText(const char *text)
{
    if (text) TileMCU_Ra_01_Send((const uint8_t *)text, (int)strlen(text));
}

static void TileMCU_Ra_01_IrqHandler(void)
{
    uint8_t flags = TileMCU_Ra_01_ReadReg(0x12);
    if (flags & 0x40) {
        int r = -120, s = 0;
        TileMCU_Ra_01_LoRaReadSignal(&r, &s);
    }
    TileMCU_Ra_01_WriteReg(0x12, 0xFF);
    if (TileMCU_Ra_01_g_on_event) TileMCU_Ra_01_g_on_event();
    if ((flags & 0x40) && TileMCU_Ra_01_g_on_receive) TileMCU_Ra_01_g_on_receive();
}

static int TileMCU_Ra_01_Receive(uint8_t *buf, int max_len)
{
    uint8_t irq;
    int len = 0, i, waited = 0, grace = 0;
    if (!buf || max_len <= 0) return 0;
    irq = TileMCU_Ra_01_ReadReg(0x12);
    while (!(irq & (0x40 | 0x80)) && (TileMCU_Ra_01_g_rx_wait == 0 || waited < TileMCU_Ra_01_g_rx_wait)) {
        bsp_delay_ms(1);
        waited++;
        irq = TileMCU_Ra_01_ReadReg(0x12);
    }
    if (!(irq & 0x40) && !(irq & 0x80) && (irq & 0x10)) {
        /* 软件等待到期但已检测到有效包头（ValidHeader）：宽限收完，避免掐断在飞的包 */
        grace = TileMCU_Ra_01_g_rx_grace;
        while (!(irq & (0x40 | 0x80)) && grace > 0) {
            bsp_delay_ms(1);
            grace--;
            irq = TileMCU_Ra_01_ReadReg(0x12);
        }
    }
    if (!(irq & 0x40)) {
        if (irq & 0x80) {
            TileMCU_Ra_01_WriteReg(0x12, 0xFF);
            TileMCU_Ra_01_g_rx_continuous = 0; /* 硬件超时已退出 RX，下次重新进入 */
        }
        return 0; /* RxDone（IRQ bit6） */
    }
    len = (int)TileMCU_Ra_01_ReadReg(0x13); /* RxNbBytes */
    /* updated 2026-12-26: RxDone 后先读 RegFifoRxCurrentAddr(0x10) 写入 RegFifoAddrPtr(0x0D) 再突发读 RegFifo。依据 SX1276 DS §5.5.3 + RadioLib readData */
    TileMCU_Ra_01_WriteReg(0x0D, TileMCU_Ra_01_ReadReg(0x10)); /* FifoAddrPtr = FifoRxCurrentAddr */
    if (len > max_len) len = max_len;
    TileMCU_Ra_01_Cs(0);
    TileMCU_Ra_01_SpiXfer(0x00); /* FIFO 读 */
    for (i = 0; i < len; ++i) buf[i] = TileMCU_Ra_01_SpiXfer(0x00);
    TileMCU_Ra_01_Cs(1);
    TileMCU_Ra_01_WriteReg(0x12, 0xFF);
    if (TileMCU_Ra_01_g_on_event) TileMCU_Ra_01_g_on_event();
    if (TileMCU_Ra_01_g_on_receive) TileMCU_Ra_01_g_on_receive();
    if (irq & 0x20) return 0; /* CRC 错当作丢包 */
    return len;
}

static void TileMCU_Ra_01_OnReceive(TileMCU_Ra_01_Callback handler)
{
    TileMCU_Ra_01_g_on_receive = handler;
    bsp_exti_attach(TileMCU_Ra_01_g_irq, BSP_EDGE_RISING, TileMCU_Ra_01_IrqHandler);
}

static void TileMCU_Ra_01_OnEvent(int event, TileMCU_Ra_01_Callback handler)
{
    TileMCU_Ra_01_g_on_event = handler;
    TileMCU_Ra_01_g_event = event;
    bsp_exti_attach(TileMCU_Ra_01_g_irq, BSP_EDGE_RISING, TileMCU_Ra_01_IrqHandler);
    (void)TileMCU_Ra_01_g_event;
}

static void TileMCU_Ra_01_Command(const char *cmd)
{
    unsigned reg = 0, val = 0;
    if (!cmd) return;
    if (sscanf(cmd, "0x%x=0x%x", &reg, &val) == 2 || sscanf(cmd, "%u=%u", &reg, &val) == 2) {
        TileMCU_Ra_01_WriteReg((uint8_t)reg, (uint8_t)val);
    } else {
        TileMCU_Ra_01_SendText(cmd);
    }
}

/* ---- LoRaWAN 参数与收发（工程占位示例：把 EUI 平铺成裸 LoRa 帧，非真实 LoRaWAN MAC；生产请接协议栈或 AT 模组） ---- */
static char TileMCU_Ra_01_g_region[8] = "CN470";
static int TileMCU_Ra_01_g_activation = 1;
static char TileMCU_Ra_01_g_dev_eui[17] = "0011223344556677";
static char TileMCU_Ra_01_g_join_eui[17] = "70B3D57ED0000000";
static char TileMCU_Ra_01_g_app_key[33] = "00000000000000000000000000000000";
static char TileMCU_Ra_01_g_dev_addr[9] = "26011BDA";
static char TileMCU_Ra_01_g_nwk_skey[33] = "";
static char TileMCU_Ra_01_g_app_skey[33] = "";
static int TileMCU_Ra_01_g_adr = 1;
static char TileMCU_Ra_01_g_dr[16] = "ADAPTIVE";

static void TileMCU_Ra_01_LoRaWANConfig(const char *region, int activation, const char *dev_eui, const char *join_eui, const char *app_key, const char *dev_addr, const char *nwk_skey, const char *app_skey, int adr_on, const char *data_rate)
{
    if (region) { strncpy(TileMCU_Ra_01_g_region, region, sizeof(TileMCU_Ra_01_g_region)-1); TileMCU_Ra_01_g_region[sizeof(TileMCU_Ra_01_g_region)-1] = 0; }
    TileMCU_Ra_01_g_activation = activation;
    if (dev_eui) { strncpy(TileMCU_Ra_01_g_dev_eui, dev_eui, sizeof(TileMCU_Ra_01_g_dev_eui)-1); }
    if (join_eui) { strncpy(TileMCU_Ra_01_g_join_eui, join_eui, sizeof(TileMCU_Ra_01_g_join_eui)-1); }
    if (app_key) { strncpy(TileMCU_Ra_01_g_app_key, app_key, sizeof(TileMCU_Ra_01_g_app_key)-1); }
    if (dev_addr) { strncpy(TileMCU_Ra_01_g_dev_addr, dev_addr, sizeof(TileMCU_Ra_01_g_dev_addr)-1); }
    if (nwk_skey) { strncpy(TileMCU_Ra_01_g_nwk_skey, nwk_skey, sizeof(TileMCU_Ra_01_g_nwk_skey)-1); }
    if (app_skey) { strncpy(TileMCU_Ra_01_g_app_skey, app_skey, sizeof(TileMCU_Ra_01_g_app_skey)-1); }
    TileMCU_Ra_01_g_adr = adr_on;
    if (data_rate) { strncpy(TileMCU_Ra_01_g_dr, data_rate, sizeof(TileMCU_Ra_01_g_dr)-1); }
    TileMCU_Ra_01_LoraConfig((TileMCU_Ra_01_g_region[0] == 'E') ? 868.0f : ((TileMCU_Ra_01_g_region[0] == 'U') ? 915.0f : 470.3f), 125, 9, 1, 17, 0x34, 1, 8);
}

static int TileMCU_Ra_01_LoRaWANJoin(int timeout_ms)
{
    uint8_t frame[23];
    int i, len = 0;
    if (timeout_ms <= 0) timeout_ms = 10000;
    if (TileMCU_Ra_01_g_activation == 1) {
        frame[len++] = 0x00;
        for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_01_g_join_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
        for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_01_g_dev_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
        frame[len++] = (uint8_t)(timeout_ms & 0xFF);
        frame[len++] = (uint8_t)((timeout_ms >> 8) & 0xFF);
        for (i = 0; i < 4; ++i) frame[len++] = 0x00;
    } else {
        unsigned addr = 0; sscanf(TileMCU_Ra_01_g_dev_addr, "%x", &addr);
        frame[len++] = 0x00;
        frame[len++] = (uint8_t)(addr & 0xFF);
        frame[len++] = (uint8_t)((addr >> 8) & 0xFF);
        frame[len++] = (uint8_t)((addr >> 16) & 0xFF);
        frame[len++] = (uint8_t)((addr >> 24) & 0xFF);
        frame[len++] = 0x00;
        frame[len++] = 0x00;
        frame[len++] = 0x00;
    }
    TileMCU_Ra_01_Send(frame, len);
    TileMCU_Ra_01_LoraStartReceive(timeout_ms);
    return TileMCU_Ra_01_ReadReg(0x12) != 0 ? 1 : 0;
}

static int TileMCU_Ra_01_LoRaWANSendText(const char *text, int port, int confirmed)
{
    uint8_t frame[255];
    int len = 0, n = text ? (int)strlen(text) : 0;
    if (n > 240) n = 240;
    frame[len++] = confirmed ? 0x80 : 0x40;
    frame[len++] = (uint8_t)(port & 0xFF);
    if (n > 0) memcpy(frame + len, text, (size_t)n);
    len += n;
    TileMCU_Ra_01_Send(frame, len);
    TileMCU_Ra_01_LoraStartReceive(3000);
    return 1;
}

static int TileMCU_Ra_01_LoRaWANReceive(uint8_t *buf, int max_len)
{
    return TileMCU_Ra_01_Receive(buf, max_len);
}


#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
#endif /* BSP_DRIVER_RA_01_H */
