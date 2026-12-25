/*
 * bsp_stm32.c - STM32 HAL board support package.
 */
#if defined(BSP_FAMILY_F1)
#include "stm32f1xx_hal.h"
#elif defined(BSP_FAMILY_F4)
#include "stm32f4xx_hal.h"
#else
#error "BSP_FAMILY_F1 or BSP_FAMILY_F4 must be defined"
#endif

#include "bsp_hal.h"
#include "bsp_model_ids.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Interrupt handlers and HAL callbacks below are the real strong
 * implementations. The startup vector table and ST HAL callbacks are weak
 * defaults; declaring these weak as well made the linker keep the empty
 * startup handlers (and produced L6439W multiply-defined warnings). */
#define BSP_WEAK

static void bsp_pin_copy(char *dst, size_t cap, const char *src);

static void bsp_sb_add(char *dst, size_t cap, size_t *pos, const char *s)
{
    if (!dst || !pos || !s || cap == 0) return;
    while (*s && *pos + 1 < cap) {
        dst[(*pos)++] = *s++;
    }
    dst[*pos] = '\0';
}

static void bsp_sb_addc(char *dst, size_t cap, size_t *pos, char c)
{
    if (!dst || !pos || cap == 0) return;
    if (*pos + 1 < cap) {
        dst[(*pos)++] = c;
        dst[*pos] = '\0';
    }
}

static void bsp_sb_addint(char *dst, size_t cap, size_t *pos, int v)
{
    char tmp[12];
    int n = 0;
    unsigned u;
    if (!dst || !pos) return;
    if (v < 0) {
        bsp_sb_addc(dst, cap, pos, '-');
        u = (unsigned)(-(v + 1)) + 1u;
    } else {
        u = (unsigned)v;
    }
    if (u == 0) {
        bsp_sb_addc(dst, cap, pos, '0');
        return;
    }
    while (u > 0 && n < (int)sizeof(tmp)) {
        tmp[n++] = (char)('0' + (u % 10u));
        u /= 10u;
    }
    while (n > 0) bsp_sb_addc(dst, cap, pos, tmp[--n]);
}

#if defined(BSP_FAMILY_F1)
#ifndef GPIO_AF4_I2C1
#define GPIO_AF4_I2C1 4U
#define GPIO_AF5_SPI1 5U
#define GPIO_AF7_USART1 7U
#define GPIO_AF2_TIM3 2U
#define GPIO_AF1_TIM1 1U
#define GPIO_AF1_TIM2 2U
#endif
#endif

void SystemClock_Config(void);

/* ------------------------------------------------------------------------- */
/* Pin helpers                                                               */
/* ------------------------------------------------------------------------- */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    int index;
} bsp_pin_ref_t;

static int bsp_parse_pin(const char *name, bsp_pin_ref_t *out)
{
    char port;
    int pin = 0;
    const char *p;
    if (!name || !out || name[0] != 'P' || !name[1]) return 0;
    port = name[1];
    if (port >= 'a' && port <= 'z') port = (char)(port - 'a' + 'A');
    p = name + 2;
    if (*p < '0' || *p > '9') return 0;
    while (*p >= '0' && *p <= '9') {
        pin = pin * 10 + (*p - '0');
        p++;
    }
    if (pin < 0 || pin > 15) return 0;
    out->pin = (uint16_t)(1u << pin);
    out->index = 0;
    switch (port) {
    case 'A': out->port = GPIOA; out->index = 0; break;
    case 'B': out->port = GPIOB; out->index = 1; break;
    case 'C': out->port = GPIOC; out->index = 2; break;
#ifdef GPIOD
    case 'D': out->port = GPIOD; out->index = 3; break;
#endif
#ifdef GPIOE
    case 'E': out->port = GPIOE; out->index = 4; break;
#endif
#ifdef GPIOF
    case 'F': out->port = GPIOF; out->index = 5; break;
#endif
#ifdef GPIOG
    case 'G': out->port = GPIOG; out->index = 6; break;
#endif
    default: return 0;
    }
    return 1;
}

static int bsp_pin_number(uint16_t pin)
{
    int i;
    for (i = 0; i < 16; ++i) {
        if (pin == (uint16_t)(1u << i)) return i;
    }
    return 0;
}

static void bsp_gpio_clock_enable(int port_index)
{
    switch (port_index) {
    case 0: __HAL_RCC_GPIOA_CLK_ENABLE(); break;
    case 1: __HAL_RCC_GPIOB_CLK_ENABLE(); break;
    case 2: __HAL_RCC_GPIOC_CLK_ENABLE(); break;
#ifdef GPIOD
    case 3: __HAL_RCC_GPIOD_CLK_ENABLE(); break;
#endif
#ifdef GPIOE
    case 4: __HAL_RCC_GPIOE_CLK_ENABLE(); break;
#endif
#ifdef GPIOF
    case 5: __HAL_RCC_GPIOF_CLK_ENABLE(); break;
#endif
#ifdef GPIOG
    case 6: __HAL_RCC_GPIOG_CLK_ENABLE(); break;
#endif
    default: break;
    }
}

static void bsp_gpio_config_af(const char *pin_name, uint32_t mode, uint8_t af)
{
    bsp_pin_ref_t p;
    GPIO_InitTypeDef init;
    if (!bsp_parse_pin(pin_name, &p)) return;
    bsp_gpio_clock_enable(p.index);
    memset(&init, 0, sizeof(init));
    init.Pin = p.pin;
    init.Mode = mode;
    init.Pull = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_HIGH;
#if defined(BSP_FAMILY_F4)
    init.Alternate = af;
#else
    (void)af;
#endif
    HAL_GPIO_Init(p.port, &init);
}

/* ------------------------------------------------------------------------- */
/* System / time                                                             */
/* ------------------------------------------------------------------------- */
void bsp_trace(const char *msg)
{
    (void)msg;
}

BSP_WEAK void HAL_MspInit(void)
{
#if defined(BSP_FAMILY_F1)
    __HAL_RCC_AFIO_CLK_ENABLE();
#else
    __HAL_RCC_SYSCFG_CLK_ENABLE();
#endif
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
}

BSP_WEAK void SysTick_Handler(void)
{
    HAL_IncTick();
}

void bsp_platform_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
#ifdef GPIOD
    __HAL_RCC_GPIOD_CLK_ENABLE();
#endif
#ifdef GPIOE
    __HAL_RCC_GPIOE_CLK_ENABLE();
#endif
#ifdef GPIOF
    __HAL_RCC_GPIOF_CLK_ENABLE();
#endif
#ifdef GPIOG
    __HAL_RCC_GPIOG_CLK_ENABLE();
#endif
#if defined(BSP_FAMILY_F1)
    __HAL_RCC_AFIO_CLK_ENABLE();
#else
    __HAL_RCC_SYSCFG_CLK_ENABLE();
#endif
    __enable_irq();
}

void bsp_delay_ms(unsigned ms)
{
    HAL_Delay(ms);
}

unsigned bsp_millis(void)
{
    return HAL_GetTick();
}

/* ------------------------------------------------------------------------- */
/* GPIO / EXTI                                                               */
/* ------------------------------------------------------------------------- */
void bsp_gpio_init(const char *pin, const char *mode)
{
    bsp_pin_ref_t p;
    GPIO_InitTypeDef init;
    if (!bsp_parse_pin(pin, &p)) return;
    bsp_gpio_clock_enable(p.index);
    memset(&init, 0, sizeof(init));
    init.Pin = p.pin;
    init.Pull = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_HIGH;
    if (mode && strcmp(mode, BSP_GPIO_OUT_PP) == 0) {
        init.Mode = GPIO_MODE_OUTPUT_PP;
    } else if (mode && strcmp(mode, BSP_GPIO_OUT_OD) == 0) {
        init.Mode = GPIO_MODE_OUTPUT_OD;
    } else if (mode && strcmp(mode, BSP_GPIO_IN_PULLUP) == 0) {
        init.Mode = GPIO_MODE_INPUT;
        init.Pull = GPIO_PULLUP;
    } else if (mode && strcmp(mode, BSP_GPIO_IN_PULLDOWN) == 0) {
        init.Mode = GPIO_MODE_INPUT;
        init.Pull = GPIO_PULLDOWN;
    } else if (mode && strcmp(mode, BSP_GPIO_ANALOG) == 0) {
        init.Mode = GPIO_MODE_ANALOG;
    } else {
        init.Mode = GPIO_MODE_INPUT;
    }
    HAL_GPIO_Init(p.port, &init);
}

void bsp_gpio_write(const char *pin, int level)
{
    bsp_pin_ref_t p;
    if (!bsp_parse_pin(pin, &p)) return;
    HAL_GPIO_WritePin(p.port, p.pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void bsp_gpio_toggle(const char *pin)
{
    bsp_pin_ref_t p;
    if (!bsp_parse_pin(pin, &p)) return;
    HAL_GPIO_TogglePin(p.port, p.pin);
}

int bsp_gpio_read(const char *pin)
{
    bsp_pin_ref_t p;
    if (!bsp_parse_pin(pin, &p)) return 0;
    return HAL_GPIO_ReadPin(p.port, p.pin) == GPIO_PIN_SET ? 1 : 0;
}

static void (*g_exti_cb[16])(void);

void bsp_exti_attach(const char *pin, const char *edge, void (*handler)(void))
{
    bsp_pin_ref_t p;
    GPIO_InitTypeDef init;
    IRQn_Type irqn;
    int line;
    if (!bsp_parse_pin(pin, &p)) return;
    line = bsp_pin_number(p.pin);
    g_exti_cb[line] = handler;
    bsp_gpio_clock_enable(p.index);
    memset(&init, 0, sizeof(init));
    init.Pin = p.pin;
    init.Pull = GPIO_PULLUP;
    init.Speed = GPIO_SPEED_FREQ_HIGH;
    if (edge && strcmp(edge, BSP_EDGE_FALLING) == 0) {
        init.Mode = GPIO_MODE_IT_FALLING;
    } else if (edge && strcmp(edge, BSP_EDGE_BOTH) == 0) {
        init.Mode = GPIO_MODE_IT_RISING_FALLING;
    } else {
        init.Mode = GPIO_MODE_IT_RISING;
    }
    HAL_GPIO_Init(p.port, &init);
    if (line <= 4) irqn = (IRQn_Type)(EXTI0_IRQn + line);
    else if (line <= 9) irqn = EXTI9_5_IRQn;
    else irqn = EXTI15_10_IRQn;
    HAL_NVIC_SetPriority(irqn, 2, 0);
    HAL_NVIC_EnableIRQ(irqn);
}

BSP_WEAK void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    int i;
    for (i = 0; i < 16; ++i) {
        if ((GPIO_Pin & (uint16_t)(1u << i)) && g_exti_cb[i]) {
            g_exti_cb[i]();
        }
    }
}

BSP_WEAK void EXTI0_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0); }
BSP_WEAK void EXTI1_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1); }
BSP_WEAK void EXTI2_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2); }
BSP_WEAK void EXTI3_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); }
BSP_WEAK void EXTI4_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); }
BSP_WEAK void EXTI9_5_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_5);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_7);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_8);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_9);
}
BSP_WEAK void EXTI15_10_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_10);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_11);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_14);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_15);
}

/* ------------------------------------------------------------------------- */
/* UART + interrupt RX + AT command engine                                   */
/* ------------------------------------------------------------------------- */
#if defined(STM32F103xB) || defined(STM32F103x6)
#define BSP_UART_MAX 3   /* F103C8T6 仅 USART1/2/3，20KB RAM 下避免 UART 上下文占满内存 */
#else
#define BSP_UART_MAX 6
#endif
#define BSP_UART_RX_RING 512
#define BSP_UART_MAX_URC 6

typedef struct {
    char keyword[24];
    bsp_uart_rx_cb_t cb;
} bsp_urc_entry_t;

typedef struct {
    UART_HandleTypeDef handle;
    const char *name;
    int inited;
    int rx_armed;
    uint8_t rx_byte;
    uint8_t ring[BSP_UART_RX_RING];
    volatile uint16_t head;
    volatile uint16_t tail;
    bsp_uart_rx_cb_t rx_cb;
    bsp_urc_entry_t urc[BSP_UART_MAX_URC];
    int urc_count;
    char urc_line[128];
    int urc_len;
} bsp_uart_ctx_t;

static bsp_uart_ctx_t g_uart[BSP_UART_MAX];
static int g_uart_count;
static void bsp_uart_bus_default_pins(const char *bus, char *tx, char *rx);

static int bsp_uart_is_name(const char *instance, const char *name)
{
    return instance && strcmp(instance, name) == 0;
}

static const char *bsp_uart_canon_name(const char *name)
{
    if (bsp_uart_is_name(name, "USART1")) return "USART1";
    if (bsp_uart_is_name(name, "USART2")) return "USART2";
    if (bsp_uart_is_name(name, "USART3")) return "USART3";
    if (bsp_uart_is_name(name, "UART4")) return "UART4";
    if (bsp_uart_is_name(name, "UART5")) return "UART5";
    if (bsp_uart_is_name(name, "USART6")) return "USART6";
    return "USART1";
}

static bsp_uart_ctx_t *bsp_uart_ctx(const char *instance, int create)
{
    int i;
    const char *name = bsp_uart_canon_name((instance && instance[0]) ? instance : "USART1");
    for (i = 0; i < g_uart_count; ++i) {
        if (strcmp(g_uart[i].name, name) == 0) return &g_uart[i];
    }
    if (!create || g_uart_count >= BSP_UART_MAX) return NULL;
    memset(&g_uart[g_uart_count], 0, sizeof(g_uart[g_uart_count]));
    g_uart[g_uart_count].name = name;
    return &g_uart[g_uart_count++];
}

static USART_TypeDef *bsp_uart_instance(const char *name)
{
    if (bsp_uart_is_name(name, "USART2")) {
#ifdef USART2
        return USART2;
#else
        return USART1;
#endif
    }
    if (bsp_uart_is_name(name, "USART3")) {
#ifdef USART3
        return USART3;
#else
        return USART1;
#endif
    }
    if (bsp_uart_is_name(name, "UART4")) {
#ifdef UART4
        return UART4;
#else
        return USART1;
#endif
    }
    if (bsp_uart_is_name(name, "UART5")) {
#ifdef UART5
        return UART5;
#else
        return USART1;
#endif
    }
    if (bsp_uart_is_name(name, "USART6")) {
#ifdef USART6
        return USART6;
#else
        return USART1;
#endif
    }
    return USART1;
}

static void bsp_uart_clock(const char *name)
{
    if (bsp_uart_is_name(name, "USART2")) {
#ifdef USART2
        __HAL_RCC_USART2_CLK_ENABLE();
#endif
    } else if (bsp_uart_is_name(name, "USART3")) {
#ifdef USART3
        __HAL_RCC_USART3_CLK_ENABLE();
#endif
    } else if (bsp_uart_is_name(name, "UART4")) {
#ifdef UART4
        __HAL_RCC_UART4_CLK_ENABLE();
#endif
    } else if (bsp_uart_is_name(name, "UART5")) {
#ifdef UART5
        __HAL_RCC_UART5_CLK_ENABLE();
#endif
    } else if (bsp_uart_is_name(name, "USART6")) {
#ifdef USART6
        __HAL_RCC_USART6_CLK_ENABLE();
#endif
    } else {
        __HAL_RCC_USART1_CLK_ENABLE();
    }
}

static void bsp_uart_irq_enable(const char *name)
{
    if (bsp_uart_is_name(name, "USART2")) {
#ifdef USART2
        HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(USART2_IRQn);
#endif
#if defined(USART3) && defined(USART3_IRQn)
    } else if (bsp_uart_is_name(name, "USART3")) {
        HAL_NVIC_SetPriority(USART3_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(USART3_IRQn);
#endif
#if defined(UART4) && defined(UART4_IRQn)
    } else if (bsp_uart_is_name(name, "UART4")) {
        HAL_NVIC_SetPriority(UART4_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(UART4_IRQn);
#endif
#if defined(UART5) && defined(UART5_IRQn)
    } else if (bsp_uart_is_name(name, "UART5")) {
        HAL_NVIC_SetPriority(UART5_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(UART5_IRQn);
#endif
#if defined(USART6) && defined(USART6_IRQn)
    } else if (bsp_uart_is_name(name, "USART6")) {
        HAL_NVIC_SetPriority(USART6_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(USART6_IRQn);
#endif
    } else {
        HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(USART1_IRQn);
    }
}

static void bsp_uart_arm_rx(bsp_uart_ctx_t *ctx);

static void bsp_uart_init_internal(bsp_uart_ctx_t *ctx, int baud, const char *tx, const char *rx)
{
    GPIO_InitTypeDef gi;
    bsp_pin_ref_t tp, rp;
#if defined(BSP_FAMILY_F4)
    uint8_t af = GPIO_AF7_USART1;
#endif
    if (ctx->inited) return;
    bsp_uart_clock(ctx->name);
#if defined(BSP_FAMILY_F4)
    if (strcmp(ctx->name, "UART4") == 0 || strcmp(ctx->name, "UART5") == 0) {
#ifdef GPIO_AF8_UART4
        af = GPIO_AF8_UART4;
#endif
    } else if (strcmp(ctx->name, "USART6") == 0) {
#ifdef GPIO_AF8_USART6
        af = GPIO_AF8_USART6;
#endif
    }
#endif
    if (bsp_parse_pin(tx, &tp)) {
        bsp_gpio_clock_enable(tp.index);
        memset(&gi, 0, sizeof(gi));
        gi.Pin = tp.pin;
        gi.Mode = GPIO_MODE_AF_PP;
        gi.Pull = GPIO_PULLUP;
        gi.Speed = GPIO_SPEED_FREQ_HIGH;
#if defined(BSP_FAMILY_F4)
        gi.Alternate = af;
#endif
        HAL_GPIO_Init(tp.port, &gi);
    }
    if (bsp_parse_pin(rx, &rp)) {
        bsp_gpio_clock_enable(rp.index);
        memset(&gi, 0, sizeof(gi));
        gi.Pin = rp.pin;
#if defined(BSP_FAMILY_F4)
        /* STM32F4 的外设输入也经 AF 复用器选择，RX 必须配置为复用模式。 */
        gi.Mode = GPIO_MODE_AF_PP;
        gi.Pull = GPIO_PULLUP;
        gi.Speed = GPIO_SPEED_FREQ_HIGH;
        gi.Alternate = af;
#else
        gi.Mode = GPIO_MODE_INPUT;
        gi.Pull = GPIO_PULLUP;
#endif
        HAL_GPIO_Init(rp.port, &gi);
    }
    ctx->handle.Instance = bsp_uart_instance(ctx->name);
    ctx->handle.Init.BaudRate = (uint32_t)(baud > 0 ? baud : 115200);
    ctx->handle.Init.WordLength = UART_WORDLENGTH_8B;
    ctx->handle.Init.StopBits = UART_STOPBITS_1;
    ctx->handle.Init.Parity = UART_PARITY_NONE;
    ctx->handle.Init.Mode = UART_MODE_TX_RX;
    ctx->handle.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    ctx->handle.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&ctx->handle);
    ctx->inited = 1;
    ctx->head = 0;
    ctx->tail = 0;
}

static void bsp_uart_ensure(bsp_uart_ctx_t *ctx)
{
    char dtx[8], drx[8];
    if (!ctx || ctx->inited) return;
    bsp_uart_bus_default_pins(ctx->name, dtx, drx);
    bsp_uart_init_internal(ctx, 115200, dtx, drx);
}

void bsp_uart_init(const char *instance, int baud, const char *tx, const char *rx)
{
    bsp_uart_ctx_t *ctx = bsp_uart_ctx(instance, 1);
    if (!ctx) return;
    bsp_uart_init_internal(ctx, baud, tx, rx);
}

void bsp_uart_send_bytes(const char *instance, const uint8_t *data, int len)
{
    bsp_uart_ctx_t *ctx = bsp_uart_ctx(instance, 1);
    if (!ctx || !data || len <= 0) return;
    bsp_uart_ensure(ctx);
    HAL_UART_Transmit(&ctx->handle, (uint8_t *)data, (uint16_t)len, 1000);
}

void bsp_uart_send(const char *instance, const char *text)
{
    if (!text) return;
    bsp_uart_send_bytes(instance, (const uint8_t *)text, (int)strlen(text));
}

static int bsp_uart_ring_pop(bsp_uart_ctx_t *ctx, uint8_t *out)
{
    if (!ctx || ctx->head == ctx->tail) return 0;
    *out = ctx->ring[ctx->tail];
    ctx->tail = (uint16_t)((ctx->tail + 1) % BSP_UART_RX_RING);
    return 1;
}

int bsp_uart_recv(const char *instance, uint8_t *buf, int max_len)
{
    bsp_uart_ctx_t *ctx = bsp_uart_ctx(instance, 1);
    int count = 0;
    if (!ctx || !buf || max_len <= 0) return 0;
    bsp_uart_ensure(ctx);
    while (count < max_len && bsp_uart_ring_pop(ctx, &buf[count])) count++;
    if (count > 0) return count;
    if (HAL_UART_Receive(&ctx->handle, buf, (uint16_t)max_len, 50) == HAL_OK) return max_len;
    return 0;
}

static void bsp_uart_arm_rx(bsp_uart_ctx_t *ctx)
{
    if (!ctx) return;
    bsp_uart_ensure(ctx);
    bsp_uart_irq_enable(ctx->name);
    if (!ctx->rx_armed) {
        ctx->rx_armed = 1;
        HAL_UART_Receive_IT(&ctx->handle, &ctx->rx_byte, 1);
    }
}

void bsp_uart_set_rx_callback(const char *instance, bsp_uart_rx_cb_t handler)
{
    bsp_uart_ctx_t *ctx = bsp_uart_ctx(instance, 1);
    if (!ctx) return;
    ctx->rx_cb = handler;
    bsp_uart_arm_rx(ctx);
}

static void bsp_uart_dispatch_urc(bsp_uart_ctx_t *ctx)
{
    int i;
    if (!ctx || ctx->urc_len <= 0) return;
    ctx->urc_line[ctx->urc_len] = '\0';
    for (i = 0; i < ctx->urc_count; ++i) {
        if (ctx->urc[i].cb && strstr(ctx->urc_line, ctx->urc[i].keyword)) {
            ctx->urc[i].cb((const uint8_t *)ctx->urc_line, ctx->urc_len);
        }
    }
    ctx->urc_len = 0;
}

BSP_WEAK void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        bsp_uart_ctx_t *ctx = &g_uart[i];
        if (!ctx->inited || &ctx->handle != huart) continue;
        {
            uint8_t b = ctx->rx_byte;
            uint16_t next = (uint16_t)((ctx->head + 1) % BSP_UART_RX_RING);
            if (next != ctx->tail) {
                ctx->ring[ctx->head] = b;
                ctx->head = next;
            }
            if (ctx->urc_len < (int)sizeof(ctx->urc_line) - 1) {
                ctx->urc_line[ctx->urc_len++] = (char)b;
                if (b == '\n') bsp_uart_dispatch_urc(ctx);
            } else {
                bsp_uart_dispatch_urc(ctx);
            }
            if (ctx->rx_cb) ctx->rx_cb(&b, 1);
        }
        HAL_UART_Receive_IT(&ctx->handle, &ctx->rx_byte, 1);
        return;
    }
}

BSP_WEAK void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        bsp_uart_ctx_t *ctx = &g_uart[i];
        if (ctx->inited && &ctx->handle == huart) {
            __HAL_UART_CLEAR_OREFLAG(huart);
            HAL_UART_Receive_IT(&ctx->handle, &ctx->rx_byte, 1);
            return;
        }
    }
}

#ifdef USART1
BSP_WEAK void USART1_IRQHandler(void)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        if (g_uart[i].inited && g_uart[i].handle.Instance == USART1) {
            HAL_UART_IRQHandler(&g_uart[i].handle);
            return;
        }
    }
}
#endif
#ifdef USART2
BSP_WEAK void USART2_IRQHandler(void)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        if (g_uart[i].inited && g_uart[i].handle.Instance == USART2) {
            HAL_UART_IRQHandler(&g_uart[i].handle);
            return;
        }
    }
}
#endif
#ifdef USART3
BSP_WEAK void USART3_IRQHandler(void)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        if (g_uart[i].inited && g_uart[i].handle.Instance == USART3) {
            HAL_UART_IRQHandler(&g_uart[i].handle);
            return;
        }
    }
}
#endif
#ifdef UART4
BSP_WEAK void UART4_IRQHandler(void)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        if (g_uart[i].inited && g_uart[i].handle.Instance == UART4) {
            HAL_UART_IRQHandler(&g_uart[i].handle);
            return;
        }
    }
}
#endif
#ifdef UART5
BSP_WEAK void UART5_IRQHandler(void)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        if (g_uart[i].inited && g_uart[i].handle.Instance == UART5) {
            HAL_UART_IRQHandler(&g_uart[i].handle);
            return;
        }
    }
}
#endif
#ifdef USART6
BSP_WEAK void USART6_IRQHandler(void)
{
    int i;
    for (i = 0; i < g_uart_count; ++i) {
        if (g_uart[i].inited && g_uart[i].handle.Instance == USART6) {
            HAL_UART_IRQHandler(&g_uart[i].handle);
            return;
        }
    }
}
#endif

