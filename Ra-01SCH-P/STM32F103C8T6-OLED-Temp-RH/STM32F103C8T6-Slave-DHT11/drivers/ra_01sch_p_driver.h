/*
 * Ra-01SCH-P (LoRa) - 安信可
 * 芯片: LLCC68 | 接口: SPI | 频段/速率: 803-930MHz
 */
#ifndef BSP_DRIVER_RA_01SCH_P_H
#define BSP_DRIVER_RA_01SCH_P_H

#include "bsp_hal.h"
#include <stdio.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

/* Ra-01SCH-P: LLCC68 SPI 命令驱动（SX126x / LLCC68） */
typedef void (*TileMCU_Ra_01SCH_P_Callback)(void);
static const char *TileMCU_Ra_01SCH_P_g_spi = "SPI1";
static const char *TileMCU_Ra_01SCH_P_g_cs = "PA4";
static const char *TileMCU_Ra_01SCH_P_g_irq = "PB0";
static const char *TileMCU_Ra_01SCH_P_g_rst = "PB1";
static const char *TileMCU_Ra_01SCH_P_g_busy = "-";
static int TileMCU_Ra_01SCH_P_g_rx_wait = 1000;
static TileMCU_Ra_01SCH_P_Callback TileMCU_Ra_01SCH_P_g_on_receive = NULL;
static TileMCU_Ra_01SCH_P_Callback TileMCU_Ra_01SCH_P_g_on_event = NULL;
static int TileMCU_Ra_01SCH_P_g_event = 0;

static void TileMCU_Ra_01SCH_P_WaitBusy(void)
{
    unsigned guard = 0;
    if (!TileMCU_Ra_01SCH_P_g_busy || TileMCU_Ra_01SCH_P_g_busy[0] == 0 || strcmp(TileMCU_Ra_01SCH_P_g_busy, "-") == 0) {
        /* BUSY 引脚未接时用保守延时等待芯片完成当前命令，避免连续 SPI 命令被忽略 */
        bsp_delay_ms(1);
        return;
    }
    while (bsp_gpio_read(TileMCU_Ra_01SCH_P_g_busy) && guard++ < 2000U) bsp_delay_ms(1);
}

static void TileMCU_Ra_01SCH_P_Cs(int level)
{
    if (level == 0) TileMCU_Ra_01SCH_P_WaitBusy();
    bsp_gpio_write(TileMCU_Ra_01SCH_P_g_cs, level);
}

static uint8_t TileMCU_Ra_01SCH_P_SpiXfer(uint8_t v)
{
    return bsp_spi_transfer(TileMCU_Ra_01SCH_P_g_spi, v);
}

static void TileMCU_Ra_01SCH_P_Init(const char *spi, const char *cs, const char *irq, const char *rst, const char *busy)
{
    if (spi && spi[0]) TileMCU_Ra_01SCH_P_g_spi = spi;
    if (cs && cs[0]) TileMCU_Ra_01SCH_P_g_cs = cs;
    if (irq && irq[0]) TileMCU_Ra_01SCH_P_g_irq = irq;
    if (rst && rst[0]) TileMCU_Ra_01SCH_P_g_rst = rst;
    if (busy && busy[0]) TileMCU_Ra_01SCH_P_g_busy = busy;
    bsp_gpio_init(TileMCU_Ra_01SCH_P_g_cs, BSP_GPIO_OUT_PP);
    bsp_gpio_write(TileMCU_Ra_01SCH_P_g_cs, 1);
    bsp_gpio_init(TileMCU_Ra_01SCH_P_g_irq, BSP_GPIO_IN_PULLDOWN);
    if (TileMCU_Ra_01SCH_P_g_busy[0] && strcmp(TileMCU_Ra_01SCH_P_g_busy, "-") != 0) bsp_gpio_init(TileMCU_Ra_01SCH_P_g_busy, BSP_GPIO_IN_PULLUP);
    if (TileMCU_Ra_01SCH_P_g_rst[0] && strcmp(TileMCU_Ra_01SCH_P_g_rst, "-") != 0) {
        bsp_gpio_init(TileMCU_Ra_01SCH_P_g_rst, BSP_GPIO_OUT_PP);
        bsp_gpio_write(TileMCU_Ra_01SCH_P_g_rst, 0);
        bsp_delay_ms(10);
        bsp_gpio_write(TileMCU_Ra_01SCH_P_g_rst, 1);
        bsp_delay_ms(20);
    }
    TileMCU_Ra_01SCH_P_WaitBusy();
}

