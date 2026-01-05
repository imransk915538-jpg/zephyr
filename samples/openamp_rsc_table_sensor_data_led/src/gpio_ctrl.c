#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include "gpio_ctrl.h"

/* Same alias you already use */
#define LED0_NODE DT_ALIAS(led0)

static const struct gpio_dt_spec led =
    GPIO_DT_SPEC_GET(LED0_NODE, gpios);

void gpio_ctrl_init(void)
{
    if (!gpio_is_ready_dt(&led)) {
        return;
    }

    gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
}

void led_on(void)
{
    gpio_pin_set_dt(&led, 1);
}

void led_off(void)
{
    gpio_pin_set_dt(&led, 0);
}