void bsp_at_on_urc(const char *instance, const char *keyword, bsp_uart_rx_cb_t handler)
{
    bsp_uart_ctx_t *ctx = bsp_uart_ctx(instance, 1);
    if (!ctx || ctx->urc_count >= BSP_UART_MAX_URC) return;
    strncpy(ctx->urc[ctx->urc_count].keyword, (keyword && keyword[0]) ? keyword : "", sizeof(ctx->urc[ctx->urc_count].keyword) - 1);
    ctx->urc[ctx->urc_count].keyword[sizeof(ctx->urc[ctx->urc_count].keyword) - 1] = '\0';
    ctx->urc[ctx->urc_count].cb = handler;
    ctx->urc_count++;
    bsp_uart_arm_rx(ctx);
}

static int bsp_at_wait_response(bsp_uart_ctx_t *ctx, const char *expect, uint32_t timeout_ms, char *resp, int resp_len)
{
    uint32_t start = HAL_GetTick();
    int pos = 0;
    uint8_t b;
    if (resp && resp_len > 0) resp[0] = '\0';
    while ((HAL_GetTick() - start) < timeout_ms) {
        if (bsp_uart_ring_pop(ctx, &b)) {
            if (resp && pos < resp_len - 1) {
                resp[pos++] = (char)b;
                resp[pos] = '\0';
            } else if (resp && resp_len > 0) {
                memmove(resp, resp + 1, (size_t)(resp_len - 2));
                resp[resp_len - 2] = (char)b;
                resp[resp_len - 1] = '\0';
            }
            if (expect && expect[0] && resp && strstr(resp, expect)) return 1;
            if (expect && expect[0] && pos >= resp_len - 1) {
                /* 窗口滚动匹配，避免长响应丢失期望字符串 */
                if (strstr(resp, expect)) return 1;
                pos = resp_len - 2;
            }
            if (!expect || !expect[0]) return 1;
        } else {
            HAL_Delay(1);
        }
    }
    return (expect && expect[0] && resp && strstr(resp, expect)) ? 1 : 0;
}

int bsp_at_command(const char *instance, const char *cmd, const char *expect, int timeout_ms, char *resp, int resp_len)
{
    bsp_uart_ctx_t *ctx = bsp_uart_ctx(instance, 1);
    char line[192];
    uint8_t b;
    if (!ctx || !cmd) return 0;
    bsp_uart_ensure(ctx);
    while (bsp_uart_ring_pop(ctx, &b)) { }
    {
        size_t pos = 0;
        line[0] = '\0';
        bsp_sb_add(line, sizeof(line), &pos, cmd);
        bsp_sb_add(line, sizeof(line), &pos, "\r\n");
    }
    HAL_UART_Transmit(&ctx->handle, (uint8_t *)line, (uint16_t)strlen(line), 1000);
    if (!expect || !expect[0]) {
        if (resp && resp_len > 0) {
            strncpy(resp, "OK\r\n", (size_t)resp_len - 1);
            resp[resp_len - 1] = '\0';
        }
        return 1;
    }
    return bsp_at_wait_response(ctx, expect, (uint32_t)(timeout_ms > 0 ? timeout_ms : 1000), resp, resp_len);
}

int bsp_at_wifi_join(const char *instance, const char *ssid, const char *password, int timeout_ms)
{
    char cmd[160];
    char resp[192];
    size_t pos = 0;
    int t = timeout_ms > 0 ? timeout_ms : 15000;
    if (!ssid) return 0;
    bsp_at_command(instance, "AT+CWMODE=1", "OK", 2000, resp, (int)sizeof(resp));
    cmd[0] = '\0';
    bsp_sb_add(cmd, sizeof(cmd), &pos, "AT+CWJAP=\"");
    bsp_sb_add(cmd, sizeof(cmd), &pos, ssid);
    bsp_sb_add(cmd, sizeof(cmd), &pos, "\",\"");
    bsp_sb_add(cmd, sizeof(cmd), &pos, password ? password : "");
    bsp_sb_add(cmd, sizeof(cmd), &pos, "\"");
    return bsp_at_command(instance, cmd, "OK", t, resp, (int)sizeof(resp));
}

int bsp_at_tcp_connect(const char *instance, const char *host, int port, int timeout_ms)
{
    char cmd[160];
    char resp[192];
    size_t pos = 0;
    if (!host) return 0;
    cmd[0] = '\0';
    bsp_sb_add(cmd, sizeof(cmd), &pos, "AT+CIPSTART=\"TCP\",\"");
    bsp_sb_add(cmd, sizeof(cmd), &pos, host);
    bsp_sb_add(cmd, sizeof(cmd), &pos, "\",");
    bsp_sb_addint(cmd, sizeof(cmd), &pos, port);
    return bsp_at_command(instance, cmd, "OK", timeout_ms > 0 ? timeout_ms : 5000, resp, (int)sizeof(resp));
}

int bsp_at_tcp_send(const char *instance, const char *data)
{
    char cmd[64];
    char resp[192];
    size_t pos = 0;
    int len = data ? (int)strlen(data) : 0;
    bsp_uart_ctx_t *ctx = bsp_uart_ctx(instance, 1);
    if (!ctx) return 0;
    cmd[0] = '\0';
    bsp_sb_add(cmd, sizeof(cmd), &pos, "AT+CIPSEND=");
    bsp_sb_addint(cmd, sizeof(cmd), &pos, len);
    if (!bsp_at_command(instance, cmd, ">", 2000, resp, (int)sizeof(resp))) return 0;
    bsp_uart_send(instance, data ? data : "");
    return bsp_at_wait_response(ctx, "OK", 5000, resp, (int)sizeof(resp));
}

int bsp_at_mqtt_publish(const char *instance, const char *topic, const char *payload, int qos, int timeout_ms)
{
    char cmd[256];
    char resp[192];
    size_t pos = 0;
    if (!topic) return 0;
    cmd[0] = '\0';
    bsp_sb_add(cmd, sizeof(cmd), &pos, "AT+MQTTPUB=\"");
    bsp_sb_add(cmd, sizeof(cmd), &pos, topic);
    bsp_sb_add(cmd, sizeof(cmd), &pos, "\",\"");
    bsp_sb_add(cmd, sizeof(cmd), &pos, payload ? payload : "");
    bsp_sb_add(cmd, sizeof(cmd), &pos, "\",");
    bsp_sb_addint(cmd, sizeof(cmd), &pos, qos);
    bsp_sb_add(cmd, sizeof(cmd), &pos, ",0");
    return bsp_at_command(instance, cmd, "OK", timeout_ms > 0 ? timeout_ms : 3000, resp, (int)sizeof(resp));
}

/* ------------------------------------------------------------------------- */
/* I2C                                                                       */
/* ------------------------------------------------------------------------- */
#define BSP_I2C_MAX 3
typedef struct {
    I2C_HandleTypeDef handle;
    int inited;
    int sw;                 /* 1 = 软件 I2C（任意 GPIO 引脚都能使用） */
    int speed;              /* 当前/期望总线速率，0 表示沿用已配置速率 */
    int force_mode;         /* 0 = 自动，1 = 强制硬件 I2C，2 = 强制软件 I2C */
    char scl_name[12];
    char sda_name[12];
    bsp_pin_ref_t scl_pin;
    bsp_pin_ref_t sda_pin;
} bsp_i2c_ctx_t;
#define BSP_I2C_TIMEOUT_MS 50U
static bsp_i2c_ctx_t g_i2c[BSP_I2C_MAX];
static const char *g_i2c_name[BSP_I2C_MAX] = {"I2C1", "I2C2", "I2C3"};

static int bsp_i2c_index(const char *instance)
{
    int i;
    if (!instance) return 0;
    for (i = 0; i < BSP_I2C_MAX; ++i) {
        if (strcmp(instance, g_i2c_name[i]) == 0) return i;
    }
    return 0;
}

static I2C_TypeDef *bsp_i2c_instance(int index)
{
#ifdef I2C3
    if (index == 2) return I2C3;
#endif
    if (index == 1) {
#ifdef I2C2
        return I2C2;
#else
        return I2C1;
#endif
    }
    return I2C1;
}

static void bsp_i2c_clock(int index)
{
    if (index == 1) {
#ifdef I2C2
        __HAL_RCC_I2C2_CLK_ENABLE();
#endif
    } else if (index == 2) {
#ifdef I2C3
        __HAL_RCC_I2C3_CLK_ENABLE();
#endif
    } else {
        __HAL_RCC_I2C1_CLK_ENABLE();
    }
}

/* Compare a parsed pin against a pin name such as "PB6" (case-insensitive port). */
static int bsp_pin_eq(const bsp_pin_ref_t *p, const char *name)
{
    bsp_pin_ref_t q;
    if (!bsp_parse_pin(name, &q)) return 0;
    return p->port == q.port && p->pin == q.pin;
}

/* Only the peripheral's real AF pins can use hardware I2C; other pins fall
 * back to a bit-banged software I2C so PA6/PA7, PB8/PB9, etc. also work. */
static int bsp_i2c_hw_pins(const char *instance, const bsp_pin_ref_t *scl, const bsp_pin_ref_t *sda, int *remap)
{
    if (remap) *remap = 0;
#if defined(BSP_FAMILY_F1)
    if (!instance || strcmp(instance, "I2C1") == 0) {
        if (bsp_pin_eq(scl, "PB6") && bsp_pin_eq(sda, "PB7")) return 1;
        if (bsp_pin_eq(scl, "PB8") && bsp_pin_eq(sda, "PB9")) {
            if (remap) *remap = 1;
            return 1;
        }
        return 0;
    }
    if (strcmp(instance, "I2C2") == 0) {
        return bsp_pin_eq(scl, "PB10") && bsp_pin_eq(sda, "PB11");
    }
    return 0;
#elif defined(BSP_FAMILY_F4)
    if (!instance || strcmp(instance, "I2C1") == 0) {
        return (bsp_pin_eq(scl, "PB6") && bsp_pin_eq(sda, "PB7")) ||
               (bsp_pin_eq(scl, "PB8") && bsp_pin_eq(sda, "PB9"));
    }
    if (strcmp(instance, "I2C2") == 0) {
        return bsp_pin_eq(scl, "PB10") && bsp_pin_eq(sda, "PB11");
    }
    if (strcmp(instance, "I2C3") == 0) {
        return bsp_pin_eq(scl, "PA8") && bsp_pin_eq(sda, "PC9");
    }
    return 0;
#else
    (void)instance; (void)scl; (void)sda;
    return 1;
#endif
}

static void bsp_i2c_sw_config_pin(const char *pin_name)
{
    bsp_pin_ref_t p;
    GPIO_InitTypeDef init;
    if (!bsp_parse_pin(pin_name, &p)) return;
    bsp_gpio_clock_enable(p.index);
    memset(&init, 0, sizeof(init));
    init.Pin = p.pin;
    init.Mode = GPIO_MODE_OUTPUT_OD;
    init.Pull = GPIO_PULLUP;
    init.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(p.port, &init);
    HAL_GPIO_WritePin(p.port, p.pin, GPIO_PIN_SET);
}

static void bsp_i2c_sw_delay(void)
{
    volatile int i;
    for (i = 0; i < 8; ++i) {
        __NOP();
    }
}

/* Recover a bus held low by a slave (e.g. STM32F1 hardware I2C2 lockup):
 * temporarily use open-drain GPIO, send up to 9 SCL pulses and a STOP. */