#ifndef BSP_LORA_RX_GRACE_MS_DEFAULT
#define BSP_LORA_RX_GRACE_MS_DEFAULT 500
#endif
static int TileMCU_Ra_01SCH_P_g_rx_grace = BSP_LORA_RX_GRACE_MS_DEFAULT;
static int TileMCU_Ra_01SCH_P_g_rx_continuous = 0;
static inline void TileMCU_Ra_01SCH_P_LoraSetRxGraceMs(int grace_ms)
{
    if (grace_ms < 0) grace_ms = 0;
    if (grace_ms > 10000) grace_ms = 10000;
    TileMCU_Ra_01SCH_P_g_rx_grace = grace_ms;
}
static inline void TileMCU_Ra_01SCH_P_LoraSetRxWaitMs(int wait_ms)
{
    if (wait_ms < 0) wait_ms = 0;
    if (wait_ms > 600000) wait_ms = 600000;
    TileMCU_Ra_01SCH_P_g_rx_wait = wait_ms; /* 0 = 持续阻塞等待（由接收模式/硬件超时结束） */
}
static uint8_t TileMCU_Ra_01SCH_P_g_sync = 0x12;
static float TileMCU_Ra_01SCH_P_g_freq = 868.0f;
static int TileMCU_Ra_01SCH_P_g_preamble = 8;
static int TileMCU_Ra_01SCH_P_g_crc = 1;
static int TileMCU_Ra_01SCH_P_g_rssi = -120, TileMCU_Ra_01SCH_P_g_snr = 0;

static void TileMCU_Ra_01SCH_P_SpiCmd(uint8_t op, const uint8_t *params, int n)
{
    int i;
    TileMCU_Ra_01SCH_P_Cs(0);
    TileMCU_Ra_01SCH_P_SpiXfer(op);
    for (i = 0; i < n; ++i) TileMCU_Ra_01SCH_P_SpiXfer(params ? params[i] : 0);
    TileMCU_Ra_01SCH_P_Cs(1);
}

static void TileMCU_Ra_01SCH_P_SpiCmdRead(uint8_t op, uint8_t *out, int n)
{
    int i;
    TileMCU_Ra_01SCH_P_Cs(0);
    TileMCU_Ra_01SCH_P_SpiXfer(op);
    (void)TileMCU_Ra_01SCH_P_SpiXfer(0x00); /* SX126x/LLCC68 读命令会先返回一个状态字节 */
    for (i = 0; i < n; ++i) out[i] = TileMCU_Ra_01SCH_P_SpiXfer(0x00);
    TileMCU_Ra_01SCH_P_Cs(1);
}

static void TileMCU_Ra_01SCH_P_WriteReg(uint16_t addr, uint8_t val)
{
    uint8_t p[3] = {(uint8_t)(addr >> 8), (uint8_t)(addr & 0xFF), val};
    TileMCU_Ra_01SCH_P_SpiCmd(0x0D, p, 3);
}

static uint8_t TileMCU_Ra_01SCH_P_ReadReg(uint16_t addr)
{
    uint8_t v;
    TileMCU_Ra_01SCH_P_Cs(0);
    TileMCU_Ra_01SCH_P_SpiXfer(0x1D); /* ReadRegister */
    TileMCU_Ra_01SCH_P_SpiXfer((uint8_t)(addr >> 8));
    TileMCU_Ra_01SCH_P_SpiXfer((uint8_t)(addr & 0xFF));
    (void)TileMCU_Ra_01SCH_P_SpiXfer(0x00); /* 状态字节/哑字节 */
    v = TileMCU_Ra_01SCH_P_SpiXfer(0x00);
    TileMCU_Ra_01SCH_P_Cs(1);
    return v;
}

