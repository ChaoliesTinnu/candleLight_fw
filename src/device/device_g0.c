/*
 *
 * The MIT License (MIT)
 *
 * Copyright (c) 2022 Ryan Edwards
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 */

#include "board.h"
#include "can.h"
#include "device.h"
#include "hal_include.h"

void device_can_init(can_data_t __maybe_unused *channel,
					 const struct board_channel_config *channel_config)
{
	RCC_PeriphCLKInitTypeDef PeriphClkInit = {
		.PeriphClockSelection = RCC_PERIPHCLK_FDCAN,
#if defined(CONFIG_HSE_OSC_SPEED)
		/*
		 * With the crystal PLL, PLLQ is spent on the 48 MHz USB clock, so
		 * the CAN kernel clock comes from PCLK1 instead. device_sysclock_config
		 * sets SYSCLK (and hence PCLK1) to CAN_CLOCK_SPEED for this case.
		 */
		.FdcanClockSelection = RCC_FDCANCLKSOURCE_PCLK1,
#else
		.FdcanClockSelection = RCC_FDCANCLKSOURCE_PLL,
#endif
	};
	HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit);
	__HAL_RCC_FDCAN_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	GPIO_InitTypeDef itd = {
		.Mode = GPIO_MODE_AF_PP,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
	};
	if (channel_config->interface == FDCAN1) {
		itd.Pin = GPIO_PIN_8 | GPIO_PIN_9;   /* FDCAN1_RX=PB8, FDCAN1_TX=PB9 */
		itd.Alternate = GPIO_AF3_FDCAN1;
	} else {
		itd.Pin = GPIO_PIN_0 | GPIO_PIN_1;   /* FDCAN2_RX=PB0, FDCAN2_TX=PB1 */
		itd.Alternate = GPIO_AF3_FDCAN2;
	}
	HAL_GPIO_Init(GPIOB, &itd);
}

void device_sysclock_config(void) {
	__HAL_RCC_SYSCFG_CLK_ENABLE();
	__HAL_RCC_PWR_CLK_ENABLE();

	/* Configure the main internal regulator output voltage	*/
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

	/*
	 * Initializes the RCC Oscillators according to the specified parameters in the
	 * RCC_OscInitTypeDef structure.
	 */
#if defined(CONFIG_HSE_OSC_SPEED)
	/* The PLL settings below are only valid for a 12 MHz crystal. */
	BUILD_BUG_ON(CONFIG_HSE_OSC_SPEED != 12000000);
#endif

	RCC_OscInitTypeDef RCC_OscInitStruct = {
#if defined(CONFIG_HSE_OSC_SPEED)
		/*
		 * Run everything from the external crystal so that both USB and
		 * CAN share one accurate reference.
		 *
		 * VCO = 12 MHz / 3 * 60 = 240 MHz
		 *   PLLQ = /5 -> 48 MHz exactly, fed to the USB peripheral
		 *   PLLR = /6 -> 40 MHz, SYSCLK and PCLK1, which is what the
		 *                FDCAN kernel clock is taken from (see
		 *                device_can_init).  Base clocks of 12 MHz cannot
		 *                produce 48 MHz and 40 MHz from the same PLLQ, so
		 *                USB owns PLLQ and CAN runs off PCLK1.
		 */
		.OscillatorType = RCC_OSCILLATORTYPE_HSE,
		.HSEState = RCC_HSE_ON,
		.PLL.PLLSource = RCC_PLLSOURCE_HSE,
		.PLL.PLLM = RCC_PLLM_DIV3,
		.PLL.PLLN = 60,
#else
		.OscillatorType = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_HSI48,
		.HSIState = RCC_HSI_ON,
		.HSI48State = RCC_HSI48_ON,
		.HSIDiv = RCC_HSI_DIV1,
		.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT,
		.PLL.PLLSource = RCC_PLLSOURCE_HSI,
		.PLL.PLLM = RCC_PLLM_DIV1,
		.PLL.PLLN = 20,
#endif
		.PLL.PLLState = RCC_PLL_ON,
		.PLL.PLLP = RCC_PLLP_DIV2,
#if defined(CONFIG_HSE_OSC_SPEED)
		.PLL.PLLQ = RCC_PLLQ_DIV5,		/* 240 MHz / 5 = 48 MHz USB */
		.PLL.PLLR = RCC_PLLR_DIV6,		/* 240 MHz / 6 = 40 MHz SYSCLK */
#else
		.PLL.PLLQ = RCC_PLLQ_DIV8,		/* 320 MHz / 8 = 40 MHz FDCAN */
		.PLL.PLLR = RCC_PLLR_DIV5,		/* 320 MHz / 5 = 64 MHz SYSCLK */
#endif
	};
	HAL_RCC_OscConfig(&RCC_OscInitStruct);

	/* Initializes the CPU, AHB and APB buses clocks */
	RCC_ClkInitTypeDef RCC_ClkInitStruct = {
		.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1,
		.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK,
		.AHBCLKDivider = RCC_SYSCLK_DIV1,
		.APB1CLKDivider = RCC_HCLK_DIV1,
	};
#if defined(CONFIG_HSE_OSC_SPEED)
	HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1);