static void bsp_i2c_bus_release_names(const char *scl_name, const char *sda_name)
{
    bsp_pin_ref_t sp, dp;
    int i;
    if (!bsp_parse_pin(scl_name, &sp) || !bsp_parse_pin(sda_name, &dp)) return;
    bsp_i2c_sw_config_pin(scl_name);
    bsp_i2c_sw_config_pin(sda_name);
    HAL_GPIO_WritePin(sp.port, sp.pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(dp.port, dp.pin, GPIO_PIN_SET);
    bsp_i2c_sw_delay();
    if (HAL_GPIO_ReadPin(dp.port, dp.pin) == GPIO_PIN_SET) return;
    for (i = 0; i < 9; ++i) {
        HAL_GPIO_WritePin(sp.port, sp.pin, GPIO_PIN_RESET);
        bsp_i2c_sw_delay();
        HAL_GPIO_WritePin(sp.port, sp.pin, GPIO_PIN_SET);
        bsp_i2c_sw_delay();
        if (HAL_GPIO_ReadPin(dp.port, dp.pin) == GPIO_PIN_SET) break;
    }
    HAL_GPIO_WritePin(sp.port, sp.pin, GPIO_PIN_RESET);
    bsp_i2c_sw_delay();
    HAL_GPIO_WritePin(dp.port, dp.pin, GPIO_PIN_RESET);
    bsp_i2c_sw_delay();
    HAL_GPIO_WritePin(sp.port, sp.pin, GPIO_PIN_SET);
    bsp_i2c_sw_delay();
    HAL_GPIO_WritePin(dp.port, dp.pin, GPIO_PIN_SET);
    bsp_i2c_sw_delay();
}

static void bsp_i2c_enter_software(bsp_i2c_ctx_t *ctx)
{
    ctx->sw = 1;
    bsp_i2c_sw_config_pin(ctx->scl_name);
    bsp_i2c_sw_config_pin(ctx->sda_name);
    HAL_GPIO_WritePin(ctx->sda_pin.port, ctx->sda_pin.pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ctx->scl_pin.port, ctx->scl_pin.pin, GPIO_PIN_SET);
}

static void bsp_i2c_hw_recover(bsp_i2c_ctx_t *ctx)
{
    I2C_TypeDef *inst;
    if (!ctx->inited || ctx->sw) return;
    bsp_i2c_bus_release_names(ctx->scl_name, ctx->sda_name);
    inst = ctx->handle.Instance;
    if (inst) {
        HAL_I2C_DeInit(&ctx->handle);
        ctx->handle.Instance = inst;
    }
    bsp_gpio_config_af(ctx->scl_name, GPIO_MODE_AF_OD, GPIO_AF4_I2C1);
    bsp_gpio_config_af(ctx->sda_name, GPIO_MODE_AF_OD, GPIO_AF4_I2C1);
    if (inst) HAL_I2C_Init(&ctx->handle);
}

static void bsp_i2c_sw_scl(bsp_i2c_ctx_t *ctx, int level)
{
    HAL_GPIO_WritePin(ctx->scl_pin.port, ctx->scl_pin.pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void bsp_i2c_sw_sda(bsp_i2c_ctx_t *ctx, int level)
{
    HAL_GPIO_WritePin(ctx->sda_pin.port, ctx->sda_pin.pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static int bsp_i2c_sw_read_sda(bsp_i2c_ctx_t *ctx)
{
    return HAL_GPIO_ReadPin(ctx->sda_pin.port, ctx->sda_pin.pin) == GPIO_PIN_SET ? 1 : 0;
}

static void bsp_i2c_sw_start(bsp_i2c_ctx_t *ctx)
{
    bsp_i2c_sw_sda(ctx, 1);
    bsp_i2c_sw_scl(ctx, 1);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_sda(ctx, 0);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_scl(ctx, 0);
    bsp_i2c_sw_delay();
}

static void bsp_i2c_sw_stop(bsp_i2c_ctx_t *ctx)
{
    bsp_i2c_sw_sda(ctx, 0);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_scl(ctx, 1);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_sda(ctx, 1);
    bsp_i2c_sw_delay();
}

static int bsp_i2c_sw_write_byte(bsp_i2c_ctx_t *ctx, uint8_t byte)
{
    int i;
    int ack;
    for (i = 7; i >= 0; --i) {
        bsp_i2c_sw_sda(ctx, (byte >> i) & 1);
        bsp_i2c_sw_delay();
        bsp_i2c_sw_scl(ctx, 1);
        bsp_i2c_sw_delay();
        bsp_i2c_sw_scl(ctx, 0);
        bsp_i2c_sw_delay();
    }
    bsp_i2c_sw_sda(ctx, 1);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_scl(ctx, 1);
    bsp_i2c_sw_delay();
    ack = (bsp_i2c_sw_read_sda(ctx) == 0);
    bsp_i2c_sw_scl(ctx, 0);
    bsp_i2c_sw_delay();
    return ack;
}

static uint8_t bsp_i2c_sw_read_byte(bsp_i2c_ctx_t *ctx, int ack)
{
    int i;
    uint8_t byte = 0;
    bsp_i2c_sw_sda(ctx, 1);
    bsp_i2c_sw_delay();
    for (i = 0; i < 8; ++i) {
        bsp_i2c_sw_scl(ctx, 1);
        bsp_i2c_sw_delay();
        byte = (uint8_t)((byte << 1) | (bsp_i2c_sw_read_sda(ctx) ? 1 : 0));
        bsp_i2c_sw_scl(ctx, 0);
        bsp_i2c_sw_delay();
    }
    bsp_i2c_sw_sda(ctx, ack ? 0 : 1);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_scl(ctx, 1);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_scl(ctx, 0);
    bsp_i2c_sw_delay();
    bsp_i2c_sw_sda(ctx, 1);
    return byte;
}

static void bsp_i2c_apply_speed(bsp_i2c_ctx_t *ctx, int speed)
{
    if (speed <= 0) speed = 100000;
    if (!ctx->sw && ctx->handle.Instance != NULL) {
        HAL_I2C_DeInit(&ctx->handle);
        ctx->handle.Init.ClockSpeed = (uint32_t)speed;
        HAL_I2C_Init(&ctx->handle);
    }
    ctx->speed = speed;
}

void bsp_i2c_init(const char *instance, int speed, const char *scl, const char *sda)
{
    int idx = bsp_i2c_index(instance);
    bsp_i2c_ctx_t *ctx = &g_i2c[idx];
    const char *def_scl = "PB6";
    const char *def_sda = "PB7";
    const char *scl_name;
    const char *sda_name;
    bsp_pin_ref_t sp, dp;
    int remap = 0;
    int want_speed = speed > 0 ? speed : 0;
    int want_sw;
    int same_pins;
    int effective_speed;
    if (instance && strcmp(instance, "I2C2") == 0) {
        def_scl = "PB10";
        def_sda = "PB11";
    }
#if defined(BSP_FAMILY_F4)
    if (instance && strcmp(instance, "I2C3") == 0) {
        def_scl = "PA8";
        def_sda = "PC9";
    }
#endif
    if (scl && scl[0]) {
        scl_name = scl;
        if (!bsp_parse_pin(scl_name, &sp)) {
            scl_name = def_scl;
            if (!bsp_parse_pin(scl_name, &sp)) return;
        }
    } else if (ctx->inited && ctx->scl_name[0]) {
        scl_name = ctx->scl_name;
        sp = ctx->scl_pin;
    } else {
        scl_name = def_scl;
        if (!bsp_parse_pin(scl_name, &sp)) return;
    }
    if (sda && sda[0]) {
        sda_name = sda;
        if (!bsp_parse_pin(sda_name, &dp)) {
            sda_name = def_sda;
            if (!bsp_parse_pin(sda_name, &dp)) return;
        }
    } else if (ctx->inited && ctx->sda_name[0]) {
        sda_name = ctx->sda_name;
        dp = ctx->sda_pin;
    } else {
        sda_name = def_sda;
        if (!bsp_parse_pin(sda_name, &dp)) return;
    }
    same_pins = ctx->inited &&
                ctx->scl_pin.port == sp.port && ctx->scl_pin.pin == sp.pin &&
                ctx->sda_pin.port == dp.port && ctx->sda_pin.pin == dp.pin;
    if (ctx->force_mode == 2) want_sw = 1;
    else if (bsp_i2c_hw_pins(instance, &sp, &dp, &remap)) want_sw = 0;
    else want_sw = 1;
    if (ctx->inited && same_pins && ctx->sw == want_sw) {
        if (want_speed > 0 && ctx->speed != want_speed) {
            if (want_sw) ctx->speed = want_speed;
            else bsp_i2c_apply_speed(ctx, want_speed);
        }
        return;
    }
    effective_speed = want_speed > 0 ? want_speed :
                      (ctx->inited && ctx->speed > 0 ? ctx->speed : 400000);
    if (ctx->inited && !ctx->sw) HAL_I2C_DeInit(&ctx->handle);
    ctx->scl_pin = sp;
    ctx->sda_pin = dp;
    strncpy(ctx->scl_name, scl_name, sizeof(ctx->scl_name) - 1);
    ctx->scl_name[sizeof(ctx->scl_name) - 1] = 0;
    strncpy(ctx->sda_name, sda_name, sizeof(ctx->sda_name) - 1);
    ctx->sda_name[sizeof(ctx->sda_name) - 1] = 0;
    if (!want_sw) {
        ctx->sw = 0;
#if defined(BSP_FAMILY_F1)
        __HAL_RCC_AFIO_CLK_ENABLE();
        if (remap) __HAL_AFIO_REMAP_I2C1_ENABLE();
        else __HAL_AFIO_REMAP_I2C1_DISABLE();
#else
        (void)remap;
#endif
        bsp_i2c_clock(idx);
        bsp_i2c_bus_release_names(scl_name, sda_name);
        bsp_gpio_config_af(scl_name, GPIO_MODE_AF_OD, GPIO_AF4_I2C1);
        bsp_gpio_config_af(sda_name, GPIO_MODE_AF_OD, GPIO_AF4_I2C1);
        ctx->handle.Instance = bsp_i2c_instance(idx);
        ctx->handle.Init.ClockSpeed = (uint32_t)effective_speed;
        ctx->handle.Init.DutyCycle = I2C_DUTYCYCLE_2;
        ctx->handle.Init.OwnAddress1 = 0;
        ctx->handle.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
        ctx->handle.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
        ctx->handle.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
        ctx->handle.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
        HAL_I2C_Init(&ctx->handle);
        ctx->speed = effective_speed;
    } else {
        /* 任意 GPIO 或用户显式选择的软件 I2C */
        ctx->sw = 1;
        ctx->speed = effective_speed;
        bsp_i2c_sw_config_pin(ctx->scl_name);
        bsp_i2c_sw_config_pin(ctx->sda_name);
        bsp_i2c_sw_sda(ctx, 1);
        bsp_i2c_sw_scl(ctx, 1);
    }
    ctx->inited = 1;
}

/* mode: 0 = auto, 1 = force hardware I2C, 2 = force software I2C */
void bsp_i2c_set_mode(const char *instance, int mode)
{
    int idx = bsp_i2c_index(instance);
    bsp_i2c_ctx_t *ctx = &g_i2c[idx];
    int m = (mode == 1 || mode == 2) ? mode : 0;
    if (ctx->force_mode == m) return;
    ctx->force_mode = m;
    if (ctx->inited) bsp_i2c_init(instance, 0, ctx->scl_name, ctx->sda_name);
}

static uint16_t bsp_i2c_addr(int addr)
{
    if (addr <= 0x7F) return (uint16_t)(addr << 1);
    return (uint16_t)(addr & 0xFE);
}

static void bsp_i2c_sw_write_block(bsp_i2c_ctx_t *ctx, int addr, int control, const unsigned char *data, int len)
{
    int i;
    bsp_i2c_sw_start(ctx);
    if (bsp_i2c_sw_write_byte(ctx, (uint8_t)bsp_i2c_addr(addr))) {
        bsp_i2c_sw_write_byte(ctx, (uint8_t)(control & 0xFF));
        for (i = 0; i < len; ++i) {
            if (!bsp_i2c_sw_write_byte(ctx, data[i])) break;
        }
    }
    bsp_i2c_sw_stop(ctx);
}

void bsp_i2c_write_reg(const char *instance, int addr, int reg, int value)
{
    int idx = bsp_i2c_index(instance);
    bsp_i2c_ctx_t *ctx = &g_i2c[idx];
    uint8_t data = (uint8_t)(value & 0xFF);
    if (!ctx->inited) bsp_i2c_init(instance, 100000, "", "");
    if (ctx->sw) {
        bsp_i2c_sw_start(ctx);
        if (bsp_i2c_sw_write_byte(ctx, (uint8_t)bsp_i2c_addr(addr))) {
            bsp_i2c_sw_write_byte(ctx, (uint8_t)(reg & 0xFF));
            bsp_i2c_sw_write_byte(ctx, data);
        }
        bsp_i2c_sw_stop(ctx);
        return;
    }
    if (HAL_I2C_Mem_Write(&ctx->handle, bsp_i2c_addr(addr), (uint16_t)(reg & 0xFF),
                          I2C_MEMADD_SIZE_8BIT, &data, 1, BSP_I2C_TIMEOUT_MS) != HAL_OK) {
        bsp_i2c_hw_recover(ctx);
        if (HAL_I2C_Mem_Write(&ctx->handle, bsp_i2c_addr(addr), (uint16_t)(reg & 0xFF),
                              I2C_MEMADD_SIZE_8BIT, &data, 1, BSP_I2C_TIMEOUT_MS) != HAL_OK) {
            if (ctx->force_mode == 0) {
                bsp_i2c_enter_software(ctx);
                bsp_i2c_write_reg(instance, addr, reg, value);
            }
        }
    }
}

/* Send a control byte followed by a contiguous data block (OLED page flush).
 * Batching 128 data bytes per transaction avoids 1-byte I2C transfers and the
 * bus/timeout strain that made 400 kHz OLED startup unreliable. */
void bsp_i2c_write_bytes(const char *instance, int addr, int control, const unsigned char *data, int len)
{
    int idx = bsp_i2c_index(instance);
    bsp_i2c_ctx_t *ctx = &g_i2c[idx];
    int off = 0;
    if (!data || len <= 0) return;
    if (!ctx->inited) bsp_i2c_init(instance, 0, "", "");
    if (ctx->sw) {
        bsp_i2c_sw_write_block(ctx, addr, control, data, len);
        return;
    }
    while (off < len) {
        static uint8_t buf[129];
        int chunk = len - off;
        int i;
        if (chunk > 128) chunk = 128;
        buf[0] = (uint8_t)(control & 0xFF);
        for (i = 0; i < chunk; ++i) buf[i + 1] = data[off + i];
        if (HAL_I2C_Master_Transmit(&ctx->handle, bsp_i2c_addr(addr), buf, (uint16_t)(chunk + 1), BSP_I2C_TIMEOUT_MS) != HAL_OK) {
            bsp_i2c_hw_recover(ctx);
            if (HAL_I2C_Master_Transmit(&ctx->handle, bsp_i2c_addr(addr), buf, (uint16_t)(chunk + 1), BSP_I2C_TIMEOUT_MS) != HAL_OK) {
                if (ctx->force_mode == 0) {
                    bsp_i2c_enter_software(ctx);
                    bsp_i2c_sw_write_block(ctx, addr, control, data + off, len - off);
                }
                return;
            }
        }
        off += chunk;
    }
}

int bsp_i2c_read_reg(const char *instance, int addr, int reg)
{
    int idx = bsp_i2c_index(instance);
    bsp_i2c_ctx_t *ctx = &g_i2c[idx];
    uint8_t data = 0;
    if (!ctx->inited) bsp_i2c_init(instance, 100000, "", "");
    if (ctx->sw) {
        bsp_i2c_sw_start(ctx);
        if (bsp_i2c_sw_write_byte(ctx, (uint8_t)bsp_i2c_addr(addr))) {
            bsp_i2c_sw_write_byte(ctx, (uint8_t)(reg & 0xFF));
            bsp_i2c_sw_start(ctx);
            if (bsp_i2c_sw_write_byte(ctx, (uint8_t)(bsp_i2c_addr(addr) | 1))) {
                data = bsp_i2c_sw_read_byte(ctx, 0);
            }
        }
        bsp_i2c_sw_stop(ctx);
        return (int)data;
    }
    if (HAL_I2C_Mem_Read(&ctx->handle, bsp_i2c_addr(addr), (uint16_t)(reg & 0xFF),
                         I2C_MEMADD_SIZE_8BIT, &data, 1, BSP_I2C_TIMEOUT_MS) != HAL_OK) {
        bsp_i2c_hw_recover(ctx);
        if (HAL_I2C_Mem_Read(&ctx->handle, bsp_i2c_addr(addr), (uint16_t)(reg & 0xFF),
                             I2C_MEMADD_SIZE_8BIT, &data, 1, BSP_I2C_TIMEOUT_MS) != HAL_OK) {
            if (ctx->force_mode == 0) {
                bsp_i2c_enter_software(ctx);
                return bsp_i2c_read_reg(instance, addr, reg);
            }
            return 0;
        }
    }
    return (int)data;
}

/* 无寄存器地址的 I2C 单字节命令（BH1750 / 部分光强传感器） */
static void bsp_i2c_write_cmd(const char *instance, int addr, int cmd)
{
    int idx = bsp_i2c_index(instance);
    bsp_i2c_ctx_t *ctx = &g_i2c[idx];
    uint8_t b = (uint8_t)(cmd & 0xFF);
    if (!ctx->inited) bsp_i2c_init(instance, 100000, "", "");
    if (ctx->sw) {
        bsp_i2c_sw_start(ctx);
        if (bsp_i2c_sw_write_byte(ctx, (uint8_t)bsp_i2c_addr(addr))) {
            bsp_i2c_sw_write_byte(ctx, b);
        }
        bsp_i2c_sw_stop(ctx);
        return;
    }
    if (HAL_I2C_Master_Transmit(&ctx->handle, bsp_i2c_addr(addr), &b, 1, BSP_I2C_TIMEOUT_MS) != HAL_OK) {
        bsp_i2c_hw_recover(ctx);
        if (HAL_I2C_Master_Transmit(&ctx->handle, bsp_i2c_addr(addr), &b, 1, BSP_I2C_TIMEOUT_MS) != HAL_OK && ctx->force_mode == 0) {
            bsp_i2c_enter_software(ctx);
            bsp_i2c_sw_start(ctx);
            if (bsp_i2c_sw_write_byte(ctx, (uint8_t)bsp_i2c_addr(addr))) bsp_i2c_sw_write_byte(ctx, b);
            bsp_i2c_sw_stop(ctx);
        }
    }
}

/* 读取无寄存器地址的 16 位数据（BH1750 光照度原始值） */
static int bsp_i2c_read16(const char *instance, int addr)
{
    int idx = bsp_i2c_index(instance);
    bsp_i2c_ctx_t *ctx = &g_i2c[idx];
    uint8_t hi = 0, lo = 0;
    if (!ctx->inited) bsp_i2c_init(instance, 100000, "", "");
    if (ctx->sw) {
        bsp_i2c_sw_start(ctx);
        if (bsp_i2c_sw_write_byte(ctx, (uint8_t)(bsp_i2c_addr(addr) | 1))) {
            hi = bsp_i2c_sw_read_byte(ctx, 1);
            lo = bsp_i2c_sw_read_byte(ctx, 0);
        }
        bsp_i2c_sw_stop(ctx);
        return ((int)hi << 8) | (int)lo;
    }
    {
        uint8_t buf[2] = {0, 0};
        if (HAL_I2C_Master_Receive(&ctx->handle, bsp_i2c_addr(addr), buf, 2, BSP_I2C_TIMEOUT_MS) != HAL_OK) {
            bsp_i2c_hw_recover(ctx);
            if (HAL_I2C_Master_Receive(&ctx->handle, bsp_i2c_addr(addr), buf, 2, BSP_I2C_TIMEOUT_MS) != HAL_OK) {
                if (ctx->force_mode == 0) {
                    bsp_i2c_enter_software(ctx);
                    return bsp_i2c_read16(instance, addr);
                }
                return 0;
            }
        }
        return ((int)buf[0] << 8) | (int)buf[1];
    }
}

/* ------------------------------------------------------------------------- */
/* SPI                                                                       */
/* ------------------------------------------------------------------------- */
#define BSP_SPI_MAX 2
typedef struct {
    SPI_HandleTypeDef handle;
    int inited;
    char cs[16];
    int has_cs;
} bsp_spi_ctx_t;
static bsp_spi_ctx_t g_spi[BSP_SPI_MAX];

static int bsp_spi_index(const char *instance)
{
    if (instance && strcmp(instance, "SPI2") == 0) return 1;
    return 0;
}

static void bsp_spi_clock(int index)
{
    if (index == 1) {
#ifdef SPI2
        __HAL_RCC_SPI2_CLK_ENABLE();
#endif
    } else {
        __HAL_RCC_SPI1_CLK_ENABLE();
    }
}

void bsp_spi_init(const char *instance, const char *sck, const char *mosi, const char *miso, const char *cs)
{
    int idx = bsp_spi_index(instance);
    bsp_spi_ctx_t *ctx = &g_spi[idx];
    if (ctx->inited) return;
    bsp_spi_clock(idx);
    bsp_gpio_config_af((sck && sck[0]) ? sck : "PA5", GPIO_MODE_AF_PP, GPIO_AF5_SPI1);
    bsp_gpio_config_af((mosi && mosi[0]) ? mosi : "PA7", GPIO_MODE_AF_PP, GPIO_AF5_SPI1);
#if defined(BSP_FAMILY_F1)
    /* STM32F1 的 MISO 必须配置为浮空/上拉输入；配置成 AF_PP 会让主机输出级把 MISO 拉低，SPI 读回全是 0 */
    bsp_gpio_init((miso && miso[0]) ? miso : "PA6", BSP_GPIO_IN_PULLUP);
#else
    bsp_gpio_config_af((miso && miso[0]) ? miso : "PA6", GPIO_MODE_AF_PP, GPIO_AF5_SPI1);
#endif
    if (cs && cs[0]) {
        strncpy(ctx->cs, cs, sizeof(ctx->cs) - 1);
        ctx->cs[sizeof(ctx->cs) - 1] = '\0';
        ctx->has_cs = 1;
        bsp_gpio_init(ctx->cs, BSP_GPIO_OUT_PP);
        bsp_gpio_write(ctx->cs, 1); /* 片选空闲保持高电平，避免多从机同时被选中 */
    }
    ctx->handle.Instance = (idx == 1) ?
#ifdef SPI2
        SPI2
#else
        SPI1
#endif
        : SPI1;
    ctx->handle.Init.Mode = SPI_MODE_MASTER;
    ctx->handle.Init.Direction = SPI_DIRECTION_2LINES;
    ctx->handle.Init.DataSize = SPI_DATASIZE_8BIT;
    ctx->handle.Init.CLKPolarity = SPI_POLARITY_LOW;
    ctx->handle.Init.CLKPhase = SPI_PHASE_1EDGE;
    ctx->handle.Init.NSS = SPI_NSS_SOFT;
    ctx->handle.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    ctx->handle.Init.FirstBit = SPI_FIRSTBIT_MSB;
    ctx->handle.Init.TIMode = SPI_TIMODE_DISABLE;
    ctx->handle.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    ctx->handle.Init.CRCPolynomial = 10;
    HAL_SPI_Init(&ctx->handle);
    ctx->inited = 1;
}

uint8_t bsp_spi_transfer(const char *instance, uint8_t value)
{
    int idx = bsp_spi_index(instance);
    bsp_spi_ctx_t *ctx = &g_spi[idx];
    uint8_t rx = 0;
    if (!ctx->inited) bsp_spi_init(instance, "PA5", "PA7", "PA6", "PA4");
    HAL_SPI_TransmitReceive(&ctx->handle, &value, &rx, 1, 100);
    return rx;
}

/* ------------------------------------------------------------------------- */
/* ADC / PWM                                                                 */
/* ------------------------------------------------------------------------- */
static uint32_t bsp_adc_channel(int channel)
{
    switch (channel) {
    case 0: return ADC_CHANNEL_0;
    case 1: return ADC_CHANNEL_1;
    case 2: return ADC_CHANNEL_2;
    case 3: return ADC_CHANNEL_3;
    case 4: return ADC_CHANNEL_4;
    case 5: return ADC_CHANNEL_5;
    case 6: return ADC_CHANNEL_6;
    case 7: return ADC_CHANNEL_7;
    case 8: return ADC_CHANNEL_8;
    case 9: return ADC_CHANNEL_9;
    default: return ADC_CHANNEL_0;
    }
}

int bsp_adc_read(const char *instance, int channel)
{
    static ADC_HandleTypeDef hadc1;
    static int inited = 0;
    ADC_ChannelConfTypeDef cfg;
    (void)instance;
    if (!inited) {
        __HAL_RCC_ADC1_CLK_ENABLE();
        memset(&hadc1, 0, sizeof(hadc1));
        hadc1.Instance = ADC1;
#if defined(BSP_FAMILY_F1)
        hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
        hadc1.Init.ContinuousConvMode = DISABLE;
        hadc1.Init.DiscontinuousConvMode = DISABLE;
        hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
        hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
        hadc1.Init.NbrOfConversion = 1;
#else
        hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
        hadc1.Init.Resolution = ADC_RESOLUTION_12B;
        hadc1.Init.ScanConvMode = DISABLE;
        hadc1.Init.ContinuousConvMode = DISABLE;
        hadc1.Init.DiscontinuousConvMode = DISABLE;
        hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
        hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
        hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
        hadc1.Init.NbrOfConversion = 1;
        hadc1.Init.DMAContinuousRequests = DISABLE;
        hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
#endif
        if (HAL_ADC_Init(&hadc1) != HAL_OK) return 0;
        inited = 1;
    }
    memset(&cfg, 0, sizeof(cfg));
    cfg.Channel = bsp_adc_channel(channel);
#if defined(BSP_FAMILY_F1)
    cfg.Rank = ADC_REGULAR_RANK_1;
    cfg.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
#else
    cfg.Rank = 1;
    cfg.SamplingTime = ADC_SAMPLETIME_56CYCLES;
#endif
    if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK) return 0;
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
        int v = (int)HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
        return v;
    }
    HAL_ADC_Stop(&hadc1);
    return 0;
}

static TIM_TypeDef *bsp_tim_instance(const char *timer)
{
    if (timer && strcmp(timer, "TIM2") == 0) {
#ifdef TIM2
        return TIM2;
#else
        return TIM3;
#endif
    }
    if (timer && strcmp(timer, "TIM4") == 0) {
#ifdef TIM4
        return TIM4;
#else
        return TIM3;
#endif
    }
    if (timer && strcmp(timer, "TIM1") == 0) return TIM1;
    return TIM3;
}

static void bsp_tim_clock(const char *timer)
{
    if (timer && strcmp(timer, "TIM2") == 0) {
#ifdef TIM2
        __HAL_RCC_TIM2_CLK_ENABLE();
#endif
    } else if (timer && strcmp(timer, "TIM4") == 0) {
#ifdef TIM4
        __HAL_RCC_TIM4_CLK_ENABLE();
#endif
    } else if (timer && strcmp(timer, "TIM1") == 0) {
        __HAL_RCC_TIM1_CLK_ENABLE();
    } else {
        __HAL_RCC_TIM3_CLK_ENABLE();
    }
}

static uint32_t bsp_tim_clock_hz(const char *timer)
{
#if defined(BSP_FAMILY_F4)
    uint32_t pclk, ppre;
    int is_apb2 = timer && (strcmp(timer, "TIM1") == 0 || strcmp(timer, "TIM8") == 0 ||
                            strcmp(timer, "TIM9") == 0 || strcmp(timer, "TIM10") == 0 || strcmp(timer, "TIM11") == 0);
    pclk = is_apb2 ? HAL_RCC_GetPCLK2Freq() : HAL_RCC_GetPCLK1Freq();
    ppre = is_apb2 ? (RCC->CFGR & RCC_CFGR_PPRE2) : (RCC->CFGR & RCC_CFGR_PPRE1);
    if (ppre == 0) return pclk;
    return pclk * 2u;
#else
    (void)timer;
    return 72000000u;
#endif
}

static TIM_HandleTypeDef bsp_pwm_htim[4];
static int bsp_pwm_inited[4] = {0, 0, 0, 0};

static int bsp_pwm_idx(const char *timer)
{
    if (timer && strcmp(timer, "TIM1") == 0) return 0;
    if (timer && strcmp(timer, "TIM2") == 0) return 1;
    if (timer && strcmp(timer, "TIM3") == 0) return 2;
    return 3;
}

static uint32_t bsp_pwm_channel(const char *channel)
{
    if (channel && strcmp(channel, "CH2") == 0) return TIM_CHANNEL_2;
    if (channel && strcmp(channel, "CH3") == 0) return TIM_CHANNEL_3;
    if (channel && strcmp(channel, "CH4") == 0) return TIM_CHANNEL_4;
    return TIM_CHANNEL_1;
}

void bsp_pwm_output(const char *timer, const char *channel, const char *pin, int hz, int duty)
{
    int idx = bsp_pwm_idx(timer);
    uint32_t pulse;
    uint32_t period;
    uint32_t tclk = bsp_tim_clock_hz(timer);
    uint32_t psc = tclk / 1000000u;
    uint8_t af = 0;
#if defined(BSP_FAMILY_F4)
    af = GPIO_AF2_TIM3;
#endif
    if (psc == 0) psc = 1;
    if (hz <= 0) hz = 1000;
    if (duty < 0) duty = 0;
    if (duty > 100) duty = 100;
#if defined(BSP_FAMILY_F4)
    if (timer && strcmp(timer, "TIM1") == 0) af = GPIO_AF1_TIM1;
    else if (timer && strcmp(timer, "TIM2") == 0) af = GPIO_AF1_TIM2;
#endif
    bsp_gpio_config_af(pin, GPIO_MODE_AF_PP, af);
    bsp_tim_clock(timer);
    {
        int was_inited = bsp_pwm_inited[idx];
        if (!was_inited) {
            memset(&bsp_pwm_htim[idx], 0, sizeof(bsp_pwm_htim[idx]));
            bsp_pwm_htim[idx].Instance = bsp_tim_instance(timer);
            bsp_pwm_htim[idx].Init.Prescaler = psc - 1u;
            bsp_pwm_htim[idx].Init.CounterMode = TIM_COUNTERMODE_UP;
            bsp_pwm_htim[idx].Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
            bsp_pwm_htim[idx].Init.RepetitionCounter = 0;
            bsp_pwm_htim[idx].Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
            bsp_pwm_inited[idx] = 1;
        }
        period = (uint32_t)(1000000u / (uint32_t)hz);
        if (period == 0) period = 1;
        if (period > 65535u) period = 65535u;
        pulse = (uint32_t)(((period) * (uint32_t)duty) / 100u);
        if (!was_inited || bsp_pwm_htim[idx].Init.Period != period - 1u) {
            bsp_pwm_htim[idx].Init.Period = period - 1u;
            bsp_pwm_htim[idx].Init.Prescaler = psc - 1u;
            if (HAL_TIM_PWM_Init(&bsp_pwm_htim[idx]) != HAL_OK) return;
        }
    }
    {
        TIM_OC_InitTypeDef oc;
        uint32_t oc_chan = bsp_pwm_channel(channel);
        __HAL_TIM_SET_PRESCALER(&bsp_pwm_htim[idx], psc - 1u);
        __HAL_TIM_SET_AUTORELOAD(&bsp_pwm_htim[idx], period - 1u);
        __HAL_TIM_SET_COMPARE(&bsp_pwm_htim[idx], oc_chan, pulse);
        memset(&oc, 0, sizeof(oc));
        oc.OCMode = TIM_OCMODE_PWM1;
        oc.Pulse = pulse;
        oc.OCPolarity = TIM_OCPOLARITY_HIGH;
        oc.OCFastMode = TIM_OCFAST_DISABLE;
        HAL_TIM_PWM_ConfigChannel(&bsp_pwm_htim[idx], &oc, oc_chan);
        HAL_TIM_PWM_Start(&bsp_pwm_htim[idx], oc_chan);
    }
}

void bsp_pwm_update(const char *timer, const char *channel, const char *pin, int hz, int duty)
{
    bsp_pwm_output(timer, channel, pin, hz, duty);
}

void bsp_pwm_stop(const char *timer, const char *channel)
{
    int idx = bsp_pwm_idx(timer);
    uint32_t oc_chan = bsp_pwm_channel(channel);
    if (!bsp_pwm_inited[idx]) return;
    HAL_TIM_PWM_Stop(&bsp_pwm_htim[idx], oc_chan);
    __HAL_TIM_SET_COMPARE(&bsp_pwm_htim[idx], oc_chan, 0);
}

/* ------------------------------------------------------------------------- */
/* BLDC / PMSM hardware backend: 3-phase complementary PWM, ESC PWM, encoder */
/* ------------------------------------------------------------------------- */
static TIM_HandleTypeDef g_bldc_htim;
static int g_bldc_active = 0;
static uint32_t g_bldc_arr = 3600u;
void bsp_bldc_hal_bridge_stop(const char *timer, int brake);

static uint8_t bsp_bldc_timer_af(const char *timer)
{
#if defined(BSP_FAMILY_F4)
    if (timer && strcmp(timer, "TIM1") == 0) return GPIO_AF1_TIM1;
    if (timer && strcmp(timer, "TIM2") == 0) return GPIO_AF1_TIM2;
    if (timer && strcmp(timer, "TIM3") == 0) return GPIO_AF2_TIM3;
    if (timer && strcmp(timer, "TIM4") == 0) return GPIO_AF2_TIM4;
#else
    (void)timer;
#endif
    return 0;
}

static void bsp_bldc_tim_oc_init(TIM_HandleTypeDef *h, uint32_t channel, uint32_t pulse)
{
    TIM_OC_InitTypeDef oc;
    memset(&oc, 0, sizeof(oc));
    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = pulse;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCNPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    oc.OCIdleState = TIM_OCIDLESTATE_RESET;
    oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    HAL_TIM_PWM_ConfigChannel(h, &oc, channel);
}

void bsp_bldc_hal_bridge_init(const char *timer,
                              const char *uh, const char *ul,
                              const char *vh, const char *vl,
                              const char *wh, const char *wl,
                              int pwm_hz, int deadtime_ns)
{
    uint32_t tclk, total, psc = 0, arr, dt_ticks;
    uint8_t af;
    TIM_BreakDeadTimeConfigTypeDef bd;
    g_bldc_active = 0;
    if (!timer || strcmp(timer, "TIM1") != 0) return;
    if (pwm_hz < 1000) pwm_hz = 1000;
    if (pwm_hz > 60000) pwm_hz = 60000;
    if (deadtime_ns < 0) deadtime_ns = 0;
    if (deadtime_ns > 10000) deadtime_ns = 10000;
    af = bsp_bldc_timer_af("TIM1");
    bsp_gpio_config_af(uh, GPIO_MODE_AF_PP, af);
    bsp_gpio_config_af(ul, GPIO_MODE_AF_PP, af);
    bsp_gpio_config_af(vh, GPIO_MODE_AF_PP, af);
    bsp_gpio_config_af(vl, GPIO_MODE_AF_PP, af);
    bsp_gpio_config_af(wh, GPIO_MODE_AF_PP, af);
    bsp_gpio_config_af(wl, GPIO_MODE_AF_PP, af);
    bsp_tim_clock("TIM1");
    tclk = bsp_tim_clock_hz("TIM1");
    if (tclk == 0u) tclk = 72000000u;
    total = tclk / (uint32_t)pwm_hz;
    if (total < 100u) total = 100u;
    while (psc < 65535u && total / (psc + 1u) > 60000u) psc++;
    arr = total / (psc + 1u);
    if (arr < 2u) arr = 2u;

    memset(&g_bldc_htim, 0, sizeof(g_bldc_htim));
    g_bldc_htim.Instance = TIM1;
    g_bldc_htim.Init.Prescaler = psc;
    g_bldc_htim.Init.CounterMode = TIM_COUNTERMODE_UP;
    g_bldc_htim.Init.Period = arr;
    g_bldc_htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    g_bldc_htim.Init.RepetitionCounter = 0;
    g_bldc_htim.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(&g_bldc_htim) != HAL_OK) return;
    bsp_bldc_tim_oc_init(&g_bldc_htim, TIM_CHANNEL_1, 0);
    bsp_bldc_tim_oc_init(&g_bldc_htim, TIM_CHANNEL_2, 0);
    bsp_bldc_tim_oc_init(&g_bldc_htim, TIM_CHANNEL_3, 0);

    dt_ticks = ((uint32_t)deadtime_ns * (tclk / 1000000u)) / 1000u;
    if (dt_ticks > 127u) dt_ticks = 127u;
    memset(&bd, 0, sizeof(bd));
    bd.OffStateRunMode = TIM_OSSR_ENABLE;
    bd.OffStateIDLEMode = TIM_OSSI_ENABLE;
    bd.LockLevel = TIM_LOCKLEVEL_OFF;
    bd.DeadTime = (uint8_t)dt_ticks;
    bd.BreakState = TIM_BREAK_DISABLE;
    bd.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
    bd.AutomaticOutput = TIM_AUTOMATICOUTPUT_ENABLE;
    HAL_TIMEx_ConfigBreakDeadTime(&g_bldc_htim, &bd);

    HAL_TIM_PWM_Start(&g_bldc_htim, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Start(&g_bldc_htim, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&g_bldc_htim, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Start(&g_bldc_htim, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&g_bldc_htim, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Start(&g_bldc_htim, TIM_CHANNEL_3);
    g_bldc_arr = arr;
    g_bldc_active = 1;
    bsp_bldc_hal_bridge_stop("TIM1", 0);
}

void bsp_bldc_hal_bridge_set(const char *timer, int du, int dv, int dw, int mask)
{
    int duty[3];
    int i;
    uint32_t ch;
    if (!g_bldc_active || !timer || strcmp(timer, "TIM1") != 0) return;
    duty[0] = du;
    duty[1] = dv;
    duty[2] = dw;
    for (i = 0; i < 3; ++i) {
        uint32_t ccr;
        uint32_t cc_bits;
        if (duty[i] < 0) duty[i] = 0;
        if (duty[i] > 1000) duty[i] = 1000;
        ch = (i == 0) ? TIM_CHANNEL_1 : (i == 1) ? TIM_CHANNEL_2 : TIM_CHANNEL_3;
        ccr = ((uint32_t)duty[i] * (g_bldc_arr + 1u)) / 1000u;
        __HAL_TIM_SET_COMPARE(&g_bldc_htim, ch, ccr);
        /* CCxE = bit(4*i), CCxNE = bit(4*i+2) */
        cc_bits = (1u << (4 * i)) | (1u << (4 * i + 2));
        if (mask & (1 << i)) {
            TIM1->CCER |= cc_bits;
        } else {
            TIM1->CCER &= ~cc_bits;
        }
    }
}

void bsp_bldc_hal_bridge_stop(const char *timer, int brake)
{
    uint32_t all_bits = 0x0555u; /* CH1/2/3 E+NE: bits 0,2,4,6,8,10 */
    if (!g_bldc_active || !timer || strcmp(timer, "TIM1") != 0) return;
    if (brake) {
        /* 下桥臂常开：占空比 0%，三相全部使能 */
        __HAL_TIM_SET_COMPARE(&g_bldc_htim, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&g_bldc_htim, TIM_CHANNEL_2, 0);
        __HAL_TIM_SET_COMPARE(&g_bldc_htim, TIM_CHANNEL_3, 0);
        TIM1->CCER |= all_bits;
    } else {
        TIM1->CCER &= ~all_bits;
    }
}

/* 航模电调 PWM：TIM2/3/4 独立句柄，1us 分辨率，50~400Hz */
static TIM_HandleTypeDef g_bldc_esc_htim[4];
static int g_bldc_esc_inited[4] = {0, 0, 0, 0};
static uint32_t g_bldc_esc_chan[4] = {0, 0, 0, 0};
static int g_bldc_esc_hz[4] = {0, 0, 0, 0};
static char g_bldc_esc_pin[4][8];

static int bsp_bldc_timer_idx(const char *timer)
{
    if (!timer) return -1;
    if (strcmp(timer, "TIM1") == 0) return 0;
    if (strcmp(timer, "TIM2") == 0) return 1;
    if (strcmp(timer, "TIM3") == 0) return 2;
    if (strcmp(timer, "TIM4") == 0) return 3;
    return -1;
}

static uint32_t bsp_bldc_channel_bit(const char *channel)
{
    if (!channel) return TIM_CHANNEL_1;
    if (strstr(channel, "2")) return TIM_CHANNEL_2;
    if (strstr(channel, "3")) return TIM_CHANNEL_3;
    if (strstr(channel, "4")) return TIM_CHANNEL_4;
    return TIM_CHANNEL_1;
}

void bsp_bldc_hal_esc_write(const char *timer, const char *channel, const char *pin,
                            int hz, int pulse_us)
{
    int idx;
    uint32_t tclk, psc, arr, oc_chan;
    uint8_t af;
    TIM_HandleTypeDef *h;
    idx = bsp_bldc_timer_idx(timer);
    if (idx < 0 || idx == 0) return; /* TIM1 保留给三相桥 */
    if (hz < 50) hz = 50;
    if (hz > 400) hz = 400;
    if (pulse_us < 1000) pulse_us = 1000;
    if (pulse_us > 2000) pulse_us = 2000;
    af = bsp_bldc_timer_af(timer);
    bsp_gpio_config_af(pin, GPIO_MODE_AF_PP, af);
    bsp_tim_clock(timer);
    tclk = bsp_tim_clock_hz(timer);
    if (tclk == 0u) tclk = 72000000u;
    psc = tclk / 1000000u;
    if (psc == 0u) psc = 1u;
    arr = 1000000u / (uint32_t)hz;
    if (arr < 2001u) arr = 2001u;
    if (arr > 60000u) arr = 60000u;
    oc_chan = bsp_bldc_channel_bit(channel);
    h = &g_bldc_esc_htim[idx];
    if (g_bldc_esc_inited[idx] && g_bldc_esc_chan[idx] == oc_chan &&
        g_bldc_esc_hz[idx] == hz && pin && strcmp(g_bldc_esc_pin[idx], pin) == 0) {
        __HAL_TIM_SET_COMPARE(h, oc_chan, (uint32_t)pulse_us);
        return;
    }
    g_bldc_esc_inited[idx] = 0;
    memset(h, 0, sizeof(*h));
    h->Instance = bsp_tim_instance(timer);
    h->Init.Prescaler = psc - 1u;
    h->Init.CounterMode = TIM_COUNTERMODE_UP;
    h->Init.Period = arr - 1u;
    h->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    h->Init.RepetitionCounter = 0;
    h->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(h) != HAL_OK) return;
    bsp_bldc_tim_oc_init(h, oc_chan, (uint32_t)pulse_us);
    HAL_TIM_PWM_Start(h, oc_chan);
    __HAL_TIM_SET_COMPARE(h, oc_chan, (uint32_t)pulse_us);
    g_bldc_esc_chan[idx] = oc_chan;
    g_bldc_esc_hz[idx] = hz;
    memset(g_bldc_esc_pin[idx], 0, sizeof(g_bldc_esc_pin[idx]));
    if (pin) strncpy(g_bldc_esc_pin[idx], pin, sizeof(g_bldc_esc_pin[idx]) - 1);
    g_bldc_esc_inited[idx] = 1;
}

/* AB 正交编码器：TIM2/TIM3/TIM4 编码器模式 TI12 */
static TIM_HandleTypeDef g_bldc_enc_htim[4];
static int g_bldc_enc_inited[4] = {0, 0, 0, 0};

static int bsp_bldc_enc_idx(const char *timer)
{
    if (!timer) return -1;
    if (strcmp(timer, "TIM2") == 0) return 1;
    if (strcmp(timer, "TIM3") == 0) return 2;
    if (strcmp(timer, "TIM4") == 0) return 3;
    return -1;
}

static void bsp_bldc_encoder_pin_init(const char *pin_name, const char *timer)
{
    bsp_pin_ref_t p;
    GPIO_InitTypeDef gi;
    uint8_t af = bsp_bldc_timer_af(timer);
    if (!bsp_parse_pin(pin_name, &p)) return;
    bsp_gpio_clock_enable(p.index);
    memset(&gi, 0, sizeof(gi));
    gi.Pin = p.pin;
    gi.Pull = GPIO_PULLUP;
    gi.Speed = GPIO_SPEED_FREQ_HIGH;
#if defined(BSP_FAMILY_F4)
    gi.Mode = GPIO_MODE_AF_PP;
    gi.Alternate = af;
#else
    (void)af;
    gi.Mode = GPIO_MODE_INPUT;
#endif
    HAL_GPIO_Init(p.port, &gi);
}

int bsp_bldc_hal_encoder_init(const char *timer, const char *a_pin, const char *b_pin)
{
    int idx = bsp_bldc_enc_idx(timer);
    TIM_HandleTypeDef *h;
    TIM_Encoder_InitTypeDef enc;
    if (idx < 0) return 0;
    bsp_bldc_encoder_pin_init(a_pin, timer);
    bsp_bldc_encoder_pin_init(b_pin, timer);
    bsp_tim_clock(timer);
    h = &g_bldc_enc_htim[idx];
    memset(h, 0, sizeof(*h));
    h->Instance = bsp_tim_instance(timer);
    h->Init.Prescaler = 0;
    h->Init.CounterMode = TIM_COUNTERMODE_UP;
    h->Init.Period = 0xFFFFu;
    h->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    h->Init.RepetitionCounter = 0;
    h->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    memset(&enc, 0, sizeof(enc));
    enc.EncoderMode = TIM_ENCODERMODE_TI12;
    enc.IC1Polarity = TIM_ICPOLARITY_RISING;
    enc.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC1Prescaler = TIM_ICPSC_DIV1;
    enc.IC1Filter = 0;
    enc.IC2Polarity = TIM_ICPOLARITY_RISING;
    enc.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC2Prescaler = TIM_ICPSC_DIV1;
    enc.IC2Filter = 0;
    if (HAL_TIM_Encoder_Init(h, &enc) != HAL_OK) return 0;
    HAL_TIM_Encoder_Start(h, TIM_CHANNEL_1);
    HAL_TIM_Encoder_Start(h, TIM_CHANNEL_2);
    __HAL_TIM_SET_COUNTER(h, 0);
    g_bldc_enc_inited[idx] = 1;
    return 1;
}

int bsp_bldc_hal_encoder_read(const char *timer)
{
    int idx = bsp_bldc_enc_idx(timer);
    if (idx < 0 || !g_bldc_enc_inited[idx]) return 0;
    return (int)(int16_t)__HAL_TIM_GET_COUNTER(&g_bldc_enc_htim[idx]);
}

/* 微秒时基：DWT CYCCNT -> 32 位微秒累加器 */
uint32_t bsp_bldc_hal_micros(void)
{
    static uint32_t last_cyc = 0;
    static uint32_t acc_us = 0;
    uint32_t cyc, delta, per_us;
#if defined(DWT) && defined(CoreDebug)
    if ((CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk) == 0u) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    }
    if ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) == 0u) {
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
    cyc = DWT->CYCCNT;
    per_us = SystemCoreClock / 1000000u;
    if (per_us == 0u) per_us = 72u;
    if (last_cyc == 0u) {
        last_cyc = cyc;
        return acc_us;
    }
    delta = cyc - last_cyc;
    last_cyc = cyc;
    acc_us += delta / per_us;
    return acc_us;
#else
    return HAL_GetTick() * 1000u;
#endif
}

/* ------------------------------------------------------------------------- */
/* Four-wheel car driver: 4x TIM3 PWM + 8x direction GPIO + enable           */
/* ------------------------------------------------------------------------- */
static char g_car_pwm[4][8];
static char g_car_in1[4][8];
static char g_car_in2[4][8];
static char g_car_en[8];
static TIM_HandleTypeDef g_car_htim;
static int g_car_inited = 0;
static int g_car_ver = 0;

void bsp_car_init(const char *pwm1, const char *pwm2, const char *pwm3, const char *pwm4,
                  const char *in1_1, const char *in2_1, const char *in1_2, const char *in2_2,
                  const char *in1_3, const char *in2_3, const char *in1_4, const char *in2_4,
                  const char *en, int hz)
{
    const char *pwms[4] = {pwm1, pwm2, pwm3, pwm4};
    const char *in1s[4] = {in1_1, in1_2, in1_3, in1_4};
    const char *in2s[4] = {in2_1, in2_2, in2_3, in2_4};
    uint32_t tclk = bsp_tim_clock_hz("TIM3");
    uint32_t psc = tclk / 1000000u;
    uint32_t period;
    uint8_t af = 0;
    int i;
#if defined(BSP_FAMILY_F4)
    af = GPIO_AF2_TIM3;
#endif
    if (psc == 0) psc = 1;
    if (hz <= 0) hz = 1000;
    period = 1000000u / (uint32_t)hz;
    if (period == 0) period = 1;
    if (period > 65535u) period = 65535u;

    for (i = 0; i < 4; ++i) {
        bsp_pin_copy(g_car_pwm[i], sizeof(g_car_pwm[i]), pwms[i]);
        bsp_pin_copy(g_car_in1[i], sizeof(g_car_in1[i]), in1s[i]);
        bsp_pin_copy(g_car_in2[i], sizeof(g_car_in2[i]), in2s[i]);
        bsp_gpio_init(g_car_in1[i], BSP_GPIO_OUT_PP);
        bsp_gpio_write(g_car_in1[i], 0);
        bsp_gpio_init(g_car_in2[i], BSP_GPIO_OUT_PP);
        bsp_gpio_write(g_car_in2[i], 0);
        bsp_gpio_config_af(g_car_pwm[i], GPIO_MODE_AF_PP, af);
    }
    bsp_pin_copy(g_car_en, sizeof(g_car_en), en);
    if (g_car_en[0]) {
        bsp_gpio_init(g_car_en, BSP_GPIO_OUT_PP);
        bsp_gpio_write(g_car_en, 1);
    }

    bsp_tim_clock("TIM3");
    memset(&g_car_htim, 0, sizeof(g_car_htim));
    g_car_htim.Instance = TIM3;
    g_car_htim.Init.Prescaler = psc - 1u;
    g_car_htim.Init.CounterMode = TIM_COUNTERMODE_UP;
    g_car_htim.Init.Period = period - 1u;
    g_car_htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    g_car_htim.Init.RepetitionCounter = 0;
    g_car_htim.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(&g_car_htim) != HAL_OK) return;
    for (i = 0; i < 4; ++i) {
        TIM_OC_InitTypeDef oc;
        uint32_t ch = (i == 0) ? TIM_CHANNEL_1 : (i == 1) ? TIM_CHANNEL_2 : (i == 2) ? TIM_CHANNEL_3 : TIM_CHANNEL_4;
        memset(&oc, 0, sizeof(oc));
        oc.OCMode = TIM_OCMODE_PWM1;
        oc.Pulse = 0;
        oc.OCPolarity = TIM_OCPOLARITY_HIGH;
        oc.OCFastMode = TIM_OCFAST_DISABLE;
        HAL_TIM_PWM_ConfigChannel(&g_car_htim, &oc, ch);
        HAL_TIM_PWM_Start(&g_car_htim, ch);
    }
    g_car_ver = 0;
    g_car_inited = 1;
}

void bsp_car_set_motor(int motor, int speed)
{
    uint32_t ch;
    uint32_t pwm;
    uint32_t arr;
    if (!g_car_inited || motor < 0 || motor > 3) return;
    if (speed > 1000) speed = 1000;
    if (speed < -1000) speed = -1000;
    ch = (motor == 0) ? TIM_CHANNEL_1 : (motor == 1) ? TIM_CHANNEL_2 : (motor == 2) ? TIM_CHANNEL_3 : TIM_CHANNEL_4;
    if (speed == 0) {
        bsp_gpio_write(g_car_in1[motor], 0);
        bsp_gpio_write(g_car_in2[motor], 0);
        __HAL_TIM_SET_COMPARE(&g_car_htim, ch, 0);
        return;
    }
    if (speed > 0) {
        pwm = (uint32_t)speed;
        bsp_gpio_write(g_car_in1[motor], 1);
        bsp_gpio_write(g_car_in2[motor], 0);
    } else {
        pwm = (uint32_t)(-speed);
        bsp_gpio_write(g_car_in1[motor], 0);
        bsp_gpio_write(g_car_in2[motor], 1);
    }
    arr = __HAL_TIM_GET_AUTORELOAD(&g_car_htim);
    if (pwm > arr) pwm = arr;
    __HAL_TIM_SET_COMPARE(&g_car_htim, ch, pwm);
}

void bsp_car_move(int action, int speed)
{
    switch (action) {
    case 1: /* forward: right side reversed, left side forward */
        bsp_car_set_motor(0, -speed);
        bsp_car_set_motor(1, -speed);
        bsp_car_set_motor(2, speed);
        bsp_car_set_motor(3, speed);
        break;
    case 2: /* backward */
        bsp_car_set_motor(0, speed);
        bsp_car_set_motor(1, speed);
        bsp_car_set_motor(2, -speed);
        bsp_car_set_motor(3, -speed);
        break;
    case 3: /* left */
        bsp_car_set_motor(0, -speed);
        bsp_car_set_motor(1, -speed);
        bsp_car_set_motor(2, -speed);
        bsp_car_set_motor(3, -speed);
        break;
    case 4: /* right */
        bsp_car_set_motor(0, speed);
        bsp_car_set_motor(1, speed);
        bsp_car_set_motor(2, speed);
        bsp_car_set_motor(3, speed);
        break;
    default: /* stop */
        bsp_car_set_motor(0, 0);
        bsp_car_set_motor(1, 0);
        bsp_car_set_motor(2, 0);
        bsp_car_set_motor(3, 0);
        break;
    }
}

void bsp_car_flash_led(const char *pin, int times, int ms)
{
    int i;
    if (!pin || !pin[0]) return;
    if (times < 0) times = 0;
    if (ms <= 0) ms = 150;
    for (i = 0; i < times; ++i) {
        bsp_gpio_write(pin, 1);
        bsp_delay_ms((unsigned)ms);
        bsp_gpio_write(pin, 0);
        bsp_delay_ms((unsigned)ms);
    }
}

void bsp_car_avoidance(int distance_cm, int threshold, int forward_speed, int backward_speed, const char *led_pin)
{
    if (distance_cm > 0 && distance_cm < threshold) {
        bsp_car_move(0, 0);
        bsp_delay_ms(2000);
        bsp_car_move(2, backward_speed);
        bsp_delay_ms(500);
        return;
    }
    bsp_car_move(1, forward_speed);
    bsp_delay_ms(500);
    switch (g_car_ver) {
    case 0:
        if (led_pin && led_pin[0]) bsp_gpio_write(led_pin, 1);
        bsp_car_move(1, forward_speed);
        bsp_delay_ms(500);
        g_car_ver = 1;
        break;
    case 1:
        if (led_pin && led_pin[0]) bsp_gpio_write(led_pin, 0);
        bsp_car_move(3, forward_speed);
        bsp_delay_ms(500);
        g_car_ver = 2;
        break;
    case 2:
        if (led_pin && led_pin[0]) bsp_gpio_write(led_pin, 1);
        bsp_car_move(1, forward_speed);
        bsp_delay_ms(500);
        g_car_ver = 3;
        break;
    case 3:
        if (led_pin && led_pin[0]) bsp_gpio_write(led_pin, 0);
        bsp_car_move(4, forward_speed);
        bsp_delay_ms(500);
        if (led_pin && led_pin[0]) bsp_gpio_write(led_pin, 1);
        bsp_delay_ms(500);
        g_car_ver = 4;
        break;
    case 4:
        if (led_pin && led_pin[0]) bsp_gpio_write(led_pin, 0);
        bsp_car_move(1, forward_speed);
        bsp_delay_ms(500);
        g_car_ver = 5;
        break;
    case 5:
        if (led_pin && led_pin[0]) bsp_gpio_write(led_pin, 1);
        bsp_car_move(3, forward_speed);
        bsp_delay_ms(500);
        g_car_ver = 0;
        break;
    default:
        g_car_ver = 0;
        break;
    }
}

/* ------------------------------------------------------------------------- */
/* Signal & measurement: DDS arbitrary waveform, oscilloscope, power meter   */
/* ------------------------------------------------------------------------- */

static const int16_t bsp_sin_tab[65] = {
    0, 3212, 6393, 9512, 12540, 15447, 18205, 20788, 23170, 25330, 27245, 28905, 30273, 31357, 32138, 32610,
    32767, 32610, 32138, 31357, 30273, 28905, 27245, 25330, 23170, 20788, 18205, 15447, 12540, 9512, 6393, 3212,
    0, -3212, -6393, -9512, -12540, -15447, -18205, -20788, -23170, -25330, -27245, -28905, -30273, -31357, -32138, -32610,
    -32767, -32610, -32138, -31357, -30273, -28905, -27245, -25330, -23170, -20788, -18205, -15447, -12540, -9512, -6393, -3212, 0
};

static int32_t bsp_sin_phase(uint32_t phase)
{
    uint32_t idx = phase >> 26;
    int32_t frac = (int32_t)((phase >> 10) & 0xFFFFu);
    int32_t a = bsp_sin_tab[idx];
    int32_t b = bsp_sin_tab[idx + 1];
    return a + ((b - a) * frac) / 65536;
}

static int32_t bsp_cos_phase(uint32_t phase)
{
    return bsp_sin_phase(phase + 0x40000000u);
}

static uint32_t bsp_isqrt64(uint64_t x)
{
    uint64_t res = 0;
    uint64_t bit = 1ULL << 62;
    while (bit > x) bit >>= 2;
    while (bit) {
        if (x >= res + bit) {
            x -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)res;
}

static int bsp_wave_on = 0;
static int bsp_wave_idx = 2;
static uint32_t bsp_wave_oc = TIM_CHANNEL_1;
static uint32_t bsp_wave_period = 50;
static uint32_t bsp_wave_phase = 0;
static uint32_t bsp_wave_step = 0;
static int bsp_wave_kind = 0;
static int bsp_wave_harm = 5;
static int bsp_wave_amp = 80;
static int bsp_wave_bias = 50;
static int bsp_wave_carrier = 20000;
static int bsp_wave_fcos[16];
static int bsp_wave_fsin[16];

static int32_t bsp_wave_sample(uint32_t phase)
{
    int64_t val = 0;
    int n;
    if (bsp_wave_kind == 0) {
        val = bsp_sin_phase(phase);
    } else if (bsp_wave_kind == 1) {
        val = bsp_cos_phase(phase);
    } else if (bsp_wave_kind == 2) {
        val = (phase < 0x80000000u) ? 32767 : -32767;
    } else if (bsp_wave_kind == 3) {
        if (phase < 0x40000000u) val = (int32_t)(phase >> 15);
        else if (phase < 0x80000000u) val = (int32_t)((0x80000000u - phase) >> 15);
        else if (phase < 0xC0000000u) val = -(int32_t)((phase - 0x80000000u) >> 15);
        else val = -(int32_t)((0xFFFFFFFFu - phase) >> 15);
    } else if (bsp_wave_kind == 4) {
        val = (int32_t)(phase >> 16) - 32767;
    } else if (bsp_wave_kind == 5) {
        for (n = 1; n <= bsp_wave_harm; n += 2) {
            int32_t s = bsp_sin_phase((uint32_t)n * phase);
            val += (int64_t)(41721L / n) * s / 32767;
        }
        if (val > 32767) val = 32767;
        if (val < -32767) val = -32767;
    } else if (bsp_wave_kind == 6) {
        for (n = 1; n <= bsp_wave_harm; n += 2) {
            int32_t c = 26554 / (n * n);
            int32_t s;
            if (((n - 1) / 2) & 1) c = -c;
            s = bsp_sin_phase((uint32_t)n * phase);
            val += (int64_t)c * s / 32767;
        }
        if (val > 32767) val = 32767;
        if (val < -32767) val = -32767;
    } else if (bsp_wave_kind == 7) {
        for (n = 1; n <= bsp_wave_harm; n++) {
            int32_t c = 20860 / n;
            int32_t s;
            if ((n & 1) == 0) c = -c;
            s = bsp_sin_phase((uint32_t)n * phase);
            val += (int64_t)c * s / 32767;
        }
        if (val > 32767) val = 32767;
        if (val < -32767) val = -32767;
    } else {
        for (n = 1; n < 16; n++) {
            int32_t s = bsp_sin_phase((uint32_t)n * phase);
            int32_t c = bsp_cos_phase((uint32_t)n * phase);
            val += (int64_t)c * bsp_wave_fcos[n] / 1000;
            val += (int64_t)s * bsp_wave_fsin[n] / 1000;
        }
        if (val > 32767) val = 32767;
        if (val < -32767) val = -32767;
    }
    return (int32_t)val;
}

static void bsp_wave_tick(void)
{
    int32_t raw;
    int64_t duty_q15;
    uint32_t pulse;
    bsp_wave_phase += bsp_wave_step;
    raw = bsp_wave_sample(bsp_wave_phase);
    duty_q15 = (int64_t)bsp_wave_bias * 32767 / 100
             + (int64_t)raw * bsp_wave_amp * 16384 / (100 * 32767);
    if (duty_q15 < 0) duty_q15 = 0;
    if (duty_q15 > 32767) duty_q15 = 32767;
    pulse = (uint32_t)(duty_q15 * (int64_t)(bsp_wave_period > 0 ? bsp_wave_period - 1u : 1u) / 32767);
    __HAL_TIM_SET_COMPARE(&bsp_pwm_htim[bsp_wave_idx], bsp_wave_oc, pulse);
}

static void bsp_wave_irq_enable(int idx, int enable)
{
#if defined(BSP_FAMILY_F1)
    if (idx == 0) {
        if (enable) { HAL_NVIC_SetPriority(TIM1_UP_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM1_UP_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM1_UP_IRQn);
    } else if (idx == 1) {
        if (enable) { HAL_NVIC_SetPriority(TIM2_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM2_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM2_IRQn);
    } else if (idx == 2) {
        if (enable) { HAL_NVIC_SetPriority(TIM3_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM3_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM3_IRQn);
    } else {
        if (enable) { HAL_NVIC_SetPriority(TIM4_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM4_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM4_IRQn);
    }
#else
    if (idx == 0) {
        if (enable) { HAL_NVIC_SetPriority(TIM1_UP_TIM10_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM1_UP_TIM10_IRQn);
    } else if (idx == 1) {
        if (enable) { HAL_NVIC_SetPriority(TIM2_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM2_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM2_IRQn);
    } else if (idx == 2) {
        if (enable) { HAL_NVIC_SetPriority(TIM3_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM3_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM3_IRQn);
    } else {
        if (enable) { HAL_NVIC_SetPriority(TIM4_IRQn, 1, 0); HAL_NVIC_EnableIRQ(TIM4_IRQn); }
        else HAL_NVIC_DisableIRQ(TIM4_IRQn);
    }
#endif
}

static uint32_t bsp_wave_phase_from_deg(int deg)
{
    deg = ((deg % 360) + 360) % 360;
    return (uint32_t)(((uint64_t)(uint32_t)deg << 32) / 360u);
}

void bsp_wave_start(const char *timer, const char *channel, const char *pin,
                    int kind, int freq_hz, int carrier_hz, int harmonics,
                    int amp_pct, int bias_pct, int phase_deg)
{
    int idx;
    if (carrier_hz < 1000) carrier_hz = 1000;
    if (carrier_hz > 200000) carrier_hz = 200000;
    if (freq_hz < 1) freq_hz = 100;
    if (freq_hz * 2 > carrier_hz) freq_hz = carrier_hz / 2;
    if (harmonics < 1) harmonics = 1;
    if (harmonics > 15) harmonics = 15;
    if (amp_pct < 0) amp_pct = 0;
    if (amp_pct > 100) amp_pct = 100;
    if (bias_pct < 0) bias_pct = 0;
    if (bias_pct > 100) bias_pct = 100;
    bsp_wave_kind = kind;
    bsp_wave_harm = harmonics;
    bsp_wave_amp = amp_pct;
    bsp_wave_bias = bias_pct;
    bsp_wave_carrier = carrier_hz;
    bsp_wave_period = 1000000u / (uint32_t)carrier_hz;
    if (bsp_wave_period < 2) bsp_wave_period = 2;
    bsp_pwm_output(timer, channel, pin, carrier_hz, bias_pct);
    idx = bsp_pwm_idx(timer);
    bsp_wave_idx = idx;
    bsp_wave_oc = bsp_pwm_channel(channel);
    bsp_wave_step = (uint32_t)(((uint64_t)(uint32_t)freq_hz << 32) / (uint32_t)carrier_hz);
    if (bsp_wave_step == 0) bsp_wave_step = 1;
    bsp_wave_phase = bsp_wave_phase_from_deg(phase_deg);
    bsp_wave_on = 1;
    __HAL_TIM_CLEAR_FLAG(&bsp_pwm_htim[idx], TIM_FLAG_UPDATE);
    __HAL_TIM_ENABLE_IT(&bsp_pwm_htim[idx], TIM_IT_UPDATE);
    bsp_wave_irq_enable(idx, 1);
}

void bsp_wave_update(int freq_hz, int amp_pct, int bias_pct, int phase_deg)
{
    if (freq_hz < 1) freq_hz = 1;
    if (bsp_wave_carrier > 0 && freq_hz * 2 > bsp_wave_carrier) freq_hz = bsp_wave_carrier / 2;
    if (amp_pct < 0) amp_pct = 0;
    if (amp_pct > 100) amp_pct = 100;
    if (bias_pct < 0) bias_pct = 0;
    if (bias_pct > 100) bias_pct = 100;
    bsp_wave_amp = amp_pct;
    bsp_wave_bias = bias_pct;
    if (bsp_wave_carrier > 0) {
        bsp_wave_step = (uint32_t)(((uint64_t)(uint32_t)freq_hz << 32) / (uint32_t)bsp_wave_carrier);
        if (bsp_wave_step == 0) bsp_wave_step = 1;
    }
    if (bsp_wave_on) bsp_wave_phase = bsp_wave_phase_from_deg(phase_deg);
}

void bsp_wave_stop(void)
{
    if (bsp_wave_idx >= 0 && bsp_wave_idx < 4) {
        __HAL_TIM_DISABLE_IT(&bsp_pwm_htim[bsp_wave_idx], TIM_IT_UPDATE);
        HAL_TIM_PWM_Stop(&bsp_pwm_htim[bsp_wave_idx], bsp_wave_oc);
        bsp_wave_irq_enable(bsp_wave_idx, 0);
    }
    bsp_wave_on = 0;
}

void bsp_fourier_set_coeff(int harmonic, int cos_x1000, int sin_x1000)
{
    if (harmonic >= 1 && harmonic < 16) {
        bsp_wave_fcos[harmonic] = cos_x1000;
        bsp_wave_fsin[harmonic] = sin_x1000;
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (bsp_wave_on && htim == &bsp_pwm_htim[bsp_wave_idx]) {
        bsp_wave_tick();
    }
}

#if defined(BSP_FAMILY_F1)
void TIM1_UP_IRQHandler(void) { HAL_TIM_IRQHandler(&bsp_pwm_htim[0]); }
#else
void TIM1_UP_TIM10_IRQHandler(void) { HAL_TIM_IRQHandler(&bsp_pwm_htim[0]); }
#endif
void TIM2_IRQHandler(void) { HAL_TIM_IRQHandler(&bsp_pwm_htim[1]); }
void TIM3_IRQHandler(void) { HAL_TIM_IRQHandler(&bsp_pwm_htim[2]); }
void TIM4_IRQHandler(void) { HAL_TIM_IRQHandler(&bsp_pwm_htim[3]); }

/* ---------------------------- Oscilloscope ------------------------------- */

static ADC_HandleTypeDef bsp_scope_adc;
static int bsp_scope_adc_ready = 0;
static int bsp_scope_adc_ch = -1;
static uint16_t bsp_scope_buf[256];
static int bsp_scope_len = 0;
static int bsp_scope_rate = 10000;
static int bsp_scope_metrics[10];
static int32_t bsp_scope_fft_mag[129];
static int bsp_scope_vref_mv = 3300;
static int bsp_scope_vdiv_x10 = 10;

static void bsp_dwt_enable(void)
{
#if defined(DWT) && defined(CoreDebug)
    static int dwton = 0;
    if (!dwton) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
        dwton = 1;
    }
#endif
}

static int bsp_scope_adc_start(int channel)
{
    ADC_ChannelConfTypeDef cfg;
    if (!bsp_scope_adc_ready) {
        __HAL_RCC_ADC1_CLK_ENABLE();
#if defined(BSP_FAMILY_F1) && defined(RCC_CFGR_ADCPRE) && defined(RCC_CFGR_ADCPRE_DIV6)
        RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_ADCPRE) | RCC_CFGR_ADCPRE_DIV6;
#endif
        memset(&bsp_scope_adc, 0, sizeof(bsp_scope_adc));
        bsp_scope_adc.Instance = ADC1;
#if defined(BSP_FAMILY_F1)
        bsp_scope_adc.Init.ScanConvMode = ADC_SCAN_DISABLE;
        bsp_scope_adc.Init.ContinuousConvMode = ENABLE;
        bsp_scope_adc.Init.DiscontinuousConvMode = DISABLE;
        bsp_scope_adc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
        bsp_scope_adc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
        bsp_scope_adc.Init.NbrOfConversion = 1;
#else
        bsp_scope_adc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
        bsp_scope_adc.Init.Resolution = ADC_RESOLUTION_12B;
        bsp_scope_adc.Init.ScanConvMode = DISABLE;
        bsp_scope_adc.Init.ContinuousConvMode = ENABLE;
        bsp_scope_adc.Init.DiscontinuousConvMode = DISABLE;
        bsp_scope_adc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
        bsp_scope_adc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
        bsp_scope_adc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
        bsp_scope_adc.Init.NbrOfConversion = 1;
        bsp_scope_adc.Init.DMAContinuousRequests = DISABLE;
        bsp_scope_adc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
#endif
        if (HAL_ADC_Init(&bsp_scope_adc) != HAL_OK) return 0;
        bsp_scope_adc_ready = 1;
        bsp_scope_adc_ch = -1;
    }
    if (channel != bsp_scope_adc_ch) {
        memset(&cfg, 0, sizeof(cfg));
        cfg.Channel = bsp_adc_channel(channel);
#if defined(BSP_FAMILY_F1)
        cfg.Rank = ADC_REGULAR_RANK_1;
        cfg.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
#else
        cfg.Rank = 1;
        /* F4 HAL 的采样时间宏为 ADC_SAMPLETIME_3CYCLES（Legacy 别名 2CYCLE_5 在部分 SDK 包中缺失） */
        cfg.SamplingTime = ADC_SAMPLETIME_3CYCLES;
#endif
        if (HAL_ADC_ConfigChannel(&bsp_scope_adc, &cfg) != HAL_OK) return 0;
        bsp_scope_adc_ch = channel;
    }
    HAL_ADC_Start(&bsp_scope_adc);
    return 1;
}

static int bsp_scope_adc_read_fast(void)
{
    if (HAL_ADC_PollForConversion(&bsp_scope_adc, 2) == HAL_OK) {
        return (int)HAL_ADC_GetValue(&bsp_scope_adc);
    }
    return 0;
}

static uint32_t bsp_scope_wait_until(uint32_t target)
{
#if defined(DWT)
    while ((int32_t)(DWT->CYCCNT - target) < 0) { __NOP(); }
    return DWT->CYCCNT;
#else
    (void)target;
    return 0;
#endif
}

void bsp_scope_capture(const char *instance, int channel, int count, int rate, int trigger, int level_pct)
{
    int i = 0;
    int th, prev = 0, cur = 0, found = 0;
    uint32_t clk, period_cyc, next, start_cyc;
    (void)instance;
    if (count < 16) count = 16;
    if (count > 256) count = 256;
    if (rate < 100) rate = 100;
    if (rate > 200000) rate = 200000;
    bsp_scope_rate = rate;
    if (!bsp_scope_adc_start(channel)) { bsp_scope_len = 0; return; }
    bsp_dwt_enable();
    clk = (SystemCoreClock ? SystemCoreClock : 72000000u);
    period_cyc = clk / (uint32_t)rate;
    if (period_cyc < 2) period_cyc = 2;
    th = level_pct * 4095 / 100;
    if (th < 0) th = 0;
    if (th > 4095) th = 4095;
    if (trigger == 1 || trigger == 2) {
        uint32_t t0 = HAL_GetTick();
        prev = bsp_scope_adc_read_fast();
        while ((uint32_t)(HAL_GetTick() - t0) < 200u) {
            cur = bsp_scope_adc_read_fast();
            if ((trigger == 1 && prev <= th && cur > th) || (trigger == 2 && prev >= th && cur < th)) {
                found = 1;
                break;
            }
            prev = cur;
        }
        start_cyc = (uint32_t)DWT->CYCCNT;
        if (found) {
            bsp_scope_buf[0] = (uint16_t)(cur < 0 ? 0 : (cur > 4095 ? 4095 : cur));
            i = 1;
        }
    } else {
        start_cyc = (uint32_t)DWT->CYCCNT;
    }
    next = start_cyc + period_cyc;
    for (; i < count; i++) {
        int val;
        next = bsp_scope_wait_until(next);
        val = bsp_scope_adc_read_fast();
        if (val < 0) val = 0;
        if (val > 4095) val = 4095;
        bsp_scope_buf[i] = (uint16_t)val;
        next += period_cyc;
    }
    HAL_ADC_Stop(&bsp_scope_adc);
    bsp_scope_len = count;
}

void bsp_scope_measure(int vref_mv, int vdiv_x10)
{
    int i, n;
    int minv = 4095, maxv = 0;
    int64_t sum = 0;
    uint64_t sumsq = 0;
    int64_t scale_num, den;
    int threshold;
    int rises = 0, first_rise = -1, last_rise = -1;
    int prev_high, high_count = 0;
    if (vref_mv <= 0) vref_mv = 3300;
    if (vdiv_x10 <= 0) vdiv_x10 = 10;
    bsp_scope_vref_mv = vref_mv;
    bsp_scope_vdiv_x10 = vdiv_x10;
    n = bsp_scope_len;
    for (i = 0; i < 10; i++) bsp_scope_metrics[i] = 0;
    if (n <= 0) return;
    for (i = 0; i < n; i++) {
        int v = bsp_scope_buf[i];
        if (v < minv) minv = v;
        if (v > maxv) maxv = v;
        sum += v;
        sumsq += (uint64_t)((uint32_t)v * (uint32_t)v);
    }
    scale_num = (int64_t)vref_mv * vdiv_x10;
    den = 40950;
    bsp_scope_metrics[0] = (int)((int64_t)(maxv - minv) * scale_num / den);
    bsp_scope_metrics[1] = (int)((int64_t)bsp_isqrt64(sumsq / (uint64_t)n) * scale_num / den);
    bsp_scope_metrics[2] = (int)((sum / n) * scale_num / den);
    bsp_scope_metrics[3] = (int)((int64_t)maxv * scale_num / den);
    bsp_scope_metrics[4] = (int)((int64_t)minv * scale_num / den);
    if (maxv > minv) {
        threshold = (minv + maxv) / 2;
        prev_high = (bsp_scope_buf[0] >= threshold) ? 1 : 0;
        for (i = 0; i < n; i++) {
            int hi = (bsp_scope_buf[i] >= threshold) ? 1 : 0;
            if (hi) high_count++;
            if (!prev_high && hi) {
                rises++;
                if (first_rise < 0) first_rise = i;
                last_rise = i;
            }
            prev_high = hi;
        }
        if (rises >= 2 && last_rise > first_rise) {
            int span = last_rise - first_rise;
            int high_in = 0;
            bsp_scope_metrics[5] = (int)((int64_t)(rises - 1) * bsp_scope_rate / span);
            for (i = first_rise; i < last_rise; i++) {
                if (bsp_scope_buf[i] >= threshold) high_in++;
            }
            bsp_scope_metrics[6] = high_in * 1000 / span;
        } else if (rises == 1) {
            bsp_scope_metrics[6] = high_count * 1000 / n;
        }
    }
}

void bsp_scope_fft(int rate)
{
    int n, k, i, max_k = 0;
    int64_t mean = 0;
    uint64_t max_mag2 = 0;
    uint64_t fund_mag = 0;
    uint64_t harm_sq = 0;
    uint64_t amp_milli;
    int thd_milli = 0;
    if (rate <= 0) rate = bsp_scope_rate;
    n = bsp_scope_len;
    bsp_scope_metrics[7] = 0;
    bsp_scope_metrics[8] = 0;
    bsp_scope_metrics[9] = 0;
    if (n < 16) return;
    for (i = 0; i < n; i++) mean += bsp_scope_buf[i];
    mean /= n;
    for (k = 0; k <= n / 2; k++) bsp_scope_fft_mag[k] = 0;
    for (k = 1; k <= n / 2; k++) {
        int64_t re = 0, im = 0;
        uint64_t mag2, mag;
        for (i = 0; i < n; i++) {
            uint32_t phase = (uint32_t)((((uint64_t)(uint32_t)k * (uint64_t)(uint32_t)i) << 32) / (uint64_t)(uint32_t)n);
            int32_t s = bsp_sin_phase(phase);
            int32_t c = bsp_cos_phase(phase);
            int32_t x = (int32_t)bsp_scope_buf[i] - (int32_t)mean;
            re += (int64_t)x * c;
            im += (int64_t)x * s;
        }
        mag2 = (uint64_t)(re * re + im * im);
        mag = (uint64_t)bsp_isqrt64(mag2);
        bsp_scope_fft_mag[k] = (int32_t)mag;
        if (mag2 > max_mag2) {
            max_mag2 = mag2;
            max_k = k;
            fund_mag = mag;
        }
    }
    if (max_k > 0) {
        bsp_scope_metrics[7] = (int)((int64_t)max_k * rate / n);
        amp_milli = (uint64_t)((uint64_t)fund_mag * 2000ULL / (uint64_t)n);
        bsp_scope_metrics[8] = (int)((int64_t)amp_milli * bsp_scope_vref_mv * bsp_scope_vdiv_x10 / 40950000LL);
        for (k = 2; k <= 5; k++) {
            int kk = max_k * k;
            if (kk <= n / 2) {
                uint64_t m = (uint64_t)(bsp_scope_fft_mag[kk] < 0 ? -bsp_scope_fft_mag[kk] : bsp_scope_fft_mag[kk]);
                harm_sq += m * m;
            }
        }
        if (fund_mag > 0) thd_milli = (int)(bsp_isqrt64(harm_sq) * 1000ULL / fund_mag);
        bsp_scope_metrics[9] = thd_milli;
    }
}

int bsp_scope_metric(int metric)
{
    if (metric < 0 || metric >= 10) return 0;
    return bsp_scope_metrics[metric];
}

void bsp_scope_render_bitmap(uint8_t *buf, int w, int h)
{
    int bytes, x, y, n, minv = 4095, maxv = 0;
    int prev_y = -1;
    if (!buf || w <= 0 || h <= 0) return;
    bytes = (w + 7) / 8;
    memset(buf, 0, (size_t)bytes * (size_t)h);
    n = bsp_scope_len;
    if (n < 2) return;
    for (x = 0; x < n; x++) {
        int v = bsp_scope_buf[x];
        if (v < minv) minv = v;
        if (v > maxv) maxv = v;
    }
    if (maxv <= minv) maxv = minv + 1;
    for (x = 0; x < w; x++) {
        int idx = (int)((int64_t)x * (n - 1) / (w - 1));
        int v = bsp_scope_buf[idx];
        int py = h - 1 - (int)((int64_t)(v - minv) * (h - 1) / (maxv - minv));
        int y0 = prev_y < 0 ? py : (prev_y < py ? prev_y : py);
        int y1 = prev_y < 0 ? py : (prev_y > py ? prev_y : py);
        if (py < 0) py = 0;
        if (py >= h) py = h - 1;
        y0 = y0 < 0 ? 0 : (y0 >= h ? h - 1 : y0);
        y1 = y1 < 0 ? 0 : (y1 >= h ? h - 1 : y1);
        for (y = y0; y <= y1; y++) {
            buf[y * bytes + (x >> 3)] |= (uint8_t)(0x80u >> (x & 7));
        }
        prev_y = py;
    }
}

void bsp_scope_uart_dump(const char *instance, int max_points)
{
    int i, n = bsp_scope_len;
    char line[16];
    if (max_points <= 0 || max_points > n) max_points = n;
    for (i = 0; i < max_points; i++) {
        snprintf(line, sizeof(line), "%d\r\n", (int)bsp_scope_buf[i]);
        bsp_uart_send(instance, line);
    }
}

/* ------------------------------ Power meter ------------------------------ */

static int bsp_power_vch = 0;
static int bsp_power_ich = 1;
static int bsp_power_vref_mv = 3300;
static int bsp_power_vdiv_x10 = 10;
static int bsp_power_mv_per_a = 100;
static int bsp_power_izero_pct = 0;
static int bsp_power_samples = 128;
static int bsp_power_rate = 2000;
static int bsp_power_metrics[7];
static int64_t bsp_power_energy_mj = 0;
static uint32_t bsp_power_last_ms = 0;
static uint16_t bsp_power_vbuf[256];

void bsp_power_init(int v_ch, int i_ch, int vref_mv, int vdiv_x10, int mv_per_a, int i_zero_pct, int samples, int rate)
{
    bsp_power_vch = v_ch < 0 ? 0 : (v_ch > 9 ? 9 : v_ch);
    bsp_power_ich = i_ch < 0 ? 0 : (i_ch > 9 ? 9 : i_ch);
    bsp_power_vref_mv = vref_mv > 0 ? vref_mv : 3300;
    bsp_power_vdiv_x10 = vdiv_x10 > 0 ? vdiv_x10 : 10;
    bsp_power_mv_per_a = mv_per_a > 0 ? mv_per_a : 100;
    bsp_power_izero_pct = i_zero_pct < 0 ? 0 : (i_zero_pct > 100 ? 100 : i_zero_pct);
    bsp_power_samples = samples < 16 ? 16 : (samples > 256 ? 256 : samples);
    bsp_power_rate = rate > 0 ? rate : 2000;
    bsp_power_energy_mj = 0;
    bsp_power_last_ms = 0;
    memset(bsp_power_metrics, 0, sizeof(bsp_power_metrics));
}

void bsp_power_reset(void)
{
    bsp_power_energy_mj = 0;
    bsp_power_last_ms = 0;
    memset(bsp_power_metrics, 0, sizeof(bsp_power_metrics));
}

void bsp_power_measure(void)
{
    int i, n = bsp_power_samples;
    int zero = bsp_power_izero_pct * 4095 / 100;
    int minv = 4095, maxv = 0;
    uint64_t sumv2 = 0, sumi2 = 0;
    int64_t sumvi = 0;
    uint64_t v_rms_raw, i_rms_raw;
    int64_t vrms_mv, irms_ma, p_mw, s_mva;
    uint32_t now;
    if (n < 16) n = 16;
    if (n > 256) n = 256;
    for (i = 0; i < n; i++) {
        int rv = bsp_adc_read("ADC1", bsp_power_vch);
        int ri = bsp_adc_read("ADC1", bsp_power_ich) - zero;
        if (rv < 0) rv = 0;
        if (rv > 4095) rv = 4095;
        bsp_power_vbuf[i] = (uint16_t)rv;
        if (rv < minv) minv = rv;
        if (rv > maxv) maxv = rv;
        sumv2 += (uint64_t)((uint32_t)rv * (uint32_t)rv);
        sumi2 += (uint64_t)((int64_t)ri * (int64_t)ri);
        sumvi += (int64_t)rv * (int64_t)ri;
    }
    v_rms_raw = (uint64_t)bsp_isqrt64(sumv2 / (uint64_t)n);
    i_rms_raw = (uint64_t)bsp_isqrt64(sumi2 / (uint64_t)n);
    vrms_mv = (int64_t)v_rms_raw * bsp_power_vref_mv * bsp_power_vdiv_x10 / 40950LL;
    irms_ma = (int64_t)i_rms_raw * bsp_power_vref_mv * 1000LL / (4095LL * bsp_power_mv_per_a);
    p_mw = sumvi / n;
    p_mw = p_mw * (int64_t)bsp_power_vref_mv * bsp_power_vdiv_x10 / 40950LL;
    p_mw = p_mw * (int64_t)bsp_power_vref_mv * 1000LL / (4095LL * bsp_power_mv_per_a);
    p_mw /= 1000LL;
    s_mva = vrms_mv * irms_ma / 1000LL;
    bsp_power_metrics[0] = (int)vrms_mv;
    bsp_power_metrics[1] = (int)irms_ma;
    bsp_power_metrics[2] = (int)p_mw;
    bsp_power_metrics[3] = (int)s_mva;
    bsp_power_metrics[4] = s_mva > 0 ? (int)(p_mw * 1000LL / s_mva) : 0;
    if (bsp_power_metrics[4] < 0) bsp_power_metrics[4] = 0;
    if (bsp_power_metrics[4] > 1000) bsp_power_metrics[4] = 1000;
    bsp_power_metrics[6] = 0;
    if (maxv - minv > 30) {
        int th = (minv + maxv) / 2;
        int prev_hi = (bsp_power_vbuf[0] >= th);
        int rises = 0, first_rise = -1, last_rise = -1;
        for (i = 0; i < n; i++) {
            int hi = (bsp_power_vbuf[i] >= th);
            if (!prev_hi && hi) {
                rises++;
                if (first_rise < 0) first_rise = i;
                last_rise = i;
            }
            prev_hi = hi;
        }
        if (rises >= 2 && last_rise > first_rise) {
            bsp_power_metrics[6] = (int)((int64_t)(rises - 1) * bsp_power_rate / (last_rise - first_rise));
        }
    }
    now = HAL_GetTick();
    if (bsp_power_last_ms != 0 && now > bsp_power_last_ms) {
        bsp_power_energy_mj += p_mw * (int64_t)(now - bsp_power_last_ms) / 1000LL;
    } else {
        int64_t window_ms = (int64_t)n * 1000LL / (bsp_power_rate > 0 ? bsp_power_rate : 2000);
        bsp_power_energy_mj += p_mw * window_ms / 1000LL;
    }
    bsp_power_last_ms = now;
    if (bsp_power_energy_mj > 2000000000LL) bsp_power_energy_mj = 2000000000LL;
    bsp_power_metrics[5] = (int)bsp_power_energy_mj;
}

int bsp_power_metric(int metric)
{
    if (metric < 0 || metric >= 7) return 0;
    return bsp_power_metrics[metric];
}

/* ------------------------------------------------------------------------- */
/* Clock / pinmux / NVIC / DMA                                               */
/* ------------------------------------------------------------------------- */
BSP_WEAK void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc;
    RCC_ClkInitTypeDef clk;
    memset(&osc, 0, sizeof(osc));
    memset(&clk, 0, sizeof(clk));
#if defined(BSP_FAMILY_F1)
#if defined(STM32F100xB) || defined(STM32F100xE)
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) return;
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSE;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_0);
#else
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) return;
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2);
#endif
#else /* STM32F4 */
#if defined(STM32F401xC) || defined(STM32F401xE) || defined(STM32F410Cx) || defined(STM32F410Rx) || defined(STM32F410Tx) || defined(STM32F411xE) || defined(STM32F412Cx) || defined(STM32F412Rx) || defined(STM32F412Vx) || defined(STM32F412Zx) || defined(STM32F413xx) || defined(STM32F423xx)
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 8;
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV4;
    osc.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) return;
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2);
#else
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 8;
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) return;
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5);
#endif
#endif
}