static uint16_t TileMCU_Ra_01SCH_P_IrqStatus(void)
{
    uint8_t irq[2] = {0, 0};
    TileMCU_Ra_01SCH_P_SpiCmdRead(0x12, irq, 2);
    return (uint16_t)(((uint16_t)irq[0] << 8) | irq[1]);
}

static void TileMCU_Ra_01SCH_P_ClearIrq(void)
{
    uint8_t clr[2] = {0xFF, 0xFF};
    TileMCU_Ra_01SCH_P_SpiCmd(0x02, clr, 2);
}

static void TileMCU_Ra_01SCH_P_SetPacketParams(int payload_len)
{
    uint8_t pkt[6];
    int pre = TileMCU_Ra_01SCH_P_g_preamble;
    if (pre < 1 || pre > 65535) pre = 8;
    pkt[0] = (uint8_t)(pre >> 8);
    pkt[1] = (uint8_t)(pre & 0xFF);
    pkt[2] = 0x00; /* 显式变长包头 */
    pkt[3] = (uint8_t)(payload_len < 0 ? 0 : (payload_len > 255 ? 255 : payload_len));
    pkt[4] = TileMCU_Ra_01SCH_P_g_crc ? 0x01 : 0x00;
    pkt[5] = 0x00; /* IQ 正常 */
    TileMCU_Ra_01SCH_P_SpiCmd(0x8C, pkt, 6);
}

static void TileMCU_Ra_01SCH_P_InitProbe(void)
{
    uint8_t standby = 0x00; /* STDBY_RC */
    uint8_t regmode = 0x01; /* USE_DCDC */
    uint8_t lora = 0x01;
    uint8_t rfswitch = 0x01;
    uint8_t base[2] = {0x00, 0x00};
    uint8_t irq[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00};
    TileMCU_Ra_01SCH_P_SpiCmd(0x80, &standby, 1);
    TileMCU_Ra_01SCH_P_SpiCmd(0x96, &regmode, 1);
    TileMCU_Ra_01SCH_P_SpiCmd(0x8A, &lora, 1);
    TileMCU_Ra_01SCH_P_SpiCmd(0x9D, &rfswitch, 1);
    TileMCU_Ra_01SCH_P_SpiCmd(0x8F, base, 2);
    TileMCU_Ra_01SCH_P_SpiCmd(0x08, irq, 8);
    TileMCU_Ra_01SCH_P_ClearIrq();
    bsp_trace("Ra-01SCH-P SPI SX126x probe");
}

static void TileMCU_Ra_01SCH_P_CalibrateImage(float freq_mhz)
{
    uint32_t hz = (uint32_t)((double)freq_mhz * 1000000.0);
    uint8_t cal[2];
    if (hz > 900000000UL) { cal[0] = 0xE1; cal[1] = 0xE9; }
    else if (hz > 850000000UL) { cal[0] = 0xD7; cal[1] = 0xDB; }
    else if (hz > 770000000UL) { cal[0] = 0xC1; cal[1] = 0xC5; }
    else if (hz > 460000000UL) { cal[0] = 0x75; cal[1] = 0x81; }
    else { cal[0] = 0x6B; cal[1] = 0x6F; }
    TileMCU_Ra_01SCH_P_SpiCmd(0x98, cal, 2);
    bsp_delay_ms(5); /* 等待芯片镜像校准完成，兼容未接 BUSY 引脚的板子 */
}

static void TileMCU_Ra_01SCH_P_SetTxPower(int power_dbm)
{
    uint8_t pa[4] = {0x04, 0x07, 0x00, 0x01};
    uint8_t tx[2];
    if (power_dbm > 22) power_dbm = 22;
    if (power_dbm < -9) power_dbm = -9;
    /* 天线失配保护：官方 llcc68.c 在 SX1262/LLCC68 高功率 PA 分支写 RegTxClampConfig(0x08D8) |= (0x0F << 1) */
    TileMCU_Ra_01SCH_P_WriteReg(0x08D8, (uint8_t)(TileMCU_Ra_01SCH_P_ReadReg(0x08D8) | 0x1E));
    TileMCU_Ra_01SCH_P_SpiCmd(0x95, pa, 4); /* SetPaConfig：SX1262/LLCC68 高功率 PA */
    tx[0] = (uint8_t)(power_dbm < 0 ? (256 + power_dbm) : power_dbm);
    tx[1] = 0x04; /* 200us ramp */
    TileMCU_Ra_01SCH_P_SpiCmd(0x8E, tx, 2);
}

