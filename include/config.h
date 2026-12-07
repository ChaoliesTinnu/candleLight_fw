/*

The MIT License (MIT)

Copyright (c) 2016 Hubert Denkmair

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

*
*
* Some board-specific defines here, such as :
* - USB strings
* - LED pin assignments and polarity
* - other special pins to control CAN transceivers.
*
* CAN_S_PIN: Some CAN transceivers (e.g. TJA1050) have a "Silent mode in which the transmitter is disabled";
* enabled with this 'S' pin. If undefined, the corresponding code will be disabled.
*
* TERM_Pin: Add support for an externally controlled terminating resistor
*
*/

#pragma once

#define CAN_QUEUE_SIZE				 (64 * NUM_CAN_CHANNEL)

#define USBD_VID					 0x1d50
#define USBD_PID_FS					 0x606f
#define USBD_LANGID_STRING			 1033
#define USBD_CONFIGURATION_STRING_FS GIT_HASH
#define USBD_INTERFACE_STRING_FS	 "gs_usb interface"

/*************** STM32F042 ***************/

#if defined(BOARD_canable)
	#define USBD_PRODUCT_STRING_FS	 "canable gs_usb"
	#define USBD_MANUFACTURER_STRING "canable.io"
	#define DFU_INTERFACE_STRING_FS	 "canable firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_0 /* green */
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 1

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_1 /* blue */
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 0

#elif defined(BOARD_canalyze)
	#define USBD_PRODUCT_STRING_FS	 "CANAlyze gs_usb"
	#define USBD_MANUFACTURER_STRING "STMicroelectronics"
	#define DFU_INTERFACE_STRING_FS	 "CANAlyze firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_0 /* green */
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 1

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_1 /* red */
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 1

#elif defined(BOARD_cannette)
	#define USBD_PRODUCT_STRING_FS	 "cannette gs_usb"
	#define USBD_MANUFACTURER_STRING "chacaltech"
	#define DFU_INTERFACE_STRING_FS	 "cannette firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOA
	#define LEDRX_Pin				 GPIO_PIN_9 /* RX: green */
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOA
	#define LEDTX_Pin				 GPIO_PIN_8 /* TX: red */
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDTX_Active_High		 0

	#define CONFIG_PHY				 1
	#define CONFIG_PHY_STANDBY		 1
	#define nCANSTBY_Port			 GPIOC
	#define nCANSTBY_Pin			 GPIO_PIN_14 /* control xceiver standby, active low */
	#define nCANSTBY_Active_High	 1

	#define nSI86EN_Port			 GPIOC
	#define nSI86EN_Pin				 GPIO_PIN_13 /* enable power to Si86xx isolater, active low */

	#define DCDCEN_Port				 GPIOC
	#define DCDCEN_Pin				 GPIO_PIN_15 /* activate DCDC converter, active high */

#elif defined(BOARD_cantact)
	#define USBD_PRODUCT_STRING_FS	 "cantact gs_usb"
	#define USBD_MANUFACTURER_STRING "cantact.io"
	#define DFU_INTERFACE_STRING_FS	 "cantact firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_0 /* green */
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 1

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_1 /* red */
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 1

#elif defined(BOARD_falcan)
	#define USBD_PRODUCT_STRING_FS	 "FalCAN Probe gs_usb"
	#define USBD_MANUFACTURER_STRING "FalCAN Probe"
	#define DFU_INTERFACE_STRING_FS	 "FalCAN Probe firmware upgrade interface"

	#define CONFIG_HSE_OSC_SPEED	 8000000
	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define CONFIG_PHY				 1
	#define CONFIG_PHY_SILENT		 1
	#define CAN_S_GPIO_Port			 GPIOC
	#define CAN_S_Pin				 GPIO_PIN_13

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_12 /* green */
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_13 /* red */
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 0