#else
	HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
#endif

	RCC_PeriphCLKInitTypeDef PeriphClkInit = {
		.PeriphClockSelection = RCC_PERIPHCLK_USB,
#if defined(CONFIG_HSE_OSC_SPEED)
		/* 48 MHz from PLLQ, i.e. derived from the 12 MHz crystal */
		.UsbClockSelection = RCC_USBCLKSOURCE_PLL,
#else
		.UsbClockSelection = RCC_USBCLKSOURCE_HSI48,
#endif
	};
	HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit);

#if !defined(CONFIG_HSE_OSC_SPEED)
	/*
	 * Trim HSI48 against the USB start-of-frame packets.
	 *
	 * Without CRS the HSI48 RC oscillator runs on its untrimmed factory
	 * value, which is subject to manufacturing spread and temperature drift.
	 * USB full speed allows only +/-0.25%, which an untrimmed HSI48 does not
	 * guarantee, so links can work on one board and fail on another.
	 *
	 * Only needed when USB is clocked from HSI48; with the crystal (HSE ->
	 * PLLQ) the reference is already accurate and CRS has nothing to trim.
	 */
	__HAL_RCC_CRS_CLK_ENABLE();
	RCC_CRSInitTypeDef RCC_CRSInitStruct = {
		.Prescaler = RCC_CRS_SYNC_DIV1,
		.Source = RCC_CRS_SYNC_SOURCE_USB,
		.Polarity = RCC_CRS_SYNC_POLARITY_RISING,
		.ReloadValue = __HAL_RCC_CRS_RELOADVALUE_CALCULATE(48000000, 1000),
		.ErrorLimitValue = 34,
		.HSI48CalibrationValue = 32,
	};
	HAL_RCCEx_CRSConfig(&RCC_CRSInitStruct);
#endif

	/*
	 * HAL_RCC_GetHCLKFreq() derives SYSCLK from HSE_VALUE, but the HAL
	 * library is compiled without config.h and therefore still assumes the
	 * 8 MHz default. Deriving from it would compute VCO = 8/3*60 = 160 MHz
	 * and SYSCLK = 160/6 = 26.7 MHz instead of the real 40 MHz, which
	 * would make every HAL_Delay() and timestamp 1.5x off.
	 *
	 * With CONFIG_HSE_OSC_SPEED the PLL is fixed to PLLR = /6 of a 240 MHz
	 * VCO, and that SYSCLK doubles as PCLK1 and the FDCAN kernel clock, so
	 * CAN_CLOCK_SPEED is the true value here.
	 */
#if defined(CONFIG_HSE_OSC_SPEED)
	HAL_SYSTICK_Config(CAN_CLOCK_SPEED / 1000);
#else
	HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq()/1000);
#endif

	HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK);

	/* SysTick_IRQn interrupt configuration */
	HAL_NVIC_SetPriority(SysTick_IRQn, 0, 0);
}