void bsp_clock_config(const char *source, int sysclk_hz)
{
    (void)source;
    (void)sysclk_hz;
    SystemClock_Config();
}

void bsp_pinmux_config(const char *pin, const char *af)
{
    uint8_t af_num = 0;
    if (!pin) return;
    if (af) {
        if (strstr(af, "I2C")) af_num = GPIO_AF4_I2C1;
        else if (strstr(af, "SPI")) af_num = GPIO_AF5_SPI1;
        else if (strstr(af, "USART") || strstr(af, "UART")) af_num = GPIO_AF7_USART1;
        else if (strstr(af, "TIM")) af_num = GPIO_AF2_TIM3;
    }
    bsp_gpio_config_af(pin, strcmp(pin, "") == 0 ? GPIO_MODE_INPUT : GPIO_MODE_AF_PP, af_num);
}

void bsp_nvic_set_priority(const char *irq, int preempt, int sub)
{
    IRQn_Type irqn;
    if (!irq) return;
    if (strstr(irq, "USART1")) irqn = USART1_IRQn;
#ifdef USART2
    else if (strstr(irq, "USART2")) irqn = USART2_IRQn;
#endif
#ifdef USART3
    else if (strstr(irq, "USART3")) irqn = USART3_IRQn;
#endif
#if defined(UART4) && defined(UART4_IRQn)
    else if (strstr(irq, "UART4")) irqn = UART4_IRQn;
#endif
#if defined(UART5) && defined(UART5_IRQn)
    else if (strstr(irq, "UART5")) irqn = UART5_IRQn;
#endif
#if defined(USART6) && defined(USART6_IRQn)
    else if (strstr(irq, "USART6")) irqn = USART6_IRQn;
#endif
    else if (strstr(irq, "EXTI0")) irqn = EXTI0_IRQn;
    else if (strstr(irq, "EXTI1")) irqn = EXTI1_IRQn;
    else if (strstr(irq, "EXTI2")) irqn = EXTI2_IRQn;
    else if (strstr(irq, "EXTI3")) irqn = EXTI3_IRQn;
    else if (strstr(irq, "EXTI4")) irqn = EXTI4_IRQn;
#if defined(BSP_FAMILY_F1)
    else if (strstr(irq, "TIM1")) irqn = TIM1_UP_IRQn;
#else
    else if (strstr(irq, "TIM1")) irqn = TIM1_UP_TIM10_IRQn;
#endif
    else if (strstr(irq, "TIM2")) irqn = TIM2_IRQn;
    else if (strstr(irq, "TIM3")) irqn = TIM3_IRQn;
    else if (strstr(irq, "TIM4")) irqn = TIM4_IRQn;
    else irqn = USART1_IRQn;
    HAL_NVIC_SetPriority(irqn, (uint32_t)(preempt < 0 ? 0 : preempt), (uint32_t)(sub < 0 ? 0 : sub));
    HAL_NVIC_EnableIRQ(irqn);
}

