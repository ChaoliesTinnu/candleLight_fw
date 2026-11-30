/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2026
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
 */

#include <stdbool.h>
#include <stdint.h>

#include "hal_include.h"
#include "led.h"
#include "user_id.h"
#include "util.h"

/*
 * Persistent user id storage in the last 2 kByte flash page.
 *
 * Layout (all little endian):
 *	+0x000: magic   (u32)
 *	+0x004: user_id (u32)
 *	+0x008: crc     (u32) = magic ^ user_id ^ 0xa5a5a5a5
 *	+0x00c: unused
 */
#if defined(STM32G0)

#define USER_ID_MAGIC 0x55534944 /* "D I S U" */

/* STM32G0B1: 128 kByte flash @ 0x08000000, 2 kByte pages */
#define USER_ID_FLASH_BASE ((uint32_t)0x0801F800)
#define USER_ID_FLASH_PAGE ((USER_ID_FLASH_BASE - FLASH_BASE) / FLASH_PAGE_SIZE)
#define USER_ID_MAGIC_OFF 0
#define USER_ID_VALUE_OFF 4
#define USER_ID_CRC_OFF   8

static uint32_t user_id;

static uint32_t user_id_crc(uint32_t magic, uint32_t value)
{
	return magic ^ value ^ 0xa5a5a5a5;
}

void user_id_init(void)
{
	const volatile uint32_t *p = (const volatile uint32_t *)USER_ID_FLASH_BASE;
	uint32_t magic = p[USER_ID_MAGIC_OFF / 4];
	uint32_t value = p[USER_ID_VALUE_OFF / 4];
	uint32_t crc = p[USER_ID_CRC_OFF / 4];

	if (magic == USER_ID_MAGIC && crc == user_id_crc(magic, value))
		user_id = value;
	else
		user_id = 0;
}

uint32_t user_id_get(void)
{
	return user_id;
}

int user_id_set(uint32_t new_id)
{
	FLASH_EraseInitTypeDef erase = {
		.TypeErase = FLASH_TYPEERASE_PAGES,
		.Banks = FLASH_BANK_1,
		.Page = USER_ID_FLASH_PAGE,
		.NbPages = 1,
	};
	uint32_t page_error;
	bool was_irq_enabled;

	if (new_id == user_id)
		return 0; /* no change */

	was_irq_enabled = disable_irq();

	HAL_FLASH_Unlock();

	if (HAL_FLASHEx_Erase(&erase, &page_error) != HAL_OK) {
		HAL_FLASH_Lock();
		goto out_restore_irq;
	}

	/* first double word: magic | user_id */
	if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, USER_ID_FLASH_BASE,
						  (uint64_t)USER_ID_MAGIC | ((uint64_t)new_id << 32)) != HAL_OK) {
		HAL_FLASH_Lock();
		goto out_restore_irq;
	}

	/* second double word: crc | 0 */
	if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, USER_ID_FLASH_BASE + 8,
						  (uint64_t)user_id_crc(USER_ID_MAGIC, new_id)) != HAL_OK) {
		HAL_FLASH_Lock();
		goto out_restore_irq;
	}

	HAL_FLASH_Lock();
	user_id = new_id;

out_restore_irq:
	restore_irq(was_irq_enabled);
	return user_id == new_id ? 0 : -1;
}

/*
 * Blink the LED user_id times (short blinks) at startup, then leave the LED
 * off. user_id == 0 is shown as a single long blink.
 *
 * This uses HAL_Delay directly (not the LED sequence engine) so the blink
 * count is reliable and independent of the main-loop LED update timing.
 */
#define USER_ID_LED_MAX_BLINKS 16
#define USER_ID_LED_ON_MS      200
#define USER_ID_LED_OFF_MS     200
#define USER_ID_LED_PAUSE_MS   1000

static void user_id_led_set(led_data_t *leds, bool on)
{
	led_state_t *led = &leds->led_state[LED_RX];
	bool level = led->is_active_high ? on : !on;

	HAL_GPIO_WritePin((GPIO_TypeDef *)led->port, led->pin,
					  level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void user_id_led_show(led_data_t *leds)
{
	uint32_t n = user_id;
	uint32_t i;

	led_set_mode(leds, LED_MODE_OFF);

	if (n == 0) {
		/* single long blink */
		user_id_led_set(leds, true);
		HAL_Delay(500);
		user_id_led_set(leds, false);
		HAL_Delay(USER_ID_LED_PAUSE_MS);
	} else {
		if (n > USER_ID_LED_MAX_BLINKS)
			n = USER_ID_LED_MAX_BLINKS;

		for (i = 0; i < n; i++) {
			user_id_led_set(leds, true);
			HAL_Delay(USER_ID_LED_ON_MS);
			user_id_led_set(leds, false);
			HAL_Delay(USER_ID_LED_OFF_MS);
		}
		HAL_Delay(USER_ID_LED_PAUSE_MS);
	}

	/* leave the LED off after showing the id */
	user_id_led_set(leds, false);
	led_set_mode(leds, LED_MODE_OFF);
}

#else /* !STM32G0 */

static uint32_t user_id;

void user_id_init(void)
{
	user_id = 0;
}

uint32_t user_id_get(void)
{
	return user_id;
}

int user_id_set(uint32_t new_id)
{
	(void)new_id;

	return -1;
}

void user_id_led_show(led_data_t *leds)
{
	(void)leds;
}

#endif /* STM32G0 */