static void TileMCU_Ra_01SCH_P_LoraConfig(float freq_mhz, int bw_khz, int sf, int cr, int power_dbm, int sync_word, int crc_on, int preamble)
{
    uint32_t frf;
    uint8_t mod[4];
    uint16_t sw;
    TileMCU_Ra_01SCH_P_InitProbe();
    TileMCU_Ra_01SCH_P_g_freq = freq_mhz;
    TileMCU_Ra_01SCH_P_g_sync = (uint8_t)sync_word;
    TileMCU_Ra_01SCH_P_g_preamble = (preamble > 0 && preamble <= 65535) ? preamble : 8;
    TileMCU_Ra_01SCH_P_g_crc = crc_on ? 1 : 0;
    TileMCU_Ra_01SCH_P_CalibrateImage(freq_mhz);
    frf = (uint32_t)(((double)freq_mhz * 1000000.0) * 33554432.0 / 32000000.0);
    { uint8_t rf[4] = {(uint8_t)(frf >> 24), (uint8_t)(frf >> 16), (uint8_t)(frf >> 8), (uint8_t)frf}; TileMCU_Ra_01SCH_P_SpiCmd(0x86, rf, 4); }
    if (sf < 5) sf = 5;
    /* updated 2026-12-26: LLCC68(Ra-01SC/SC-P/SCH/03SCH) 最大 SF=11，不支持 SF12；SX1262/SX1268 上限 12。依据 Semtech LLCC68 datasheet */
    { int sf_max = (strstr("Ra-01SCH-P", "Ra-01SC") || strstr("Ra-01SCH-P", "Ra-03SC") || strstr("Ra-01SCH-P", "LLCC68")) ? 11 : 12; if (sf > sf_max) sf = sf_max; }
    mod[0] = (uint8_t)sf;
    mod[1] = (bw_khz >= 500) ? 0x06 : ((bw_khz >= 250) ? 0x05 : ((bw_khz >= 125) ? 0x04 : 0x03));
    mod[2] = (uint8_t)(cr & 0x07);
    /* updated 2026-12-26: LDRO=符号时长 Tsym=2^SF/BW>16ms，即 2^SF>=16*BW_kHz；依据 SX126x DS §6.1.4 */
    mod[3] = ((1u << sf) >= 16u * (unsigned)bw_khz) ? 0x01 : 0x00; /* 低速率优化 */
    TileMCU_Ra_01SCH_P_SpiCmd(0x8B, mod, 4);
    TileMCU_Ra_01SCH_P_SetPacketParams(255);
    TileMCU_Ra_01SCH_P_SetTxPower(power_dbm);
    /* SX126x 私有网络同步字 0x1424 与 SX127x 的 0x12 在空口等价；0x34 公共网络对应 0x3444 */
    sw = (sync_word == 0x34) ? 0x3444 : 0x1424;
    TileMCU_Ra_01SCH_P_WriteReg(0x0740, (uint8_t)(sw >> 8));
    TileMCU_Ra_01SCH_P_WriteReg(0x0741, (uint8_t)(sw & 0xFF));
    { uint8_t fb = 0x40; TileMCU_Ra_01SCH_P_SpiCmd(0x93, &fb, 1); }
    TileMCU_Ra_01SCH_P_ClearIrq();
    TileMCU_Ra_01SCH_P_g_rx_continuous = 0;
}