void bsp_dma_init(const char *instance, const char *channel, const char *direction, int length)
{
    (void)instance;
    (void)channel;
    (void)direction;
    (void)length;
    __HAL_RCC_DMA1_CLK_ENABLE();
}

/* ------------------------------------------------------------------------- */
/* AT / generic component wrappers                                           */
/* ------------------------------------------------------------------------- */
void bsp_component_init(int driver_id, const char *pin, const char *bus, const char *address)
{
    bsp_component_init_model(driver_id, "generic", pin, bus, address);
}

int bsp_component_read(int driver_id, const char *channel)
{
    return bsp_component_read_model(driver_id, "generic", channel);
}

void bsp_component_write(int driver_id, const char *channel, const char *value)
{
    bsp_component_write_model(driver_id, "generic", channel, value);
}

void bsp_component_on_event(int driver_id, int event, bsp_event_cb_t handler)
{
    bsp_component_on_event_model(driver_id, "generic", event, handler);
}

/* ------------------------------------------------------------------------- */
/* Model-specific component drivers (GPIO / ADC / I2C / SPI / UART)          */
/* ------------------------------------------------------------------------- */
typedef struct {
    char pin[8];
    char pin2[8];
    char pin3[8];
    char tx[8];
    char rx[8];
    char scl[8];
    char sda[8];
    const char *bus;
    const char *model;
    int addr;
    int threshold;
    int cal_low;
    int cal_high;
    unsigned ir_slot_count;
    unsigned water_flow_pulses;
    unsigned water_flow_last_ms;
    int vibration_count;
    int ir_obstacle_threshold;
    int lm393_threshold;
    unsigned sevenseg_value;
    int sevenseg_bright;
    int bh1750_last;
    int mq_r0;
    int dht_temp_x10;
    int dht_hum_x10;
    unsigned dht_last_ms;
    int dht_valid;
    int adc_ch;
    int analog;
    int curtain_state;
    int curtain_relay_mode;
    int heater_level;
} bsp_comp_ctx_t;

