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

#pragma once

#include <stdint.h>

#include "led.h"

/*
 * A 32-bit "user id" that can be stored persistently in flash and is
 * queried/set via the gs_usb control requests GS_USB_BREQ_GET_USER_ID /
 * GS_USB_BREQ_SET_USER_ID. It can be used to identify a device (e.g. to
 * display the id on LEDs so that a user can map a canX interface to a
 * physical adapter).
 */

/* Initialize the cached user id, called once at startup. */
void user_id_init(void);

/* Return the currently stored user id (0 if none). */
uint32_t user_id_get(void);

/*
 * Store a new user id in flash. Returns 0 on success, negative errno on
 * failure. On platforms without a persistent implementation (e.g. STM32F0/F4)
 * this always fails.
 */
int user_id_set(uint32_t user_id);

/*
 * Display the current user id on the given LED by blinking it user_id times
 * (e.g. user_id == 3 -> three short blinks), followed by a pause, repeating
 * forever. A user_id of 0 is shown as a single long blink. This lets a user
 * map a canX interface to a physical adapter by counting the blinks.
 */
void user_id_led_show(led_data_t *leds);