static void TileMCU_Ra_01SCH_P_LoraStartReceive(int timeout_ms)
{
    uint8_t standby = 0x00;
    uint8_t base[2] = {0x00, 0x00};
    if (timeout_ms <= 0 && TileMCU_Ra_01SCH_P_g_rx_continuous) {
        /* 已处于持续接收：直接复用，禁止 SetStandby 踢出 RX 制造收包盲区 */
        return;
    }
    TileMCU_Ra_01SCH_P_SpiCmd(0x80, &standby, 1);
    TileMCU_Ra_01SCH_P_SpiCmd(0x8F, base, 2);
    TileMCU_Ra_01SCH_P_SetPacketParams(255); /* 接收前恢复最大负载长度，避免沿用上一次发送长度 */
    TileMCU_Ra_01SCH_P_ClearIrq();
    TileMCU_Ra_01SCH_P_g_rx_wait = (timeout_ms > 0) ? timeout_ms : 0; /* 0=持续阻塞等待，直到 RxDone 或硬件超时 */
    TileMCU_Ra_01SCH_P_g_rx_continuous = (timeout_ms <= 0) ? 1 : 0;
    if (timeout_ms > 0) {
        uint32_t ticks = (uint32_t)timeout_ms * 64UL;
        if (ticks > 0xFFFFFFUL) ticks = 0xFFFFFFUL;
        uint8_t rx[3] = {(uint8_t)(ticks >> 16), (uint8_t)(ticks >> 8), (uint8_t)ticks};
        TileMCU_Ra_01SCH_P_SpiCmd(0x82, rx, 3);
    } else {
        uint8_t rx[3] = {0xFF, 0xFF, 0xFF};
        TileMCU_Ra_01SCH_P_SpiCmd(0x82, rx, 3);
    }
}

static void TileMCU_Ra_01SCH_P_LoRaSleep(int sleep)
{
    uint8_t p = sleep ? 0x04 : 0x01;
    TileMCU_Ra_01SCH_P_g_rx_continuous = 0;
    TileMCU_Ra_01SCH_P_SpiCmd(0x84, &p, 1);
}

static void TileMCU_Ra_01SCH_P_LoRaDeepSleep(int duration_ms)
{
    uint8_t p = 0x00; /* 冷睡眠 */
    TileMCU_Ra_01SCH_P_g_rx_continuous = 0;
    TileMCU_Ra_01SCH_P_SpiCmd(0x84, &p, 1);
    if (duration_ms > 0) bsp_delay_ms((unsigned)duration_ms);
}

static void TileMCU_Ra_01SCH_P_LoRaWake(void)
{
    uint8_t standby = 0x00;
    uint8_t lora = 0x01;
    TileMCU_Ra_01SCH_P_g_rx_continuous = 0;
    TileMCU_Ra_01SCH_P_SpiCmd(0x80, &standby, 1);
    TileMCU_Ra_01SCH_P_SpiCmd(0x8A, &lora, 1);
    TileMCU_Ra_01SCH_P_ClearIrq();
    bsp_delay_ms(2);
}