#elif defined(BOARD_usb2can)
	#define USBD_PRODUCT_STRING_FS	 "USB2CAN RCA gs_usb"
	#define USBD_MANUFACTURER_STRING "Roboter Club Aachen"
	#define DFU_INTERFACE_STRING_FS	 "usb2can firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDTX_GPIO_Port			 GPIOA
	#define LEDTX_Pin				 GPIO_PIN_1 /* blue */
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDTX_Active_High		 0

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_3 /* green */
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDRX_Active_High		 0

/*************** STM32F072 ***************/

#elif defined(BOARD_CANable_MKS)
	#define USBD_PRODUCT_STRING_FS	 "CANable-MKS gs_usb"
	#define USBD_MANUFACTURER_STRING "makerbase"
	#define DFU_INTERFACE_STRING_FS	 "CANable-MKS firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOA
	#define LEDRX_Pin				 GPIO_PIN_1
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOA
	#define LEDTX_Pin				 GPIO_PIN_0
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDTX_Active_High		 0

#elif defined(BOARD_CONVERTDEVICE_xCAN)
	#define USBD_PRODUCT_STRING_FS	 "ConvertDevice xCAN"
	#define USBD_MANUFACTURER_STRING "ConvertDevice"
	#define DFU_INTERFACE_STRING_FS	 "ConvertDevice xCAN firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOA
	#define LEDRX_Pin				 GPIO_PIN_0
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOA
	#define LEDTX_Pin				 GPIO_PIN_1
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 0

#elif defined(BOARD_DSD_TECH_SH_C30A)
	#define USBD_PRODUCT_STRING_FS	 "SH-C30A USB to CAN adapter"
	#define USBD_MANUFACTURER_STRING "DSD TECH"
	#define DFU_INTERFACE_STRING_FS	 "SH-C30A firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_1
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_0
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 0

#elif defined(BOARD_FYSETC_UCAN)
	#define USBD_PRODUCT_STRING_FS	 "UCAN USB to CAN adapter"
	#define USBD_MANUFACTURER_STRING "FYSETC"
	#define DFU_INTERFACE_STRING_FS	 "UCAN firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOA
	#define LEDRX_Pin				 GPIO_PIN_1
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 1

	#define LEDTX_GPIO_Port			 GPIOA
	#define LEDTX_Pin				 GPIO_PIN_0
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 1

#elif defined(BOARD_RH02)
	#define USBD_PRODUCT_STRING_FS	 "RH02 gs_usb"
	#define USBD_MANUFACTURER_STRING "Jhoinrch"
	#define DFU_INTERFACE_STRING_FS	 "Jhoinrch RH02 firmware upgrade interface"

	#define CONFIG_HSE_OSC_SPEED	 24000000
	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_0
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 1

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_1
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 1

#elif defined(BOARD_can_module_com_classic)
	#define USBD_PRODUCT_STRING_FS	 "USBCAN ADAPTER"
	#define USBD_MANUFACTURER_STRING "can-module.com"
	#define DFU_INTERFACE_STRING_FS	 "USBCAN firmware upgrade interface"

	#define CONFIG_HSE_OSC_SPEED	 8000000
	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_0
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 1

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_1
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 1

#elif defined(BOARD_candleLight)
	#define USBD_PRODUCT_STRING_FS	 "candleLight USB to CAN adapter"
	#define USBD_MANUFACTURER_STRING "bytewerk"
	#define DFU_INTERFACE_STRING_FS	 "candleLight firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 48000000

	#define CAN_INTERFACE			 CAN
	#define CAN_CLOCK_SPEED			 48000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CAN_FILTER		 1

	#define CONFIG_PHY				 1
	#define CONFIG_PHY_SILENT		 1
	#define CAN_S_GPIO_Port			 GPIOC
	#define CAN_S_Pin				 GPIO_PIN_13

	#define LEDRX_GPIO_Port			 GPIOA
	#define LEDRX_Pin				 GPIO_PIN_0
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOA
	#define LEDTX_Pin				 GPIO_PIN_1
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDTX_Active_High		 0

/*************** STM32F407 ***************/