#define BSP_COMP_MAX 24
static bsp_comp_ctx_t g_comp_ctx[BSP_COMP_MAX];
static int g_comp_used[BSP_COMP_MAX];
static int g_comp_slot = 0;
static bsp_comp_ctx_t *g_comp_cur = &g_comp_ctx[0];

void bsp_component_select(int slot)
{
    bsp_comp_ctx_t *c;
    if (slot < 0) slot = 0;
    if (slot >= BSP_COMP_MAX) slot = BSP_COMP_MAX - 1;
    g_comp_slot = slot;
    c = &g_comp_ctx[slot];
    if (!g_comp_used[slot]) {
        strcpy(c->pin, "PA0");
        c->pin2[0] = 0;
        c->pin3[0] = 0;
        c->tx[0] = 0; c->rx[0] = 0;
        c->scl[0] = 0; c->sda[0] = 0;
        c->bus = "GPIO";
        c->model = "";
        c->addr = 0;
        c->threshold = 2048;
        c->cal_low = 0;
        c->cal_high = 4095;
        c->ir_slot_count = 0;
        c->water_flow_pulses = 0;
        c->water_flow_last_ms = 0;
        c->vibration_count = 0;
        c->ir_obstacle_threshold = 1800;
        c->lm393_threshold = 2048;
        c->sevenseg_value = 0;
        c->sevenseg_bright = 7;
        c->bh1750_last = 0;
        c->mq_r0 = 10000;
        c->dht_temp_x10 = 0;
        c->dht_hum_x10 = 0;
        c->dht_last_ms = 0;
        c->dht_valid = 0;
        c->adc_ch = 0;
        c->analog = 0;
        c->curtain_state = 0;
        c->curtain_relay_mode = 0;
        c->heater_level = 0;
        g_comp_used[slot] = 1;
    }
    g_comp_cur = c;
}

#define g_comp_pin (g_comp_cur->pin)
#define g_comp_bus (g_comp_cur->bus)
#define g_comp_model (g_comp_cur->model)
#define g_comp_addr (g_comp_cur->addr)
#define g_comp_threshold (g_comp_cur->threshold)
#define g_comp_cal_low (g_comp_cur->cal_low)
#define g_comp_cal_high (g_comp_cur->cal_high)
#define g_ir_slot_count (g_comp_cur->ir_slot_count)
#define g_water_flow_pulses (g_comp_cur->water_flow_pulses)
#define g_water_flow_last_ms (g_comp_cur->water_flow_last_ms)
#define g_vibration_count (g_comp_cur->vibration_count)
#define g_ir_obstacle_threshold (g_comp_cur->ir_obstacle_threshold)
#define g_lm393_threshold (g_comp_cur->lm393_threshold)
#define g_sevenseg_value (g_comp_cur->sevenseg_value)
#define g_sevenseg_bright (g_comp_cur->sevenseg_bright)

static int bsp_ntc_temp_x100(int adc)
{
    static const int adc_tbl[13] = {3712, 3465, 3146, 2725, 2270, 2048, 1825, 1423, 1084, 814, 609, 455, 260};
    static const int temp_tbl[13] = {-2000, -1000, 0, 1000, 2000, 2500, 3000, 4000, 5000, 6000, 7000, 8000, 10000};
    int i;
    if (adc >= adc_tbl[0]) return temp_tbl[0];
    if (adc <= adc_tbl[12]) return temp_tbl[12];
    for (i = 0; i < 12; ++i) {
        if (adc <= adc_tbl[i] && adc >= adc_tbl[i + 1]) {
            int span = adc_tbl[i] - adc_tbl[i + 1];
            if (span <= 0) span = 1;
            return temp_tbl[i] + (temp_tbl[i + 1] - temp_tbl[i]) * (adc_tbl[i] - adc) / span;
        }
    }
    return 2500;
}

static int bsp_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static void bsp_delay_us_rough(unsigned us)
{
    volatile unsigned n;
    while (us--) {
        for (n = 0; n < 8; ++n) { __NOP(); }
    }
}

/* Fast edge wait directly on the GPIO IDR register. The pin is parsed once
 * before the read loop so a 40-bit transfer never does string parsing or
 * HAL_GPIO_ReadPin calls per bit (critical at -O0). */
static int bsp_dht_wait_level_reg(bsp_pin_ref_t p, int level, uint32_t timeout_cycles, uint32_t *elapsed)
{
    int want = level ? 1 : 0;
#if defined(DWT) && defined(CoreDebug)
    uint32_t start = DWT->CYCCNT;
    uint32_t now;
    while ((((p.port->IDR & p.pin) != 0) ? 1 : 0) != want) {
        now = DWT->CYCCNT;
        if ((uint32_t)(now - start) > timeout_cycles) return 0;
    }
    if (elapsed) *elapsed = (uint32_t)(DWT->CYCCNT - start);
    return 1;
#else
    uint32_t n = 0;
    uint32_t limit = timeout_cycles ? timeout_cycles : 2000000UL;
    while ((((p.port->IDR & p.pin) != 0) ? 1 : 0) != want) {
        if (++n > limit) return 0;
    }
    if (elapsed) *elapsed = n * 20UL;
    return 1;
#endif
}

static int bsp_dht_read_raw(const char *pin, uint8_t out[5])
{
    int i, j;
    bsp_pin_ref_t p;
    uint32_t us_cyc, edge_timeout, bit_threshold, elapsed, high_cycles;
    if (!pin || !pin[0]) return 0;
    if (!bsp_parse_pin(pin, &p)) return 0;
    for (i = 0; i < 5; ++i) out[i] = 0;
    bsp_dwt_enable();
    us_cyc = SystemCoreClock / 1000000UL;
    if (us_cyc == 0) us_cyc = 72UL;
    edge_timeout = 1000UL * us_cyc; /* 1 ms per edge, no 100 ms blocking */
    bit_threshold = 45UL * us_cyc;  /* DHT11/DHT22 0 bit ~26-28us, 1 bit ~70us */
    bsp_gpio_init(pin, BSP_GPIO_OUT_PP);
    bsp_gpio_write(pin, 1);
    bsp_delay_ms(2);
    bsp_gpio_write(pin, 0);
    bsp_delay_ms(20);
    bsp_gpio_write(pin, 1);
    bsp_gpio_init(pin, BSP_GPIO_IN_PULLUP);
    /* DHT 响应：低 80us -> 高 80us -> 低 50us，随后进入 40 位数据 */
    if (!bsp_dht_wait_level_reg(p, 0, edge_timeout, &elapsed)) return 0;
    if (!bsp_dht_wait_level_reg(p, 1, edge_timeout, &elapsed)) return 0;
    if (!bsp_dht_wait_level_reg(p, 0, edge_timeout, &elapsed)) return 0;
    for (i = 0; i < 5; ++i) {
        for (j = 0; j < 8; ++j) {
            if (!bsp_dht_wait_level_reg(p, 1, edge_timeout, &elapsed)) return 0;
            if (!bsp_dht_wait_level_reg(p, 0, edge_timeout, &elapsed)) return 0;
            high_cycles = elapsed;
            out[i] = (uint8_t)((out[i] << 1) | (high_cycles > bit_threshold ? 1 : 0));
        }
    }
    return ((uint8_t)(out[0] + out[1] + out[2] + out[3]) == out[4]) ? 1 : 0;
}

/* DS18B20 单总线读取（非阻塞转换缓存）：首次调用启动 12bit 转换并返回上次值，
 * 之后每 750ms 读一次暂存器并重新启动转换，返回温度 ×10（如 253 = 25.3℃）。 */
static void bsp_ds18b20_delay_us(unsigned us)
{
#if defined(DWT) && defined(CoreDebug)
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);
    if (ticks < 1) ticks = 1;
    while ((uint32_t)(DWT->CYCCNT - start) < ticks) { }
#else
    bsp_delay_us_rough(us);
#endif
}

static int bsp_ds18b20_reset(const char *pin)
{
    int presence;
    bsp_gpio_init(pin, BSP_GPIO_OUT_OD);
    bsp_gpio_write(pin, 0);
    bsp_ds18b20_delay_us(500);
    bsp_gpio_write(pin, 1);
    bsp_ds18b20_delay_us(70);
    presence = (bsp_gpio_read(pin) == 0);
    bsp_ds18b20_delay_us(410);
    return presence;
}

static void bsp_ds18b20_write_byte(const char *pin, uint8_t value)
{
    int i;
    for (i = 0; i < 8; ++i) {
        int bit = value & 1;
        bsp_gpio_write(pin, 0);
        if (bit) {
            bsp_ds18b20_delay_us(3);
            bsp_gpio_write(pin, 1);
            bsp_ds18b20_delay_us(60);
        } else {
            bsp_ds18b20_delay_us(60);
            bsp_gpio_write(pin, 1);
            bsp_ds18b20_delay_us(3);
        }
        value >>= 1;
    }
}

static int bsp_ds18b20_read_bit(const char *pin)
{
    int bit;
    bsp_gpio_write(pin, 0);
    bsp_ds18b20_delay_us(3);
    bsp_gpio_write(pin, 1);
    bsp_ds18b20_delay_us(10);
    bit = bsp_gpio_read(pin) ? 1 : 0;
    bsp_ds18b20_delay_us(50);
    return bit;
}

static uint8_t bsp_ds18b20_read_byte(const char *pin)
{
    uint8_t v = 0;
    int i;
    for (i = 0; i < 8; ++i) {
        v = (uint8_t)((v >> 1) | (bsp_ds18b20_read_bit(pin) << 7));
    }
    return v;
}

static int bsp_ds18b20_read_x10(const char *pin)
{
    static char s_pin[12] = "";
    static uint32_t conv_start = 0;
    static int conv_pending = 0;
    static int last_x10 = 0;
    uint8_t lsb, msb;
    int16_t raw;
    if (!pin || !pin[0]) return 0;
    if (strncmp(s_pin, pin, sizeof(s_pin) - 1) != 0) {
        strncpy(s_pin, pin, sizeof(s_pin) - 1);
        s_pin[sizeof(s_pin) - 1] = '\0';
        conv_pending = 0;
        last_x10 = 0;
    }
    bsp_dwt_enable();
    if (!conv_pending) {
        if (!bsp_ds18b20_reset(pin)) return last_x10;
        bsp_ds18b20_write_byte(pin, 0xCC);
        bsp_ds18b20_write_byte(pin, 0x44);
        conv_start = bsp_millis();
        conv_pending = 1;
        return last_x10;
    }
    if ((uint32_t)(bsp_millis() - conv_start) < 750u) return last_x10;
    if (!bsp_ds18b20_reset(pin)) return last_x10;
    bsp_ds18b20_write_byte(pin, 0xCC);
    bsp_ds18b20_write_byte(pin, 0xBE);
    lsb = bsp_ds18b20_read_byte(pin);
    msb = bsp_ds18b20_read_byte(pin);
    raw = (int16_t)(((uint16_t)msb << 8) | lsb);
    last_x10 = ((int)raw * 10) / 16;
    conv_pending = 0;
    if (bsp_ds18b20_reset(pin)) {
        bsp_ds18b20_write_byte(pin, 0xCC);
        bsp_ds18b20_write_byte(pin, 0x44);
        conv_start = bsp_millis();
        conv_pending = 1;
    }
    return last_x10;
}

static int bsp_model_is_oxygen(const char *md)
{
    if (!md) return 0;
    return strstr(md, "KE-25") || strstr(md, "KE-50") || strstr(md, "KE-100") ||
           strstr(md, "SK-25") || strstr(md, "SK-50") || strstr(md, "4OX") ||
           strstr(md, "7OX") || strstr(md, "ZE03-O2") || strstr(md, "氧气") ||
           strstr(md, "电化学氧") || strstr(md, "氧含量") || strstr(md, "测氧") ||
           strstr(md, "氧电池") || strstr(md, "氧传感器") || strstr(md, "OXYGEN");
}

static int bsp_mq135_ppm_est(int ratio_x100)
{
    /* MQ-135 在 5V/RL=10k 下的典型近似曲线（Rs/R0 ×100 -> CO2 当量 ppm） */
    static const int ratio_tbl[7] = {1000, 500, 360, 200, 100, 50, 25};
    static const int ppm_tbl[7] = {100, 250, 400, 1000, 3000, 8000, 18000};
    int i;
    if (ratio_x100 >= ratio_tbl[0]) return ppm_tbl[0];
    if (ratio_x100 <= ratio_tbl[6]) return ppm_tbl[6];
    for (i = 0; i < 6; ++i) {
        if (ratio_x100 <= ratio_tbl[i] && ratio_x100 >= ratio_tbl[i + 1]) {
            int span = ratio_tbl[i] - ratio_tbl[i + 1];
            if (span <= 0) span = 1;
            return ppm_tbl[i] + (ppm_tbl[i + 1] - ppm_tbl[i]) * (ratio_tbl[i] - ratio_x100) / span;
        }
    }
    return ppm_tbl[3];
}

static void bsp_sevenseg_scan(unsigned value, int brightness, int common_cathode)
{
    static const unsigned char seg_tbl[16] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71};
    int pos, bit;
    for (pos = 0; pos < 4; ++pos) {
        unsigned digit = (value >> (4 * (3 - pos))) & 0x0F;
        unsigned seg = seg_tbl[digit & 0x0F];
        for (bit = 0; bit < 4; ++bit) {
            char pbuf[8];
            snprintf(pbuf, sizeof(pbuf), "PB%d", 12 + bit);
            bsp_gpio_write(pbuf, (bit == pos) ? (common_cathode ? 0 : 1) : (common_cathode ? 1 : 0));
        }
        for (bit = 0; bit < 8; ++bit) {
            char pbuf[8];
            int on = (seg >> bit) & 1;
            if (brightness <= 0) on = 0;
            snprintf(pbuf, sizeof(pbuf), "PB%d", bit);
            bsp_gpio_write(pbuf, common_cathode ? on : !on);
        }
        bsp_delay_ms(2);
    }
}

static int bsp_comp_parse_addr(const char *address)
{
    if (!address || !address[0] || strcmp(address, "-") == 0) return 0;
    return (int)strtol(address, NULL, 0);
}

/* 模拟传感器 ADC 通道：优先用 component.init 的地址/通道字段，
 * 未填写时按引脚推导（PA0~PA7=CH0~7，PB0~PB1=CH8~9，PC0~PC5=CH10~15），
 * 这样多个土壤/MQ135/氧气模拟传感器可以同时接不同 ADC 通道独立读取。 */
static int bsp_analog_adc_channel(const char *pin, const char *address)
{
    int ch = -1;
    if (address && address[0] && strcmp(address, "-") != 0) {
        const char *p = address;
        if ((p[0] == 'C' || p[0] == 'c') && (p[1] == 'H' || p[1] == 'h')) p += 2;
        else if (strncmp(p, "ADC", 3) == 0 || strncmp(p, "adc", 3) == 0) p += 3;
        if (*p == '_' || *p == '-') ++p;
        if (*p >= '0' && *p <= '9') ch = atoi(p);
    }
    if (ch < 0 && pin && pin[0] == 'P' && (pin[1] == 'A' || pin[1] == 'B' || pin[1] == 'C') && pin[2] >= '0' && pin[2] <= '9') {
        int n = atoi(pin + 2);
        if (pin[1] == 'A' && n <= 7) ch = n;
        else if (pin[1] == 'B' && n <= 1) ch = 8 + n;
        else if (pin[1] == 'C' && n <= 5) ch = 10 + n;
    }
    if (ch < 0) ch = 0;
    if (ch > 15) ch = 15;
    return ch;
}

/* Component pin-spec helpers: pin fields may be a single pin or a comma
 * separated list ("PB10,PB11" for UART TX/RX, "PB6,PB7" for I2C SCL/SDA,
 * "PA8,PA1,PA2" for a 3-pin curtain actuator). */
static int bsp_pin_valid_name(const char *p)
{
    if (!p) return 0;
    while (*p == ' ' || *p == '\t') ++p;
    return p[0] == 'P' && (p[1] == 'A' || p[1] == 'B' || p[1] == 'C' || p[1] == 'D') &&
           p[2] >= '0' && p[2] <= '9';
}

static void bsp_pin_copy(char *dst, size_t cap, const char *src)
{
    size_t n = 0;
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = 0; return; }
    while (*src == ' ' || *src == '\t') ++src;
    while (*src && *src != ' ' && *src != '\t' && *src != ',' && *src != ';' && *src != '|' && n + 1 < cap) {
        char c = *src++;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        dst[n++] = c;
    }
    dst[n] = 0;
}

static int bsp_split_pins(const char *spec, char out[3][16])
{
    int n = 0;
    const char *p = spec;
    if (!spec) return 0;
    while (*p && n < 3) {
        while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';' || *p == '|' || *p == '/') ++p;
        if (!*p) break;
        bsp_pin_copy(out[n], 16, p);
        if (out[n][0]) ++n;
        while (*p && *p != ' ' && *p != '\t' && *p != ',' && *p != ';' && *p != '|' && *p != '/') ++p;
    }
    return n;
}

static void bsp_uart_bus_default_pins(const char *bus, char *tx, char *rx)
{
    const char *t = "PA2", *r = "PA3";
    if (bus) {
        if (strstr(bus, "USART1") || strstr(bus, "UART1")) { t = "PA9"; r = "PA10"; }
        else if (strstr(bus, "USART2") || strstr(bus, "UART2")) { t = "PA2"; r = "PA3"; }
        else if (strstr(bus, "USART3") || strstr(bus, "UART3")) { t = "PB10"; r = "PB11"; }
        else if (strstr(bus, "UART4")) { t = "PC10"; r = "PC11"; }
        else if (strstr(bus, "UART5")) { t = "PC12"; r = "PD2"; }
        else if (strstr(bus, "USART6") || strstr(bus, "UART6")) { t = "PC6"; r = "PC7"; }
    }
    strcpy(tx, t);
    strcpy(rx, r);
}

static void bsp_uart_init_bus(const char *bus, unsigned baud, const char *tx, const char *rx)
{
    char dtx[8], drx[8], utx[16], urx[16];
    bsp_uart_bus_default_pins(bus, dtx, drx);
    if (bsp_pin_valid_name(tx)) bsp_pin_copy(utx, sizeof(utx), tx); else strcpy(utx, dtx);
    if (bsp_pin_valid_name(rx)) bsp_pin_copy(urx, sizeof(urx), rx); else strcpy(urx, drx);
    bsp_uart_init(bus, baud, utx, urx);
}

/* Map a GPIO pin to its STM32F103 hardware timer PWM channel. */
static int bsp_pin_pwm_bind(const char *pin, const char **tim, const char **ch)
{
    static const struct { const char *pin; const char *tim; const char *ch; } map[] = {
        {"PA0", "TIM2", "CH1"}, {"PA1", "TIM2", "CH2"}, {"PA2", "TIM2", "CH3"}, {"PA3", "TIM2", "CH4"},
        {"PA6", "TIM3", "CH1"}, {"PA7", "TIM3", "CH2"}, {"PB0", "TIM3", "CH3"}, {"PB1", "TIM3", "CH4"},
        {"PB6", "TIM4", "CH1"}, {"PB7", "TIM4", "CH2"}, {"PB8", "TIM4", "CH3"}, {"PB9", "TIM4", "CH4"},
        {"PA8", "TIM1", "CH1"}, {"PA9", "TIM1", "CH2"}, {"PA10", "TIM1", "CH3"}, {"PA11", "TIM1", "CH4"},
    };
    int i;
    for (i = 0; i < (int)(sizeof(map) / sizeof(map[0])); ++i) {
        if (pin && strcmp(pin, map[i].pin) == 0) {
            if (tim) *tim = map[i].tim;
            if (ch) *ch = map[i].ch;
            return 1;
        }
    }
    return 0;
}

