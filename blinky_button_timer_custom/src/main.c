/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

//define drivers
#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define BUTTON1_NODE DT_ALIAS(button1)
#define BUTTON2_NODE DT_ALIAS(button2)

//extract dt handles
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec ext_led = GPIO_DT_SPEC_GET(LED1_NODE, gpios);
static const struct gpio_dt_spec btn1 = GPIO_DT_SPEC_GET(BUTTON1_NODE, gpios);
static const struct gpio_dt_spec btn2 = GPIO_DT_SPEC_GET(BUTTON2_NODE, gpios);

//set up the go on flag
static bool go_on_flag = true;

//set up timer callback
static void timer_0_expiry_handler(struct k_timer *dummy)
{
    /*Interrupt Context - System Timer ISR */
	gpio_pin_toggle_dt(&ext_led);

	go_on_flag = true;

}

//set up timer
K_TIMER_DEFINE(timer_0, timer_0_expiry_handler, NULL);

int main(void)
{
	int ret;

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

		int val1 = gpio_pin_get_dt(&btn1);
		int val2 = gpio_pin_get_dt(&btn2);

		if((val1 == 1) & (val2 == 1)){

			if (go_on_flag == true){

				k_timer_start(&timer_0, K_MSEC(250), K_FOREVER);

				go_on_flag = false;

			} else {

				//do nothing

			}

		} else if ((val1 == 0) & (val2 == 1)){

			if (go_on_flag == true){

				k_timer_start(&timer_0, K_MSEC(500), K_FOREVER);

				go_on_flag = false;

			} else {

				//do nothing

			}

		} else if ((val1 == 1) & (val2 == 0)){


			if (go_on_flag == true){

				k_timer_start(&timer_0, K_MSEC(500), K_FOREVER);

				go_on_flag = false;

			} else {

				//do nothing

			}


		} else {

			if (go_on_flag == true){

				k_timer_start(&timer_0, K_MSEC(1000), K_FOREVER);

				go_on_flag = false;

			} else {

				//do nothing

			}
		}


	}

	return 0;
}