#elif defined(BOARD_STM32F4_DevBoard)
	#define USBD_PRODUCT_STRING_FS	 "STM32F4VE Dev Board"
	#define USBD_MANUFACTURER_STRING "misc"
	#define DFU_INTERFACE_STRING_FS	 "STM32F4VE firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 96000000

	#define CAN_INTERFACE			 CAN1
	#define CAN_CLOCK_SPEED			 42000000
	#define NUM_CAN_CHANNEL			 1

	#define CONFIG_PHY				 1
	#define CONFIG_PHY_SILENT		 1
	#define CAN_S_GPIO_Port			 GPIOA
	#define CAN_S_Pin				 GPIO_PIN_10

	#define LEDRX_GPIO_Port			 GPIOA
	#define LEDRX_Pin				 GPIO_PIN_6
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOA
	#define LEDTX_Pin				 GPIO_PIN_7
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_OD
	#define LEDTX_Active_High		 0

	#define USB_GPIO_Port			 GPIOA
	#define USB_Pin_DM				 GPIO_PIN_11
	#define USB_Pin_DP				 GPIO_PIN_12

	#define CONFIG_TERMINATION		 1
	#define TERM_GPIO_Port			 GPIOB
	#define TERM_Pin				 GPIO_PIN_3
	#define TERM_Mode				 GPIO_MODE_OUTPUT_PP
	#define TERM_Active_High		 1

/*************** STM32G0B1 ***************/

#elif defined(BOARD_CONVERTDEVICE_xCANFD)
	#define USBD_PRODUCT_STRING_FS	 "ConvertDevice xCANFD"
	#define USBD_MANUFACTURER_STRING "ConvertDevice"
	#define DFU_INTERFACE_STRING_FS	 "ConvertDevice xCANFD firmware upgrade interface"

	#define TIM2_CLOCK_SPEED		 64000000

	#define CAN_INTERFACE			 FDCAN1
	#define CAN_CLOCK_SPEED			 40000000
	#define NUM_CAN_CHANNEL			 1
	#define CONFIG_CANFD			 1

	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_6
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 0

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_6
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 0