void bsp_component_init_model(int driver_id, const char *model, const char *pin, const char *bus, const char *address)
{
    char pbuf[3][16];
    int npins = 0;
    char tx[16], rx[16], scl[16], sda[16];
    bsp_component_select(g_comp_slot);
    g_comp_model = model ? model : "";
    if (pin && pin[0]) {
        npins = bsp_split_pins(pin, pbuf);
        if (npins > 0) bsp_pin_copy(g_comp_cur->pin, sizeof(g_comp_cur->pin), pbuf[0]);
        if (npins > 1) bsp_pin_copy(g_comp_cur->pin2, sizeof(g_comp_cur->pin2), pbuf[1]); else g_comp_cur->pin2[0] = 0;
        if (npins > 2) bsp_pin_copy(g_comp_cur->pin3, sizeof(g_comp_cur->pin3), pbuf[2]); else g_comp_cur->pin3[0] = 0;
    }
    if (bus && bus[0]) g_comp_bus = bus;
    g_comp_addr = bsp_comp_parse_addr(address);
    tx[0] = rx[0] = scl[0] = sda[0] = 0;
    if (npins > 0) bsp_pin_copy(tx, sizeof(tx), pbuf[0]);
    if (npins > 1) bsp_pin_copy(rx, sizeof(rx), pbuf[1]);
    if (npins > 0) bsp_pin_copy(scl, sizeof(scl), pbuf[0]);
    if (npins > 1) bsp_pin_copy(sda, sizeof(sda), pbuf[1]);
    if (!bsp_pin_valid_name(scl)) strcpy(scl, "PB6");
    if (!bsp_pin_valid_name(sda)) strcpy(sda, "PB7");
    bsp_pin_copy(g_comp_cur->tx, sizeof(g_comp_cur->tx), tx);
    bsp_pin_copy(g_comp_cur->rx, sizeof(g_comp_cur->rx), rx);
    bsp_pin_copy(g_comp_cur->scl, sizeof(g_comp_cur->scl), scl);
    bsp_pin_copy(g_comp_cur->sda, sizeof(g_comp_cur->sda), sda);
    g_comp_cur->analog = 0;
    if (driver_id == BSP_COMP_ID_SOIL && g_comp_model &&
        (strstr(g_comp_model, "电容") || strstr(g_comp_model, "capacitive") || strstr(g_comp_model, "Capacitive"))) {
        g_comp_cal_low = 1200;   /* 默认湿土 ADC，可用 component.write 的 cal_wet 修改 */
        g_comp_cal_high = 3200;  /* 默认干土 ADC，可用 cal_dry 修改 */
    }
    switch (driver_id) {
    case BSP_COMP_ID_DHT:
    case BSP_COMP_ID_DS18B20:
        bsp_gpio_init(g_comp_pin, BSP_GPIO_OUT_OD); bsp_gpio_write(g_comp_pin, 1); break;
    case BSP_COMP_ID_TH_I2C:
    case BSP_COMP_ID_ENV_PRESSURE:
    case BSP_COMP_ID_CO2_I2C:
    case BSP_COMP_ID_TOF:
    case BSP_COMP_ID_POWER_I2C:
    case BSP_COMP_ID_WEIGHT:
    case BSP_COMP_ID_IR_TEMP:
    case BSP_COMP_ID_OLED:
    case BSP_COMP_ID_LCD_CHAR:
    case BSP_COMP_ID_TFT:
    case BSP_COMP_ID_EEPROM:
    case BSP_COMP_ID_RTC:
    case BSP_COMP_ID_IO_EXPAND:
    case BSP_COMP_ID_IMU:
    case BSP_COMP_ID_BIOMED:
    case BSP_COMP_ID_ENV_MULTI:
    case BSP_COMP_ID_COLOR:
        bsp_i2c_init(g_comp_bus, 100000, g_comp_cur->scl, g_comp_cur->sda); break;
    case BSP_COMP_ID_LIGHT_I2C: {
        int la = g_comp_addr ? g_comp_addr : 0x23;
        if (la == 0x3C) la = 0x23; /* 旧工程默认 0x3C 是 OLED 地址，BH1750 默认 0x23 */
        bsp_i2c_init(g_comp_bus, 100000, g_comp_cur->scl, g_comp_cur->sda);
        if (g_comp_model && (strstr(g_comp_model, "BH1750") || strstr(g_comp_model, "BH1721") || strstr(g_comp_model, "BH1751"))) {
            bsp_i2c_write_cmd(g_comp_bus, la, 0x01); /* Power On */
            bsp_i2c_write_cmd(g_comp_bus, la, 0x10); /* Continuous H-Resolution Mode */
            bsp_delay_ms(180);                      /* 首次转换约 120~180ms */
        }
        break;
    }
    case BSP_COMP_ID_THERMOCOUPLE:
    case BSP_COMP_ID_SPI_FLASH:
    case BSP_COMP_ID_SDCARD:
    case BSP_COMP_ID_DAC_ADC:
        bsp_spi_init(g_comp_bus, "PA5", "PA7", "PA6", g_comp_pin); break;
    case BSP_COMP_ID_CO2_UART:
    case BSP_COMP_ID_DUST_UART:
        /* pin spec is "TX,RX"; default pins follow USART1/2/3 when omitted */
        bsp_uart_init_bus(g_comp_bus, 9600, npins >= 2 ? g_comp_cur->tx : "", npins >= 2 ? g_comp_cur->rx : ""); break;
    case BSP_COMP_ID_WIRELESS_UART:
    case BSP_COMP_ID_ESP8266:
    case BSP_COMP_ID_ESP32_AT:
    case BSP_COMP_ID_NBIOT:
    case BSP_COMP_ID_CAT1:
    case BSP_COMP_ID_GSM_GPRS:
    case BSP_COMP_ID_BLE_AT:
    case BSP_COMP_ID_LORA_UART:
        bsp_uart_init_bus(g_comp_bus, 115200, npins >= 2 ? g_comp_cur->tx : "", npins >= 2 ? g_comp_cur->rx : ""); break;
    case BSP_COMP_ID_MQ_GAS:
    case BSP_COMP_ID_LIGHT_ADC:
    case BSP_COMP_ID_SOIL:
    case BSP_COMP_ID_ENV_ADC:
    case BSP_COMP_ID_POWER_ADC:
    case BSP_COMP_ID_DUST_ADC:
    case BSP_COMP_ID_PHOTO_LM393:
    case BSP_COMP_ID_NTC:
    case BSP_COMP_ID_IR_OBSTACLE:
    case BSP_COMP_ID_PH:
    case BSP_COMP_ID_TDS:
    case BSP_COMP_ID_TURBIDITY:
    case BSP_COMP_ID_LIQUID_LEVEL:
    case BSP_COMP_ID_RAIN:
    case BSP_COMP_ID_FLAME:
    case BSP_COMP_ID_SOUND:
    case BSP_COMP_ID_VIBRATION:
    case BSP_COMP_ID_TILT:
    case BSP_COMP_ID_DISSOLVED_OXYGEN:
    case BSP_COMP_ID_ORP:
        g_comp_cur->adc_ch = bsp_analog_adc_channel(g_comp_pin, address);
        if (strstr(g_comp_bus, "UART") || strstr(g_comp_bus, "USART")) {
            bsp_uart_init_bus(g_comp_bus, 9600, npins >= 2 ? g_comp_cur->tx : "", npins >= 2 ? g_comp_cur->rx : "");
        } else if (strstr(g_comp_bus, "SPI")) {
            bsp_spi_init(g_comp_bus, "PA5", "PA7", "PA6", g_comp_pin);
        } else if (strstr(g_comp_bus, "GPIO") || strstr(g_comp_bus, "DO") || strstr(g_comp_bus, "DIGITAL")) {
            /* 开关量输出型土壤/水位/气体模块 */
            bsp_gpio_init(g_comp_pin, BSP_GPIO_IN_PULLUP);
        } else {
            g_comp_cur->analog = 1;
            bsp_gpio_init(g_comp_pin, BSP_GPIO_ANALOG);
        }
        break;
    case BSP_COMP_ID_PIR:
    case BSP_COMP_ID_HALL:
    case BSP_COMP_ID_TOUCH:
    case BSP_COMP_ID_INPUT_HID:
    case BSP_COMP_ID_IR:
    case BSP_COMP_ID_IR_SLOT:
    case BSP_COMP_ID_WATER_FLOW:
        bsp_gpio_init(g_comp_pin, BSP_GPIO_IN_PULLUP); break;
    case BSP_COMP_ID_SEVENSEG: {
        int bi;
        for (bi = 0; bi < 8; ++bi) { char pb[8]; snprintf(pb, sizeof(pb), "PB%d", bi); bsp_gpio_init(pb, BSP_GPIO_OUT_PP); bsp_gpio_write(pb, 0); }
        for (bi = 12; bi < 16; ++bi) { char pb[8]; snprintf(pb, sizeof(pb), "PB%d", bi); bsp_gpio_init(pb, BSP_GPIO_OUT_PP); bsp_gpio_write(pb, 1); }
        break;
    }
    case BSP_COMP_ID_RELAY:
    case BSP_COMP_ID_LED:
    case BSP_COMP_ID_PWM_LED:
    case BSP_COMP_ID_BUZZER:
    case BSP_COMP_ID_MOTOR:
    case BSP_COMP_ID_SERVO:
    case BSP_COMP_ID_STEPPER:
    case BSP_COMP_ID_ULTRASONIC:
        bsp_gpio_init(g_comp_pin, BSP_GPIO_OUT_PP); bsp_gpio_write(g_comp_pin, 0);
        if (g_comp_cur->pin2[0]) bsp_gpio_init(g_comp_cur->pin2, BSP_GPIO_IN_PULLDOWN);
        break;
    case BSP_COMP_ID_HEATER:
        bsp_gpio_init(g_comp_pin, BSP_GPIO_OUT_PP); bsp_gpio_write(g_comp_pin, 0);
        if (g_comp_cur->pin2[0]) { bsp_gpio_init(g_comp_cur->pin2, BSP_GPIO_OUT_PP); bsp_gpio_write(g_comp_cur->pin2, 0); }
        g_comp_cur->heater_level = 0;
        break;
    case BSP_COMP_ID_CURTAIN:
        bsp_gpio_init(g_comp_pin, BSP_GPIO_OUT_PP); bsp_gpio_write(g_comp_pin, 0);
        if (g_comp_cur->pin2[0]) { bsp_gpio_init(g_comp_cur->pin2, BSP_GPIO_OUT_PP); bsp_gpio_write(g_comp_cur->pin2, 0); }
        if (g_comp_cur->pin3[0]) { bsp_gpio_init(g_comp_cur->pin3, BSP_GPIO_OUT_PP); bsp_gpio_write(g_comp_cur->pin3, 0); }
        g_comp_cur->curtain_state = 0;
        break;
    default:
        bsp_gpio_init(g_comp_pin, BSP_GPIO_IN_PULLUP); break;
    }
}

static int bsp_hcsr04_measure_us(const char *trig, const char *echo)
{
    uint32_t t0, cycles_per_us;
    if (!trig || !trig[0] || !echo || !echo[0]) return 0;
    bsp_gpio_write(trig, 0);
    bsp_delay_us_rough(2);
    bsp_gpio_write(trig, 1);
    bsp_delay_us_rough(10);
    bsp_gpio_write(trig, 0);
    bsp_dwt_enable();
#if defined(DWT) && defined(CoreDebug)
    cycles_per_us = SystemCoreClock / 1000000UL;
    if (cycles_per_us == 0) cycles_per_us = 1;
    t0 = DWT->CYCCNT;
    while (!bsp_gpio_read(echo)) {
        if ((uint32_t)(DWT->CYCCNT - t0) > 20000UL * cycles_per_us) return 0;
    }
    t0 = DWT->CYCCNT;
    while (bsp_gpio_read(echo)) {
        if ((uint32_t)(DWT->CYCCNT - t0) > 60000UL * cycles_per_us) return 0;
    }
    return (int)((DWT->CYCCNT - t0) / cycles_per_us);
#else
    t0 = bsp_millis();
    while (!bsp_gpio_read(echo)) {
        if ((uint32_t)(bsp_millis() - t0) > 20u) return 0;
    }
    t0 = bsp_millis();
    while (bsp_gpio_read(echo)) {
        if ((uint32_t)(bsp_millis() - t0) > 60u) return 0;
    }
    return (int)((bsp_millis() - t0) * 1000u);
#endif
}

int bsp_component_read_model(int driver_id, const char *model, const char *channel)
{
    const char *ch = channel ? channel : "value";
    const char *md = model ? model : g_comp_model;
    int raw = 0;
    int addr;
    bsp_component_select(g_comp_slot);
    addr = g_comp_addr;
    switch (driver_id) {
    case BSP_COMP_ID_DHT: {
        uint8_t dht[5] = {0};
        int is_dht22 = md && (strstr(md, "DHT22") || strstr(md, "AM2302") || strstr(md, "AM2301"));
        unsigned now = bsp_millis();
        unsigned interval = is_dht22 ? 2000u : 1000u;
        /* DHT11 requires >=1 s between conversions (DHT22 >=2 s). Reading
         * temperature and humidity from two adjacent blocks within the same
         * loop must reuse one sample instead of triggering a second bus read. */
        if (!g_comp_cur->dht_valid || (unsigned)(now - g_comp_cur->dht_last_ms) >= interval) {
            if (bsp_dht_read_raw(g_comp_pin, dht)) {
                if (is_dht22) {
                    int hum = ((int)dht[0] << 8) | (int)dht[1];
                    int temp = (((int)(dht[2] & 0x7F)) << 8) | (int)dht[3];
                    if (dht[2] & 0x80) temp = -temp;
                    g_comp_cur->dht_hum_x10 = hum;
                    g_comp_cur->dht_temp_x10 = temp;
                } else {
                    g_comp_cur->dht_hum_x10 = (int)dht[0] * 10 + ((int)dht[1] > 9 ? 9 : (int)dht[1]);
                    g_comp_cur->dht_temp_x10 = (int)dht[2] * 10 + ((int)dht[3] > 9 ? 9 : (int)dht[3]);
                }
                g_comp_cur->dht_last_ms = now;
                g_comp_cur->dht_valid = 1;
            }
        }
        if (strstr(ch, "humidity")) {
            if (strstr(ch, "x10") || strstr(ch, "0.1")) return g_comp_cur->dht_hum_x10;
            return g_comp_cur->dht_hum_x10 / 10;
        }
        if (strstr(ch, "x10") || strstr(ch, "0.1")) return g_comp_cur->dht_temp_x10;
        return g_comp_cur->dht_temp_x10 / 10;
    }
    case BSP_COMP_ID_DS18B20: {
        int x10 = bsp_ds18b20_read_x10(g_comp_pin);
        if (strstr(ch, "x10") || strstr(ch, "tenth") || strstr(ch, "raw")) return x10;
        return x10 >= 0 ? (x10 + 5) / 10 : (x10 - 5) / 10;
    }
    case BSP_COMP_ID_TH_I2C: {
        int reg = strstr(md, "SHT") ? 0xF3 : (strstr(md, "AHT") ? 0xAC : (strstr(md, "Si70") ? 0xE0 : 0x00));
        if (addr == 0) addr = strstr(md, "SHT") ? 0x44 : (strstr(md, "AHT") ? 0x38 : 0x40);
        raw = bsp_i2c_read_reg(g_comp_bus, addr, reg);
        if (strstr(ch, "humidity")) return (raw & 0xFF) * 100 / 255;
        return ((raw & 0xFF) * 80 / 255) - 20;
    }
    case BSP_COMP_ID_LIGHT_I2C: {
        int la = addr ? addr : 0x23;
        if (la == 0x3C) la = 0x23; /* 兼容旧工程误用 OLED 默认地址 */
        if (md && (strstr(md, "BH1750") || strstr(md, "BH1721") || strstr(md, "BH1751"))) {
            int raw16 = bsp_i2c_read16(g_comp_bus, la);
            if (raw16 > 0) g_comp_cur->bh1750_last = raw16;
            else raw16 = g_comp_cur->bh1750_last;
            if (strstr(ch, "raw")) return raw16;
            if (strstr(ch, "lux") || strstr(ch, "light") || strstr(ch, "illuminance") || strstr(ch, "value")) {
                return (int)((long)raw16 * 10L / 12L); /* BH1750: lux = raw / 1.2 */
            }
            return (int)((long)raw16 * 10L / 12L);
        }
        raw = bsp_i2c_read_reg(g_comp_bus, la, 0x10);
        return raw & 0xFF;
    }
    case BSP_COMP_ID_THERMOCOUPLE:
    case BSP_COMP_ID_SPI_FLASH:
    case BSP_COMP_ID_DAC_ADC: {
        int hi = (int)bsp_spi_transfer(g_comp_bus, 0x00);
        int lo = (int)bsp_spi_transfer(g_comp_bus, 0x00);
        raw = ((hi & 0xFF) << 8) | (lo & 0xFF);
        if (driver_id == BSP_COMP_ID_THERMOCOUPLE) return (raw >> 3) / 4;
        return raw;
    }
    case BSP_COMP_ID_ENV_PRESSURE:
        if (strstr(ch, "wind") || strstr(ch, "rain") || strstr(ch, "radiation") || strstr(ch, "par") || strstr(ch, "uv")) return bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x76, 0xFA);
        return strstr(ch, "pressure") ? (100000 + (raw & 0xFF) * 100) : (((raw & 0xFF) * 80 / 255) - 20) * 100;
    case BSP_COMP_ID_CO2_I2C:
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x61, 0x08);
        return (raw & 0xFF) * 1600 / 255;
    case BSP_COMP_ID_CO2_UART: {
        if (md && strstr(md, "JW01")) {
            uint8_t buf[32] = {0};
            int n = bsp_uart_recv(g_comp_bus, buf, (int)sizeof(buf));
            int co2 = 0, tvoc = 0, hcho = 0, found = 0;
            int k, j;
            for (k = 0; k + 5 < n; ++k) {
                if (buf[k] != 0x2C) continue;
                /* JW01 9 字节格式：2C E4 TVOC_H TVOC_L CH2O_H CH2O_L CO2_H CO2_L CHECKSUM */
                if (k + 8 < n && buf[k + 1] == 0xE4) {
                    uint8_t sum = 0;
                    for (j = 0; j < 8; ++j) sum = (uint8_t)(sum + buf[k + j]);
                    if (sum == buf[k + 8]) {
                        tvoc = ((int)buf[k + 2] << 8) | (int)buf[k + 3];
                        hcho = ((int)buf[k + 4] << 8) | (int)buf[k + 5];
                        co2 = ((int)buf[k + 6] << 8) | (int)buf[k + 7];
                        found = 1;
                        k += 8;
                        continue;
                    }
                }
                /* JW01 6 字节格式：2C CO2_H CO2_L 03 FF CHECKSUM */
                {
                    uint8_t sum = (uint8_t)(buf[k] + buf[k + 1] + buf[k + 2] + buf[k + 3] + buf[k + 4]);
                    if (sum == buf[k + 5]) {
                        co2 = ((int)buf[k + 1] << 8) | (int)buf[k + 2];
                        found = 1;
                        k += 5;
                    }
                }
            }
            if (!found) return 0;
            if (strstr(ch, "tvoc") || strstr(ch, "voc")) return tvoc;
            if (strstr(ch, "hcho") || strstr(ch, "formaldehyde") || strstr(ch, "甲醛")) return hcho;
            return co2;
        }
        {
            uint8_t req[9] = {0xFF, 0x01, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x79};
            uint8_t resp[9] = {0};
            bsp_uart_send_bytes(g_comp_bus, req, 9);
            bsp_uart_recv(g_comp_bus, resp, 9);
            if (resp[0] == 0xFF && resp[1] == 0x86) return ((int)resp[2] << 8) | resp[3];
            return 0;
        }
    }
    case BSP_COMP_ID_MQ_GAS: {
        int adc;
        if (!g_comp_cur->analog) {
            int st = bsp_gpio_read(g_comp_pin) ? 1 : 0;
            if (strstr(ch, "raw")) return st;
            if (strstr(ch, "state") || strstr(ch, "alarm") || strstr(ch, "air") || strstr(ch, "quality")) return st;
            return st * 100;
        }
        adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "state")) return (adc > g_comp_threshold) ? 1 : 0;
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (bsp_model_is_oxygen(md)) {
            int zero = g_comp_cal_low;
            int span = g_comp_cal_high;
            int x10;
            if (span <= zero) span = zero + 4095;
            x10 = (adc - zero) * 209 / (span - zero);
            x10 = bsp_clamp(x10, 0, 2090);
            if (strstr(ch, "x10") || strstr(ch, "permille")) return x10;
            if (strstr(ch, "o2") || strstr(ch, "percent") || strstr(ch, "conc") || strstr(ch, "value")) return (x10 + 5) / 10;
            return x10;
        }
        if (md && (strstr(md, "MQ-135") || strstr(md, "MQ135") || strstr(md, "ZMQ-135") ||
                   strstr(md, "空气质量") || strstr(md, "异味") || strstr(md, "air quality") || strstr(md, "Air Quality"))) {
            int vout = adc * 3300 / 4095;
            int ratio_x100;
            if (vout < 50) vout = 50;
            if (vout > 4900) vout = 4900;
            {
                long rs = 10000L * (5000L - vout) / vout;
                int r0 = g_comp_cur->mq_r0 > 0 ? g_comp_cur->mq_r0 : 10000;
                ratio_x100 = (int)(rs * 100L / r0);
            }
            if (strstr(ch, "ratio")) return ratio_x100;
            if (strstr(ch, "rs")) return ratio_x100 * g_comp_cur->mq_r0 / 100;
            if (strstr(ch, "air") || strstr(ch, "odor") || strstr(ch, "quality")) {
                return bsp_clamp((ratio_x100 - 100) * 100 / 500, 0, 100); /* 数值越高空气越清洁 */
            }
            return bsp_mq135_ppm_est(ratio_x100);
        }
        if (strstr(ch, "ppm")) return (adc > 4095 ? 4095 : adc) * 5000 / 4095;
        return (adc > 4095 ? 4095 : adc) * 5000 / 4095;
    }
    case BSP_COMP_ID_SOIL: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        int span;
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (strstr(ch, "temperature")) return 2500;
        span = g_comp_cal_high - g_comp_cal_low;
        if (span <= 0) span = 4095;
        return bsp_clamp((g_comp_cal_high - adc) * 100 / span, 0, 100);
    }
    case BSP_COMP_ID_LIGHT_ADC:
    case BSP_COMP_ID_ENV_ADC:
    case BSP_COMP_ID_POWER_ADC:
    case BSP_COMP_ID_DUST_ADC: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        return adc;
    }
    case BSP_COMP_ID_PIR:
    case BSP_COMP_ID_TOUCH:
    case BSP_COMP_ID_HALL:
    case BSP_COMP_ID_INPUT_HID:
    case BSP_COMP_ID_IR:
        return bsp_gpio_read(g_comp_pin);
    case BSP_COMP_ID_ULTRASONIC: {
        const char *echo = g_comp_cur->pin2[0] ? g_comp_cur->pin2 : "";
        uint32_t us = (uint32_t)bsp_hcsr04_measure_us(g_comp_pin, echo);
        if (strcmp(ch, "pulse_us") == 0) return (int)us;
        if (us > 23530u) us = 23530u; /* 约 400cm 上限 */
        if (strcmp(ch, "distance_mm") == 0) return (int)((us * 17u) / 100u);
        return (int)((us * 17u) / 1000u);
    }
    case BSP_COMP_ID_TOF:
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x29, 0x00);
        return (raw & 0xFF) * 10;
    case BSP_COMP_ID_IMU:
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x68, strstr(ch, "gyro") ? 0x43 : 0x3B);
        return (int)(int16_t)raw;
    case BSP_COMP_ID_POWER_I2C:
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x40, strstr(ch, "current") ? 0x01 : (strstr(ch, "power") ? 0x03 : 0x02));
        return raw;
    case BSP_COMP_ID_WEIGHT:
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x60, 0x00);
        return raw;
    case BSP_COMP_ID_IR_TEMP:
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x5A, 0x07);
        return ((raw & 0xFF) * 100) / 2 - 2000;
    case BSP_COMP_ID_BIOMED:
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x57, 0x03);
        return raw & 0xFF;
    case BSP_COMP_ID_DUST_UART: {
        uint8_t cmd[4] = {0xFF, 0x01, 0x86, 0x00};
        uint8_t resp[32] = {0};
        bsp_uart_send_bytes(g_comp_bus, cmd, 4);
        bsp_uart_recv(g_comp_bus, resp, 32);
        return ((int)resp[4] << 8) | resp[5];
    }
    case BSP_COMP_ID_PHOTO_LM393: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "state")) return bsp_gpio_read(g_comp_pin) ? 0 : 1;
        if (strstr(ch, "alarm")) return (adc < g_comp_threshold) ? 1 : 0;
        if (strstr(ch, "lux")) return adc * 100 / 4095;
        if (strstr(ch, "light")) return 100 - bsp_clamp(adc * 100 / 4095, 0, 100);
        return adc;
    }
    case BSP_COMP_ID_NTC: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        return bsp_ntc_temp_x100(adc);
    }
    case BSP_COMP_ID_IR_OBSTACLE: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "distance")) return (4095 - adc) / 40;
        if (strstr(ch, "alarm")) return (adc < g_ir_obstacle_threshold) ? 1 : 0;
        return (adc < g_ir_obstacle_threshold) ? 1 : 0;
    }
    case BSP_COMP_ID_IR_SLOT:
        if (strstr(ch, "count")) return (int)g_ir_slot_count;
        if (strstr(ch, "rpm")) return (int)g_ir_slot_count * 60000 / 20 / 1000;
        if (strstr(ch, "speed")) return (int)g_ir_slot_count * 3;
        return bsp_gpio_read(g_comp_pin) ? 0 : 1;
    case BSP_COMP_ID_ENV_MULTI: {
        int reg = strstr(ch, "pressure") ? 0xF7 : (strstr(ch, "humidity") ? 0x5D : (strstr(ch, "light") ? 0x4E : (strstr(ch, "co2") ? 0x08 : (strstr(ch, "tvoc") ? 0x0A : 0xFA))));
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : strstr(md, "SGP") ? 0x58 : (strstr(md, "SCD") ? 0x61 : (strstr(md, "BH1750") ? 0x23 : 0x76)), reg);
        if (strstr(ch, "pressure")) return (raw & 0xFF) * 100 + 90000;
        if (strstr(ch, "humidity")) return bsp_clamp((raw & 0xFF) * 100 / 255, 0, 100);
        if (strstr(ch, "light")) return raw & 0xFFFF;
        if (strstr(ch, "co2")) return (raw & 0xFF) * 20 + 400;
        if (strstr(ch, "tvoc")) return (raw & 0xFF);
        if (strstr(ch, "aqi")) return (raw & 0xFF) * 5;
        return bsp_clamp(((raw & 0xFF) * 80 / 255) - 20, -20, 80) * 100;
    }
    case BSP_COMP_ID_PH: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (strstr(ch, "state")) return (adc > g_comp_threshold) ? 1 : 0;
        return 700 + (4095 - adc) * 700 / 4095;
    }
    case BSP_COMP_ID_TDS: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (strstr(ch, "ec")) return adc * 2000 / 4095;
        if (strstr(ch, "temperature")) return 2500;
        return adc * 1000 / 4095;
    }
    case BSP_COMP_ID_TURBIDITY: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (strstr(ch, "ntu")) return bsp_clamp(3000 - adc * 3000 / 4095, 0, 3000);
        return bsp_clamp(adc * 100 / 4095, 0, 100);
    }
    case BSP_COMP_ID_LIQUID_LEVEL: {
        int adc;
        int level_span;
        int level_pct;
        if (!g_comp_cur->analog) {
            int st = bsp_gpio_read(g_comp_pin) ? 1 : 0;
            if (strstr(ch, "raw")) return st;
            if (strstr(ch, "state") || strstr(ch, "leak") || strstr(ch, "alarm")) return st;
            if (strstr(ch, "percent") || strstr(ch, "level") || strstr(ch, "value")) return st * 100;
            return st;
        }
        adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        level_span = g_comp_cal_high - g_comp_cal_low;
        if (strstr(ch, "raw")) return adc;
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (strstr(ch, "state")) return (adc > g_comp_threshold) ? 1 : 0;
        if (strstr(ch, "leak")) return (adc > g_comp_threshold) ? 0 : 1;
        if (strstr(ch, "distance")) return adc / 40;
        if (level_span <= 0) level_span = 4095;
        level_pct = bsp_clamp((adc - g_comp_cal_low) * 100 / level_span, 0, 100);
        return level_pct;
    }
    case BSP_COMP_ID_WIRELESS_UART: {
        uint8_t wbuf[32];
        int wn = bsp_uart_recv(g_comp_bus, wbuf, (int)sizeof(wbuf));
        if (strstr(ch, "len") || strstr(ch, "count")) return wn;
        if (wn <= 0) return 0;
        return (int)wbuf[0];
    }
    case BSP_COMP_ID_HEATER:
        if (strstr(ch, "level") || strstr(ch, "state") || strstr(ch, "value")) return g_comp_cur->heater_level;
        return g_comp_cur->heater_level;
    case BSP_COMP_ID_CURTAIN:
        if (strstr(ch, "state") || strstr(ch, "pos")) return g_comp_cur->curtain_state;
        return g_comp_cur->curtain_state;
    case BSP_COMP_ID_RAIN: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "state")) return bsp_gpio_read(g_comp_pin) ? 0 : 1;
        if (strstr(ch, "raw")) return adc;
        return bsp_clamp(adc * 100 / 4095, 0, 100);
    }
    case BSP_COMP_ID_FLAME: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "state")) return (adc > g_comp_threshold) ? 1 : 0;
        if (strstr(ch, "raw")) return adc;
        return adc * 100 / 4095;
    }
    case BSP_COMP_ID_SOUND: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "state")) return (adc > g_comp_threshold) ? 1 : 0;
        if (strstr(ch, "raw")) return adc;
        return adc * 100 / 4095;
    }
    case BSP_COMP_ID_DISSOLVED_OXYGEN: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (strstr(ch, "temperature")) return 2500;
        return bsp_clamp(adc * 2000 / 4095, 0, 2000);
    }
    case BSP_COMP_ID_ORP: {
        int adc = bsp_adc_read(g_comp_bus, g_comp_cur->adc_ch);
        if (strstr(ch, "voltage")) return adc * 3300 / 4095;
        if (strstr(ch, "raw")) return adc;
        return (adc * 2000 / 4095) - 1000;
    }
    case BSP_COMP_ID_VIBRATION:
    case BSP_COMP_ID_TILT:
        if (strstr(ch, "count")) return g_vibration_count;
        return bsp_gpio_read(g_comp_pin) ? 0 : 1;
    case BSP_COMP_ID_WATER_FLOW:
        if (strstr(ch, "pulses")) return (int)g_water_flow_pulses;
        if (strstr(ch, "total")) return (int)g_water_flow_pulses * 1000 / 450;
        if (strstr(ch, "flow")) {
            unsigned now = bsp_millis();
            unsigned dt = now - g_water_flow_last_ms;
            if (dt > 0) return (int)(g_water_flow_pulses * 60000U / 450U / dt);
            return 0;
        }
        return (int)g_water_flow_pulses;
    case BSP_COMP_ID_COLOR: {
        int reg = strstr(ch, "temp") ? 0x06 : (strstr(ch, "lux") ? 0x04 : (strstr(ch, "proximity") ? 0x0C : 0x10));
        raw = bsp_i2c_read_reg(g_comp_bus, addr ? addr : 0x39, reg);
        if (strstr(ch, "rgb")) return raw & 0xFFFFFF;
        if (strstr(ch, "proximity")) return raw & 0xFF;
        if (strstr(ch, "lux")) return (raw & 0xFFFF) * 10;
        return (raw & 0xFF) * 100;
    }
    default:
        return bsp_gpio_read(g_comp_pin);
    }
}

