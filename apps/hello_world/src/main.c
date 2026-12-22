#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#define LED_USER DT_ALIAS(led0)
#define SLEEP_TIME_MS   1000

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_USER, gpios);

int main(void)
{

    int ret;
    bool led_state = true;

    if (gpio_is_ready_dt(&led)) {
        ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
        if (ret < 0) {
            printk("Error %d: failed to configure LED device %s pin %d\n",
                   ret, led.port->name, led.pin);
            return ret;
        }
    }
    else {
        printk("Error: LED device %s pin %d is not ready\n", led.port->name, led.pin);
        return ENODEV;
    }


    while (1) {
        ret = gpio_pin_toggle_dt(&led);
        if (ret < 0) {
            printk("LED toggle failed: %d\n", ret);
            return ret;
        }

        led_state = !led_state;

        printk("user led is %s!\n", led_state ? "ON": "OFF");
        k_msleep(SLEEP_TIME_MS);
    }

    return 0;
}