#elif defined(BOARD_budgetcan)
	#define USBD_PRODUCT_STRING_FS	 "budgetcan gs_usb"
	#define USBD_MANUFACTURER_STRING "budgetcan"
	#define DFU_INTERFACE_STRING_FS	 "budgetcan firmware upgrade interface"

	/*
	 * ---- 编译期开关：时钟源 ----
	 *
	 * device_g0.c 里本来就有 #if defined(CONFIG_HSE_OSC_SPEED) / #else 两条
	 * 独立分支，所以这个宏本身就是开关：
	 *
	 *   定义  -> 走板上 12 MHz 晶振
	 *   注释  -> 走内部 HSI
	 *
	 * 两者都能得到 40 MHz 的 FDCAN 内核时钟，差别在精度与来源：
	 *
	 *   HSE  12 MHz 晶振（+/-20~50 ppm）
	 *        VCO = 12/3*60 = 240 MHz
	 *        PLLQ = /5 -> 48 MHz USB
	 *        PLLR = /6 -> 40 MHz SYSCLK = PCLK1 = FDCAN 内核时钟
	 *        12 MHz 基准无法从一个 PLLQ 同时得到 48 MHz 和 40 MHz，
	 *        因此 USB 独占 PLLQ，CAN 改走 PCLK1。
	 *
	 *   HSI（不定义）
	 *        VCO = 16/1*20 = 320 MHz
	 *        PLLQ = /8 -> 40 MHz FDCAN
	 *        PLLR = /5 -> 64 MHz SYSCLK = PCLK1
	 *        USB 由 HSI48 直接供给，并用 CRS 以 USB SOF 为基准校准。
	 */
	#define CONFIG_HSE_OSC_SPEED	 12000000

	/*
	 * SYSCLK 随 PLLR 而变，TIM2 挂在 PCLK1 上，分频值必须跟着走，
	 * 否则所有硬件时间戳都会偏。
	 */
	#ifdef CONFIG_HSE_OSC_SPEED
		#define TIM2_CLOCK_SPEED		 40000000	/* 240/6 */
	#else
		#define TIM2_CLOCK_SPEED		 64000000	/* 320/5 */
	#endif

	#define CAN_INTERFACE			 FDCAN1
	#define CAN_INTERFACE2			 FDCAN2
	#define CAN_CLOCK_SPEED			 40000000
	#define NUM_CAN_CHANNEL			 2
	#define CONFIG_CANFD			 1

	/*
	 * ---- 编译期开关：D+ 外部上拉 ----
	 *
	 * 定义 CONFIG_USB_EXTERNAL_PULLUP 表示板上 D+ 有外部 1.5 kOhm 上拉。
	 *
	 * 有外部上拉时，MCU 复位后上拉立即生效，主机会认为设备始终在线而不再
	 * 重新枚举，继续用旧地址寻址已经复位到地址 0 的控制器，所有控制传输
	 * 都返回 ERROR_GEN_FAILURE，只能物理拔线恢复。因此启动时需要主动拉低
	 * D+/D- 制造一次断开（见 main.c）。
	 *
	 * 去掉该电阻后由 MCU 内部上拉（DPPU）负责，复位时天然断开，无需脉冲。
	 */
	/* #define CONFIG_USB_EXTERNAL_PULLUP 1 */

	/*
	 * The production board uses CA-IS2062A isolated transceivers which have no
	 * standby or termination control pins, so CONFIG_PHY_STANDBY and
	 * CONFIG_TERMINATION are not enabled here.
	 */

	/* station id indicator: PA5/PA6/PA7 show the id in binary */
	#define USER_ID_LED0_GPIO_Port	 GPIOA
	#define USER_ID_LED0_Pin		 GPIO_PIN_5
	#define USER_ID_LED1_GPIO_Port	 GPIOA
	#define USER_ID_LED1_Pin		 GPIO_PIN_6
	#define USER_ID_LED2_GPIO_Port	 GPIOA
	#define USER_ID_LED2_Pin		 GPIO_PIN_7
	/* 低电平点亮（LED 阳极接 VCC，阴极经限流电阻接 GPIO） */
	#define USER_ID_LED_Active_High	 0

	/* CAN activity LEDs */
	#define LEDRX_GPIO_Port			 GPIOB
	#define LEDRX_Pin				 GPIO_PIN_4
	#define LEDRX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDRX_Active_High		 1

	#define LEDTX_GPIO_Port			 GPIOB
	#define LEDTX_Pin				 GPIO_PIN_3
	#define LEDTX_Mode				 GPIO_MODE_OUTPUT_PP
	#define LEDTX_Active_High		 1

#else
	#error please define BOARD
#endif

#ifndef CONFIG_PHY
#if defined(CONFIG_PHY_STANDBY) || defined(CONFIG_PHY_SILENT)
#error Defined CONFIG_PHY_STANDBY or CONFIG_PHY_SILENT without CONFIG_PHY
#endif
#endif

#ifdef nCANSTBY_Pin
#ifndef CONFIG_PHY_STANDBY
#error Defined nCANSTBY_Pin without CONFIG_PHY_STANDBY
#endif
#else
#define nCANSTBY_Port		 GPIOA
#define nCANSTBY_Pin		 GPIO_PIN_0
#define nCANSTBY_Active_High 0
#endif

#ifdef CAN_S_Pin
#ifndef CONFIG_PHY_SILENT
#error Defined CAN_S_Pin without CONFIG_PHY_SILENT
#endif
#else
#define CAN_S_GPIO_Port GPIOA
#define CAN_S_Pin		GPIO_PIN_0
#endif

#ifdef TERM_Pin
#ifndef CONFIG_TERMINATION
#error Defined TERM_Pin without CONFIG_TERMINATION
#endif
#else
#define TERM_GPIO_Port	 GPIOA
#define TERM_Pin		 GPIO_PIN_0
#define TERM_Mode		 GPIO_MODE_OUTPUT_PP
#define TERM_Active_High 1
#endif
