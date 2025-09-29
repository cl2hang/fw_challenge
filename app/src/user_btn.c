/**
 * @file  user_btn.c
 * @brief For detecting button press events.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(fc_btn);

// button event callback
static fn_btn_callback s_btn_cb = NULL;

// for button deboucing
#define MIN_DEBOUCE_GAP_IN_CYCLES 100000
static uint32_t s_gpio_last_timestamp = 0U;

/* GPIO (button) device handle */
#define BTN_NODE DT_ALIAS(btn_user)
#if !DT_NODE_HAS_STATUS_OKAY(BTN_NODE)
#error "Unsupported board: btn-user devicetree alias is not defined"
#endif

static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET_OR(BTN_NODE, gpios, {0});
static struct gpio_callback button_cb_data;

/**
 * @brief GPIO pin state change callback, called within GPIO ISR.
 *        Use "s_gpio_last_timestamp" for debounce and elliminate any unnecesary double clicks.
 *
 * 		  It looks that button debouce is not necessary for most of the DEV boards.
 * 	      But, we can still use the same idea to prevent continues button click (such
 *        as double-click). Will treat such continues click as only one click.
 */
void on_gpio_pin_state_changed(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	uint32_t t = k_cycle_get_32();
	if (t - s_gpio_last_timestamp >= MIN_DEBOUCE_GAP_IN_CYCLES)
	{
		LOG_INF("Button pressed at %" PRIu32 "\n", t);
		if (s_btn_cb != NULL)
		{
			s_btn_cb();
		}
	}
	s_gpio_last_timestamp = t;
}

/**
 * @brief Initialzation. Check and set up the BUTTON GPIO pin and attach it with the GPIO callback.
 *
 * @param cb the callback.
 *
 * @return 0 on success.
 * @return -ENODEV  device error.
 * @return -1  calibration failure.
 */
int fc_btn_init(fn_btn_callback cb)
{

	if (!gpio_is_ready_dt(&button))
	{
		LOG_ERR("Error: button device %s is not ready.", button.port->name);
		return -ENODEV;
	}

	int ret = gpio_pin_configure_dt(&button, GPIO_INPUT);
	if (ret != 0)
	{
		LOG_ERR("Failed to configure %s pin %d. Error: %d.", button.port->name, button.pin, ret);
		return -1;
	}

	ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_INACTIVE);
	if (ret != 0)
	{
		LOG_ERR("Failed to configure interrupt on %s pin %d. Error: %d.", button.port->name, button.pin, ret);
		return -1;
	}

	gpio_init_callback(&button_cb_data, on_gpio_pin_state_changed, BIT(button.pin));
	gpio_add_callback(button.port, &button_cb_data);
	LOG_INF("Set up button at %s pin %d.", button.port->name, button.pin);

	// set the button cliked callback
	s_btn_cb = cb;

	return 0;
}
