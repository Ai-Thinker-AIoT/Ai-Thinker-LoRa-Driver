#ifndef __BOARDS_H__
#define __BOARDS_H__

#define RADIO_0_NSS_PIN       GPIO_Pin_7
#define RADIO_0_NSS_PORT      GPIOB

#define RADIO_1_NSS_PIN       GPIO_Pin_12
#define RADIO_1_NSS_PORT      GPIOB

#define RADIO_MOSI_PIN      GPIO_Pin_7
#define RADIO_MOSI_PORT     GPIOA

#define RADIO_MISO_PIN      GPIO_Pin_6
#define RADIO_MISO_PORT     GPIOA

#define RADIO_SCK_PIN       GPIO_Pin_5
#define RADIO_SCK_PORT      GPIOA

#define RADIO_nRESET_PIN    GPIO_Pin_15
#define RADIO_nRESET_PORT   GPIOB

#define RADIO_BUSY_PIN      GPIO_Pin_5
#define RADIO_BUSY_PORT     GPIOB

#define RADIO_DIO1_PIN      GPIO_Pin_1
#define RADIO_DIO1_PORT     GPIOA

#define RADIO_DIO2_PIN      GPIO_Pin_2
#define RADIO_DIO2_PORT     GPIOA

#define RADIO_DIO3_PIN      GPIO_Pin_3
#define RADIO_DIO3_PORT     GPIOA

#define RADIO_DIOx_PIN      RADIO_DIO1_PIN
#define RADIO_DIOx_PORT     RADIO_DIO1_PORT

#define USART_TX_PIN        GPIO_Pin_9
#define USART_TX_PORT       GPIOA

#define USART_RX_PIN        GPIO_Pin_10
#define USART_RX_PORT       GPIOA

#define ANT_SW_PIN          GPIO_Pin_0
#define ANT_SW_PORT         GPIOB

#define LED_RX_PIN          GPIO_Pin_0
#define LED_RX_PORT         GPIOC

#define LED_TX_PIN          GPIO_Pin_1
#define LED_TX_PORT         GPIOC

#endif // __BOARDS_H__