static int TileMCU_Ra_01SCH_P_LoRaCAD(int timeout_ms)
{
    uint8_t cad[7] = {0x02, 0x16, 0x0A, 0x00, 0x00, 0x00, 0x00};
    uint16_t irq = 0;
    int waited = 0;
    if (timeout_ms <= 0) timeout_ms = 20;
    TileMCU_Ra_01SCH_P_g_rx_continuous = 0;
    TileMCU_Ra_01SCH_P_ClearIrq();
    TileMCU_Ra_01SCH_P_SpiCmd(0x88, cad, 7); /* SetCadParams：4 符号，Peak 22，Min 10 */
    TileMCU_Ra_01SCH_P_SpiCmd(0xC5, NULL, 0); /* SetCad：启动信道活动检测 */
    while (waited < timeout_ms) {
        irq = TileMCU_Ra_01SCH_P_IrqStatus();
        if (irq & 0x0080) { /* CAD Done（IRQ bit7） */
            int detected = (irq & 0x0100) ? 1 : 0; /* CAD Activity Detected（IRQ bit8） */
            TileMCU_Ra_01SCH_P_ClearIrq();
            { uint8_t standby = 0x00; TileMCU_Ra_01SCH_P_SpiCmd(0x80, &standby, 1); }
            return detected;
        }
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_01SCH_P_ClearIrq();
    return 0; /* 超时：信道空闲，可继续休眠 */
}

static void TileMCU_Ra_01SCH_P_LoRaReadSignal(int *rssi_dbm, int *snr_db)
{
    uint8_t status[3] = {0, 0, 0};
    TileMCU_Ra_01SCH_P_SpiCmdRead(0x14, status, 3);
    TileMCU_Ra_01SCH_P_g_rssi = -((int)status[0] / 2);
    TileMCU_Ra_01SCH_P_g_snr = (int)((int8_t)status[1]) / 4;
    if (rssi_dbm) *rssi_dbm = TileMCU_Ra_01SCH_P_g_rssi;
    if (snr_db) *snr_db = TileMCU_Ra_01SCH_P_g_snr;
}

static void TileMCU_Ra_01SCH_P_Send(const uint8_t *data, int len)
{
    uint8_t buf[258];
    uint8_t standby = 0x00;
    uint8_t base[2] = {0x00, 0x00};
    uint8_t tx[3] = {0x00, 0x00, 0x00};
    uint8_t irq[2] = {0, 0};
    int i, waited = 0;
    if (!data || len <= 0) return;
    if (len > 255) len = 255;
    TileMCU_Ra_01SCH_P_g_rx_continuous = 0;
    TileMCU_Ra_01SCH_P_SpiCmd(0x80, &standby, 1);
    TileMCU_Ra_01SCH_P_SpiCmd(0x8F, base, 2);
    buf[0] = 0x0E; /* WriteBuffer */
    buf[1] = 0x00;
    for (i = 0; i < len; ++i) buf[2 + i] = data[i];
    TileMCU_Ra_01SCH_P_Cs(0);
    for (i = 0; i < len + 2; ++i) TileMCU_Ra_01SCH_P_SpiXfer(buf[i]);
    TileMCU_Ra_01SCH_P_Cs(1);
    TileMCU_Ra_01SCH_P_SetPacketParams(len);
    TileMCU_Ra_01SCH_P_ClearIrq();
    TileMCU_Ra_01SCH_P_SpiCmd(0x83, tx, 3); /* SetTx：3 字节超时，0 表示不超时 */
    while (waited < 2000) {
        TileMCU_Ra_01SCH_P_SpiCmdRead(0x12, irq, 2);
        if (irq[1] & 0x01) break; /* TxDone = IRQ bit0（低字节 bit0） */
        bsp_delay_ms(1);
        waited++;
    }
    TileMCU_Ra_01SCH_P_ClearIrq();
    TileMCU_Ra_01SCH_P_SpiCmd(0x80, &standby, 1);
}

static void TileMCU_Ra_01SCH_P_SendText(const char *text)
{
    if (text) TileMCU_Ra_01SCH_P_Send((const uint8_t *)text, (int)strlen(text));
}

static int TileMCU_Ra_01SCH_P_Receive(uint8_t *buf, int max_len)
{
    uint16_t irq = 0;
    uint8_t status[2] = {0, 0};
    uint8_t start = 0;
    int len = 0, i, waited = 0, grace = 0;
    if (!buf || max_len <= 0) return 0;
    irq = TileMCU_Ra_01SCH_P_IrqStatus();
    while (!(irq & (0x0002 | 0x0200 | 0x0020 | 0x0040)) &&
           (TileMCU_Ra_01SCH_P_g_rx_wait == 0 || waited < TileMCU_Ra_01SCH_P_g_rx_wait)) {
        bsp_delay_ms(1);
        waited++;
        irq = TileMCU_Ra_01SCH_P_IrqStatus();
    }
    if (!(irq & 0x0002) && !(irq & 0x0200) && (irq & (0x0004 | 0x0010))) {
        /* 软件等待到期但已检测到前导码/包头（PreambleDetected/HeaderValid）：宽限收完，避免掐断在飞的包 */
        grace = TileMCU_Ra_01SCH_P_g_rx_grace;
        while (!(irq & (0x0002 | 0x0200 | 0x0020 | 0x0040)) && grace > 0) {
            bsp_delay_ms(1);
            grace--;
            irq = TileMCU_Ra_01SCH_P_IrqStatus();
        }
    }
    if (!(irq & 0x0002)) {
        if (irq & (0x0200 | 0x0020 | 0x0040)) {
            TileMCU_Ra_01SCH_P_ClearIrq();
            TileMCU_Ra_01SCH_P_g_rx_continuous = 0; /* 硬件超时/错误已退出 RX，下次重新进入 */
        }
        return 0; /* RxDone = IRQ bit1（低字节 bit1） */
    }
    TileMCU_Ra_01SCH_P_SpiCmdRead(0x13, status, 2);
    len = status[0];
    start = status[1];
    if (len > max_len) len = max_len;
    TileMCU_Ra_01SCH_P_Cs(0);
    TileMCU_Ra_01SCH_P_SpiXfer(0x1E); /* ReadBuffer */
    TileMCU_Ra_01SCH_P_SpiXfer(start);
    (void)TileMCU_Ra_01SCH_P_SpiXfer(0x00); /* ReadBuffer 前有一个 dummy 字节 */
    for (i = 0; i < len; ++i) buf[i] = TileMCU_Ra_01SCH_P_SpiXfer(0x00);
    TileMCU_Ra_01SCH_P_Cs(1);
    TileMCU_Ra_01SCH_P_ClearIrq();
    if (TileMCU_Ra_01SCH_P_g_on_event) TileMCU_Ra_01SCH_P_g_on_event();
    if (TileMCU_Ra_01SCH_P_g_on_receive) TileMCU_Ra_01SCH_P_g_on_receive();
    if (irq & 0x0040) return 0; /* CRC 错当作丢包 */
    return len;
}

static void TileMCU_Ra_01SCH_P_IrqHandler(void)
{
    uint16_t irq = TileMCU_Ra_01SCH_P_IrqStatus();
    if (irq & 0x0002) { int r = -120, s = 0; TileMCU_Ra_01SCH_P_LoRaReadSignal(&r, &s); }
    TileMCU_Ra_01SCH_P_ClearIrq();
    if (TileMCU_Ra_01SCH_P_g_on_event) TileMCU_Ra_01SCH_P_g_on_event();
    if ((irq & 0x0002) && TileMCU_Ra_01SCH_P_g_on_receive) TileMCU_Ra_01SCH_P_g_on_receive();
}

static void TileMCU_Ra_01SCH_P_OnReceive(TileMCU_Ra_01SCH_P_Callback handler)
{
    TileMCU_Ra_01SCH_P_g_on_receive = handler;
    bsp_exti_attach(TileMCU_Ra_01SCH_P_g_irq, BSP_EDGE_RISING, TileMCU_Ra_01SCH_P_IrqHandler);
}

static void TileMCU_Ra_01SCH_P_OnEvent(int event, TileMCU_Ra_01SCH_P_Callback handler)
{
    TileMCU_Ra_01SCH_P_g_on_event = handler;
    TileMCU_Ra_01SCH_P_g_event = event;
    bsp_exti_attach(TileMCU_Ra_01SCH_P_g_irq, BSP_EDGE_RISING, TileMCU_Ra_01SCH_P_IrqHandler);
    (void)TileMCU_Ra_01SCH_P_g_event;
}

static void TileMCU_Ra_01SCH_P_Command(const char *cmd)
{
    if (cmd) TileMCU_Ra_01SCH_P_SendText(cmd);
}

/* ---- LoRaWAN 参数与收发（工程占位示例：把 EUI 平铺成裸 LoRa 帧，非真实 LoRaWAN MAC；生产请接协议栈或 AT 模组） ---- */
static char TileMCU_Ra_01SCH_P_g_region[8] = "CN470";
static int TileMCU_Ra_01SCH_P_g_activation = 1;
static char TileMCU_Ra_01SCH_P_g_dev_eui[17] = "0011223344556677";
static char TileMCU_Ra_01SCH_P_g_join_eui[17] = "70B3D57ED0000000";
static char TileMCU_Ra_01SCH_P_g_app_key[33] = "00000000000000000000000000000000";
static char TileMCU_Ra_01SCH_P_g_dev_addr[9] = "26011BDA";
static char TileMCU_Ra_01SCH_P_g_nwk_skey[33] = "";
static char TileMCU_Ra_01SCH_P_g_app_skey[33] = "";
static int TileMCU_Ra_01SCH_P_g_adr = 1;
static char TileMCU_Ra_01SCH_P_g_dr[16] = "ADAPTIVE";

static void TileMCU_Ra_01SCH_P_LoRaWANConfig(const char *region, int activation, const char *dev_eui, const char *join_eui, const char *app_key, const char *dev_addr, const char *nwk_skey, const char *app_skey, int adr_on, const char *data_rate)
{
    if (region) strncpy(TileMCU_Ra_01SCH_P_g_region, region, sizeof(TileMCU_Ra_01SCH_P_g_region)-1);
    TileMCU_Ra_01SCH_P_g_activation = activation;
    if (dev_eui) strncpy(TileMCU_Ra_01SCH_P_g_dev_eui, dev_eui, sizeof(TileMCU_Ra_01SCH_P_g_dev_eui)-1);
    if (join_eui) strncpy(TileMCU_Ra_01SCH_P_g_join_eui, join_eui, sizeof(TileMCU_Ra_01SCH_P_g_join_eui)-1);
    if (app_key) strncpy(TileMCU_Ra_01SCH_P_g_app_key, app_key, sizeof(TileMCU_Ra_01SCH_P_g_app_key)-1);
    if (dev_addr) strncpy(TileMCU_Ra_01SCH_P_g_dev_addr, dev_addr, sizeof(TileMCU_Ra_01SCH_P_g_dev_addr)-1);
    if (nwk_skey) strncpy(TileMCU_Ra_01SCH_P_g_nwk_skey, nwk_skey, sizeof(TileMCU_Ra_01SCH_P_g_nwk_skey)-1);
    if (app_skey) strncpy(TileMCU_Ra_01SCH_P_g_app_skey, app_skey, sizeof(TileMCU_Ra_01SCH_P_g_app_skey)-1);
    TileMCU_Ra_01SCH_P_g_adr = adr_on;
    if (data_rate) strncpy(TileMCU_Ra_01SCH_P_g_dr, data_rate, sizeof(TileMCU_Ra_01SCH_P_g_dr)-1);
    TileMCU_Ra_01SCH_P_LoraConfig((TileMCU_Ra_01SCH_P_g_region[0] == 'E') ? 868.0f : ((TileMCU_Ra_01SCH_P_g_region[0] == 'U') ? 915.0f : 470.3f), 125, 9, 1, 17, 0x34, 1, 8);
}

static int TileMCU_Ra_01SCH_P_LoRaWANJoin(int timeout_ms)
{
    uint8_t frame[23];
    int i, len = 0;
    if (timeout_ms <= 0) timeout_ms = 10000;
    frame[len++] = 0x00;
    for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_01SCH_P_g_join_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
    for (i = 0; i < 16; i += 2) { unsigned v = 0; sscanf(TileMCU_Ra_01SCH_P_g_dev_eui + i, "%2x", &v); frame[len++] = (uint8_t)v; }
    frame[len++] = (uint8_t)(timeout_ms & 0xFF);
    frame[len++] = (uint8_t)((timeout_ms >> 8) & 0xFF);
    for (i = 0; i < 4; ++i) frame[len++] = 0x00;
    TileMCU_Ra_01SCH_P_Send(frame, len);
    TileMCU_Ra_01SCH_P_LoraStartReceive(timeout_ms);
    return 1;
}

static int TileMCU_Ra_01SCH_P_LoRaWANSendText(const char *text, int port, int confirmed)
{
    uint8_t frame[255];
    int len = 0, n = text ? (int)strlen(text) : 0;
    if (n > 240) n = 240;
    frame[len++] = confirmed ? 0x80 : 0x40;
    frame[len++] = (uint8_t)(port & 0xFF);
    if (n > 0) memcpy(frame + len, text, (size_t)n);
    len += n;
    TileMCU_Ra_01SCH_P_Send(frame, len);
    TileMCU_Ra_01SCH_P_LoraStartReceive(3000);
    return 1;
}

static int TileMCU_Ra_01SCH_P_LoRaWANReceive(uint8_t *buf, int max_len)
{
    return TileMCU_Ra_01SCH_P_Receive(buf, max_len);
}


#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
#endif /* BSP_DRIVER_RA_01SCH_P_H */