static void bsp_motor_drive_pin(const char *pin, int duty)
{
    const char *tim = 0, *ch = 0;
    if (duty < 0) duty = 0;
    if (duty > 100) duty = 100;
    if (bsp_pin_pwm_bind(pin, &tim, &ch)) {
        bsp_pwm_output(tim, ch, pin, 1000, duty);
    } else {
        /* PA4/PA5/PA12/PB3~PB5 etc. have no matching hardware PWM channel:
         * use on/off drive (or add an external PWM driver). */
        bsp_gpio_init(pin, BSP_GPIO_OUT_PP);
        bsp_gpio_write(pin, duty > 0 ? 1 : 0);
    }
}

void bsp_component_write_model(int driver_id, const char *model, const char *channel, const char *value)
{
    const char *ch = channel ? channel : "value";
    const char *val = value ? value : "1";
    const char *md = model ? model : g_comp_model;
    int iv = atoi(val);
    int addr;
    (void)ch;
    (void)md;
    bsp_component_select(g_comp_slot);
    addr = g_comp_addr;
    switch (driver_id) {
    case BSP_COMP_ID_RELAY:
    case BSP_COMP_ID_LED:
        if (strcmp(val, "on") == 0 || strcmp(val, "ON") == 0) iv = 1;
        if (strcmp(val, "off") == 0 || strcmp(val, "OFF") == 0) iv = 0;
        bsp_gpio_write(g_comp_pin, iv ? 1 : 0);
        break;
    case BSP_COMP_ID_STEPPER:
        bsp_pwm_output("TIM4", "CH1", g_comp_pin, 200, 50);
        bsp_delay_ms((unsigned)(iv > 0 ? iv : 1) * 2);
        bsp_pwm_output("TIM4", "CH1", g_comp_pin, 200, 0);
        break;
    case BSP_COMP_ID_OLED:
    case BSP_COMP_ID_LCD_CHAR:
    case BSP_COMP_ID_TFT: {
        size_t i;
        unsigned char row[32];
        for (i = 0; val[i] && i < 32; ++i) row[i] = (unsigned char)val[i];
        if (i > 0) bsp_i2c_write_bytes(g_comp_bus, addr ? addr : 0x3C, 0x40, row, (int)i);
        break;
    }
    case BSP_COMP_ID_EEPROM:
        bsp_i2c_write_reg(g_comp_bus, addr ? addr : 0x50, 0x00, iv & 0xFF);
        break;
    case BSP_COMP_ID_RTC:
        bsp_i2c_write_reg(g_comp_bus, addr ? addr : 0x68, 0x00, iv & 0xFF);
        break;
    case BSP_COMP_ID_IO_EXPAND:
        bsp_i2c_write_reg(g_comp_bus, addr ? addr : 0x20, 0x01, iv & 0xFF);
        break;
    case BSP_COMP_ID_SPI_FLASH:
    case BSP_COMP_ID_SDCARD:
    case BSP_COMP_ID_DAC_ADC:
        (void)bsp_spi_transfer(g_comp_bus, (uint8_t)(iv & 0xFF));
        break;
    case BSP_COMP_ID_SEVENSEG: {
        int common_cathode = strstr(md, "共阴") || strstr(md, "CC") || strstr(md, "3641AS") || strstr(md, "3461AS");
        if (strstr(ch, "hex")) {
            g_sevenseg_value = (unsigned)strtoul(val, NULL, 16) & 0xFFFFU;
            bsp_sevenseg_scan(g_sevenseg_value, g_sevenseg_bright, common_cathode);
        } else if (strstr(ch, "brightness")) {
            g_sevenseg_bright = bsp_clamp(iv, 0, 15);
            bsp_sevenseg_scan(g_sevenseg_value, g_sevenseg_bright, common_cathode);
        } else if (strstr(ch, "blank")) {
            g_sevenseg_bright = 0;
        } else {
            g_sevenseg_value = (unsigned)strtoul(val, NULL, 10) & 0xFFFFU;
            bsp_sevenseg_scan(g_sevenseg_value, g_sevenseg_bright, common_cathode);
        }
        break;
    }
    case BSP_COMP_ID_PWM_LED:
        if (strstr(ch, "on_off")) {
            bsp_pwm_output("TIM3", "CH1", g_comp_pin, 1000, (strcmp(val, "on") == 0 || iv) ? 100 : 0);
        } else {
            if (iv < 0) iv = 0;
            if (iv > 100) iv = 100;
            bsp_pwm_output("TIM3", "CH1", g_comp_pin, 1000, iv);
        }
        break;
    case BSP_COMP_ID_BUZZER:
        if (strstr(ch, "beep")) {
            bsp_gpio_write(g_comp_pin, 1);
            bsp_delay_ms((unsigned)(iv > 0 ? iv : 100));
            bsp_gpio_write(g_comp_pin, 0);
        } else {
            bsp_gpio_write(g_comp_pin, iv ? 1 : 0);
        }
        break;
    case BSP_COMP_ID_MOTOR: {
        int use_second = bsp_pin_valid_name(g_comp_cur->pin2);
        if (strcmp(val, "on") == 0 || strcmp(val, "ON") == 0 || strcmp(val, "true") == 0) iv = 100;
        if (strcmp(val, "off") == 0 || strcmp(val, "OFF") == 0 || strcmp(val, "false") == 0) iv = 0;
        if (strstr(ch, "brake")) {
            bsp_motor_drive_pin(g_comp_pin, 100);
            if (use_second) bsp_motor_drive_pin(g_comp_cur->pin2, 100);
        } else if (strstr(ch, "reverse") && use_second) {
            bsp_motor_drive_pin(g_comp_pin, 0);
            bsp_motor_drive_pin(g_comp_cur->pin2, iv);
        } else if (strstr(ch, "stop")) {
            bsp_motor_drive_pin(g_comp_pin, 0);
            if (use_second) bsp_motor_drive_pin(g_comp_cur->pin2, 0);
        } else {
            bsp_motor_drive_pin(g_comp_pin, iv);
            if (use_second) bsp_motor_drive_pin(g_comp_cur->pin2, 0);
        }
        break;
    }
    case BSP_COMP_ID_HEATER: {
        int lvl;
        if (strcmp(ch, "off") == 0 || strcmp(val, "off") == 0 || strcmp(val, "OFF") == 0) lvl = 0;
        else if (strcmp(ch, "low") == 0 || strstr(ch, "level1") || strcmp(val, "low") == 0 || strcmp(val, "LEVEL1") == 0) lvl = 1;
        else if (strcmp(ch, "high") == 0 || strstr(ch, "level2") || strcmp(val, "high") == 0 || strcmp(val, "HIGH") == 0) lvl = 2;
        else if (strcmp(val, "on") == 0 || strcmp(val, "ON") == 0) lvl = 2;
        else if (strstr(ch, "level") || strstr(ch, "value") || strstr(ch, "heat")) lvl = atoi(val);
        else if (!strcmp(ch, "on_off")) lvl = iv ? 2 : 0;
        else lvl = iv;
        if (lvl < 0) lvl = 0;
        if (lvl > 2) lvl = 2;
        bsp_gpio_write(g_comp_pin, lvl >= 1 ? 1 : 0);
        if (g_comp_cur->pin2[0]) bsp_gpio_write(g_comp_cur->pin2, lvl >= 2 ? 1 : 0);
        g_comp_cur->heater_level = lvl;
        break;
    }
    case BSP_COMP_ID_CURTAIN: {
        int action = g_comp_cur->curtain_state;
        if (strstr(ch, "mode")) {
            g_comp_cur->curtain_relay_mode = (strstr(val, "relay") || strstr(val, "RELAY") || strstr(val, "继电器") || strstr(val, "开关")) ? 1 : 0;
            break;
        }
        if (strstr(ch, "stop") || strcmp(val, "stop") == 0 || strcmp(val, "STOP") == 0 || strcmp(val, "0") == 0) action = 0;
        else if (strstr(ch, "close") || strcmp(val, "close") == 0 || strcmp(val, "CLOSE") == 0 || strcmp(val, "关") == 0 || strcmp(val, "2") == 0) action = 2;
        else if (strstr(ch, "open") || strcmp(val, "open") == 0 || strcmp(val, "OPEN") == 0 || strcmp(val, "开") == 0 || strcmp(val, "1") == 0) action = 1;
        else if (strstr(ch, "toggle")) action = (g_comp_cur->curtain_state == 1) ? 2 : 1;
        else action = iv;
        if (action < 0 || action > 2) action = 0;
        /* 重复写入同一方向时保持当前输出，避免每个循环重新关断导致电机抖动 */
        if (action != 0 && action == g_comp_cur->curtain_state) break;
        /* 先关断两路方向，防止 H 桥直通，再切换到目标方向 */
        bsp_gpio_write(g_comp_pin, 0);
        if (g_comp_cur->pin2[0]) bsp_gpio_write(g_comp_cur->pin2, 0);
        if (g_comp_cur->pin3[0]) bsp_gpio_write(g_comp_cur->pin3, 0);
        if (action == 1 || action == 2) {
            bsp_delay_ms(5);
            if (g_comp_cur->curtain_relay_mode) {
                /* 三路继电器模式：pin=开，pin2=关，pin3=停（平时全 0，停时 pin3=1） */
                if (action == 1) bsp_gpio_write(g_comp_pin, 1);
                else if (g_comp_cur->pin2[0]) bsp_gpio_write(g_comp_cur->pin2, 1);
            } else {
                /* H 桥模式：pin=IN1，pin2=IN2，pin3=EN/使能 */
                if (g_comp_cur->pin3[0]) bsp_gpio_write(g_comp_cur->pin3, 1);
                if (action == 1) bsp_gpio_write(g_comp_pin, 1);
                else if (g_comp_cur->pin2[0]) bsp_gpio_write(g_comp_cur->pin2, 1);
            }
        } else if (g_comp_cur->curtain_relay_mode && g_comp_cur->pin3[0]) {
            /* 继电器模式停止：单独拉高停止继电器 */
            bsp_gpio_write(g_comp_cur->pin3, 1);
        }
        g_comp_cur->curtain_state = action;
        break;
    }
    case BSP_COMP_ID_WIRELESS_UART: {
        char wcmd[96];
        snprintf(wcmd, sizeof(wcmd), "%s\r\n", val);
        bsp_uart_send_bytes(g_comp_bus, (const uint8_t *)wcmd, (int)strlen(wcmd));
        break;
    }
    case BSP_COMP_ID_SERVO:
        if (strstr(ch, "release")) {
            bsp_pwm_output("TIM3", "CH1", g_comp_pin, 50, 0);
        } else if (strstr(ch, "pulse_us")) {
            int us = iv;
            if (us < 500) us = 500;
            if (us > 2500) us = 2500;
            bsp_pwm_output("TIM3", "CH1", g_comp_pin, 50, (us * 100) / 20000);
        } else {
            if (iv < 0) iv = 0;
            if (iv > 180) iv = 180;
            bsp_pwm_output("TIM3", "CH1", g_comp_pin, 50, (iv * 100) / 180);
        }
        break;
    case BSP_COMP_ID_PH:
    default:
        if (strstr(ch, "threshold")) {
            g_comp_threshold = iv;
            g_ir_obstacle_threshold = iv;
            g_lm393_threshold = iv;
        } else if (strstr(ch, "calibrate")) {
            g_comp_cal_low = 0;
            g_comp_cal_high = 4095;
        } else if (strstr(ch, "cal_zero") || strcmp(ch, "zero") == 0) {
            g_comp_cal_low = iv;
        } else if (strstr(ch, "cal_span") || strstr(ch, "span")) {
            g_comp_cal_high = iv;
        } else if (strstr(ch, "cal_dry") || strstr(ch, "dry")) {
            g_comp_cal_high = iv;
        } else if (strstr(ch, "cal_wet") || strstr(ch, "wet")) {
            g_comp_cal_low = iv;
        } else if (strcmp(ch, "r0") == 0 || strstr(ch, "cal_r0")) {
            g_comp_cur->mq_r0 = iv > 0 ? iv : 10000;
        } else {
            bsp_gpio_write(g_comp_pin, iv ? 1 : 0);
        }
        break;
    }
}

void bsp_component_on_event_model(int driver_id, const char *model, int event, bsp_event_cb_t handler)
{
    const char *edge = (event == 4 || event == 5) ? BSP_EDGE_FALLING : BSP_EDGE_RISING;
    bsp_component_select(g_comp_slot);
    (void)driver_id;
    (void)model;
    bsp_exti_attach(g_comp_pin, edge, handler);
}

/* ------------------------------------------------------------------------- */
/* 元器件低功耗：睡眠 / 深度睡眠 / 唤醒                                      */
/* ------------------------------------------------------------------------- */
void bsp_component_power(int driver_id, int action, const char *pin, const char *bus, const char *address, unsigned duration_ms)
{
    bsp_component_power_model(driver_id, "generic", action, pin, bus, address, duration_ms);
}

void bsp_component_power_model(int driver_id, const char *model, int action, const char *pin, const char *bus, const char *address, unsigned duration_ms)
{
    const char *md = model ? model : g_comp_model;
    const char *p = (pin && pin[0]) ? pin : g_comp_pin;
    const char *b = (bus && bus[0]) ? bus : g_comp_bus;
    int addr;
    bsp_component_select(g_comp_slot);
    addr = (address && address[0]) ? bsp_comp_parse_addr(address) : g_comp_addr;
    if (action == 2) {
        /* 唤醒 */
        switch (driver_id) {
        case BSP_COMP_ID_OLED:
            bsp_i2c_write_reg(b, addr ? addr : 0x3C, 0x00, 0xAF);
            break;
        case BSP_COMP_ID_SPI_FLASH:
            (void)bsp_spi_transfer(b, 0xAB);
            break;
        case BSP_COMP_ID_IMU:
            bsp_i2c_write_reg(b, addr ? addr : 0x68, 0x6B, 0x00);
            break;
        case BSP_COMP_ID_LIGHT_I2C:
            bsp_i2c_write_reg(b, addr ? addr : 0x23, 0x01, 0x10);
            break;
        default:
            if (strstr(md, "PWM") || driver_id == BSP_COMP_ID_PWM_LED) bsp_pwm_output("TIM3", "CH1", p, 1000, 50);
            else if (driver_id == BSP_COMP_ID_MOTOR) bsp_pwm_output("TIM3", "CH1", p, 1000, 0);
            else bsp_gpio_write(p, 1);
            break;
        }
        if (duration_ms > 0) bsp_delay_ms(duration_ms);
        return;
    }
    /* 睡眠 / 深度睡眠 */
    switch (driver_id) {
    case BSP_COMP_ID_OLED:
        bsp_i2c_write_reg(b, addr ? addr : 0x3C, 0x00, 0xAE);
        break;
    case BSP_COMP_ID_SPI_FLASH:
        (void)bsp_spi_transfer(b, 0xB9);
        break;
    case BSP_COMP_ID_IMU:
        bsp_i2c_write_reg(b, addr ? addr : 0x68, 0x6B, 0x40);
        break;
    case BSP_COMP_ID_LIGHT_I2C:
        bsp_i2c_write_reg(b, addr ? addr : 0x23, 0x00, 0x01);
        break;
    case BSP_COMP_ID_SERVO:
        bsp_pwm_output("TIM3", "CH1", p, 50, 0);
        break;
    case BSP_COMP_ID_MOTOR:
    case BSP_COMP_ID_PWM_LED:
        bsp_pwm_output("TIM3", "CH1", p, 1000, 0);
        break;
    case BSP_COMP_ID_RELAY:
    case BSP_COMP_ID_LED:
    case BSP_COMP_ID_BUZZER:
    case BSP_COMP_ID_STEPPER:
        bsp_gpio_write(p, 0);
        break;
    default:
        if (driver_id == BSP_COMP_ID_DHT || driver_id == BSP_COMP_ID_DS18B20) {
            bsp_gpio_write(p, 1);
        } else if (strstr(b, "I2C") || strstr(b, "SPI") || strstr(b, "UART") || strstr(b, "USART")) {
            /* 通信型传感器/模块进入待机：总线空闲即可 */
        } else {
            bsp_gpio_init(p, BSP_GPIO_ANALOG);
        }
        break;
    }
    if (duration_ms > 0) bsp_delay_ms(duration_ms);
}

/* ------------------------------------------------------------------------- */
/* MCU 低功耗：SLEEP / STOP / STANDBY / WFI，GPIO/RTC/UART 唤醒              */
/* ------------------------------------------------------------------------- */
static void bsp_low_power_exti_handler(void)
{
    /* EXTI 唤醒回调：仅用于把 MCU 从 WFI/SLEEP/STOP 中唤醒 */
}

#if defined(BSP_FAMILY_F1)
static RTC_HandleTypeDef g_bsp_rtc;
static volatile int g_bsp_rtc_alarm_wake = 0;
static int g_bsp_rtc_ready = 0;

void HAL_RTC_AlarmAEventCallback(RTC_HandleTypeDef *hrtc)
{
    (void)hrtc;
    g_bsp_rtc_alarm_wake = 1;
}

void RTC_Alarm_IRQHandler(void)
{
    HAL_RTC_AlarmIRQHandler(&g_bsp_rtc);
}

static int bsp_low_power_rtc_init(void)
{
    RCC_OscInitTypeDef osc;
    RCC_PeriphCLKInitTypeDef pclk;
    if (g_bsp_rtc_ready) return 1;
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_BKP_CLK_ENABLE();
    memset(&osc, 0, sizeof(osc));
    osc.OscillatorType = RCC_OSCILLATORTYPE_LSI;
    osc.LSIState = RCC_LSI_ON;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) return 0;
    memset(&pclk, 0, sizeof(pclk));
    pclk.PeriphClockSelection = RCC_PERIPHCLK_RTC;
    pclk.RTCClockSelection = RCC_RTCCLKSOURCE_LSI;
    if (HAL_RCCEx_PeriphCLKConfig(&pclk) != HAL_OK) return 0;
    __HAL_RCC_RTC_ENABLE();
    memset(&g_bsp_rtc, 0, sizeof(g_bsp_rtc));
    g_bsp_rtc.Instance = RTC;
    g_bsp_rtc.Init.AsynchPrediv = RTC_AUTO_1_SECOND;
    g_bsp_rtc.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
    if (HAL_RTC_Init(&g_bsp_rtc) != HAL_OK) return 0;
    HAL_NVIC_SetPriority(RTC_Alarm_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(RTC_Alarm_IRQn);
    g_bsp_rtc_ready = 1;
    return 1;
}

static int bsp_low_power_rtc_arm(unsigned duration_ms)
{
    RTC_TimeTypeDef now;
    RTC_DateTypeDef date;
    RTC_AlarmTypeDef alarm;
    uint32_t add_sec, total;
    if (duration_ms == 0) return 0;
    if (!bsp_low_power_rtc_init()) return 0;
    g_bsp_rtc_alarm_wake = 0;
    memset(&now, 0, sizeof(now));
    if (HAL_RTC_GetTime(&g_bsp_rtc, &now, RTC_FORMAT_BIN) != HAL_OK) return 0;
    memset(&date, 0, sizeof(date));
    (void)HAL_RTC_GetDate(&g_bsp_rtc, &date, RTC_FORMAT_BIN);
    add_sec = (duration_ms + 999u) / 1000u;
    if (add_sec == 0) add_sec = 1;
    if (add_sec > 86399u) add_sec = 86399u;
    total = ((uint32_t)now.Hours * 3600u + (uint32_t)now.Minutes * 60u + (uint32_t)now.Seconds) + add_sec;
    total %= 86400u;
    memset(&alarm, 0, sizeof(alarm));
    alarm.Alarm = RTC_ALARM_A;
    alarm.AlarmTime.Hours = (uint8_t)(total / 3600u);
    alarm.AlarmTime.Minutes = (uint8_t)((total % 3600u) / 60u);
    alarm.AlarmTime.Seconds = (uint8_t)(total % 60u);
    if (HAL_RTC_SetAlarm_IT(&g_bsp_rtc, &alarm, RTC_FORMAT_BIN) != HAL_OK) return 0;
    return 1;
}
#else
static volatile int g_bsp_rtc_alarm_wake = 0;
static int bsp_low_power_rtc_arm(unsigned duration_ms)
{
    (void)duration_ms;
    return 0;
}
#endif

void bsp_mcu_low_power_enter(int mode, int wake_source, int edge, const char *wake_pin, unsigned duration_ms, int restore_clock)
{
    int rtc_armed = 0;
    int rtc_requested = (wake_source == 1);
    if (wake_source == 0 && wake_pin && wake_pin[0]) {
        const char *edges = (edge == 1) ? BSP_EDGE_FALLING : BSP_EDGE_RISING;
        bsp_gpio_init(wake_pin, (edge == 1) ? BSP_GPIO_IN_PULLUP : BSP_GPIO_IN_PULLDOWN);
        bsp_exti_attach(wake_pin, edges, bsp_low_power_exti_handler);
    }
    if (duration_ms > 0) {
        rtc_armed = bsp_low_power_rtc_arm(duration_ms);
    }
    if (mode == 2) {
        if (rtc_requested && !rtc_armed) return;
        HAL_PWR_EnterSTANDBYMode();
        return;
    }
    if (rtc_requested && !rtc_armed) {
        /* 没有可用的 RTC 唤醒源时不要盲目进入 WFI/STOP，否则会永久睡死。 */
        if (duration_ms > 0) bsp_delay_ms(duration_ms);
        return;
    }
    switch (mode) {
    case 0:
        if (rtc_requested) {
            while (!g_bsp_rtc_alarm_wake) {
                HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
            }
        } else {
            HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
        }
        break;
    case 1:
        if (rtc_requested) {
            while (!g_bsp_rtc_alarm_wake) {
                HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
                if (restore_clock) SystemClock_Config();
            }
        } else {
            HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
            if (restore_clock) SystemClock_Config();
        }
        break;
    default:
        if (rtc_requested) {
            while (!g_bsp_rtc_alarm_wake) __WFI();
        } else {
            __WFI();
        }
        if (restore_clock && mode != 0) SystemClock_Config();
        break;
    }
}

void bsp_mcu_wake(void)
{
    /* 在中断中调用即可退出 WFI/SLEEP；STOP 唤醒后主流程会恢复时钟 */
}