/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   1000

/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define BUTTON1_NODE DT_ALIAS(button1)
#define BUTTON2_NODE DT_ALIAS(button2)

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec ext_led = GPIO_DT_SPEC_GET(LED1_NODE, gpios);
static const struct gpio_dt_spec btn1 = GPIO_DT_SPEC_GET(BUTTON1_NODE, gpios);
static const struct gpio_dt_spec btn2 = GPIO_DT_SPEC_GET(BUTTON2_NODE, gpios);

int main(void)
{
	int ret;
	bool led_state = true;

	if (!gpio_is_ready_dt(&led)) {
		return -1;
	}

	if (!gpio_is_ready_dt(&ext_led)) {
		return -1;
	}

	if (!gpio_is_ready_dt(&btn1)) {
		return -1;
	}

	if (!gpio_is_ready_dt(&btn2)) {
		return -1;
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return -1;
	}

	ret = gpio_pin_configure_dt(&ext_led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return -1;
	}

	ret = gpio_pin_configure_dt(&btn1, GPIO_INPUT);
	if (ret < 0) {
		return -1;
	}

	ret = gpio_pin_configure_dt(&btn2, GPIO_INPUT);
	if (ret < 0) {
		return -1;
	}

	while (1) {

		led_state = !led_state;

		ret = gpio_pin_toggle_dt(&ext_led);
		if (ret < 0) {
			return -1;
		}

		int val1 = gpio_pin_get_dt(&btn1);
		int val2 = gpio_pin_get_dt(&btn2);

		if((val1 == 1) & (val2 == 1)){

				k_msleep(250);

		} else if ((val1 == 0) & (val2 == 1)){

				k_msleep(500);

		} else if ((val1 == 1) & (val2 == 0)){

				k_msleep(500);

		} else {

				k_msleep(1000);

		}

	}
	return 0;
}
