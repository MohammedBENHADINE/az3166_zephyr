#include <zephyr/kernel.h>
#include <zephyr/drivers/led.h>
#include <zephyr/input/input.h>

#define SLEEP_TIME_MS   1000

static const struct led_dt_spec led = LED_DT_SPEC_GET(DT_ALIAS(led0));
static const struct button_dt_spec button_a = BUTTON_DT_SPEC_GET(DT_ALIAS(sw0));


static void on_key(struct input_event *evt, void *user_data)
{
    /* 1. react only to a press, not a release */
    /* 2. button A: LED on.  button B: LED off */
    if(evt->code==INPUT_KEY_A && evt->value==1) { 
        printk("Button A pressed, turning LED on\n");
        led_on_dt(&led);
    }
    else if(evt->code==INPUT_KEY_B && evt->value==1) {
        printk("Button B pressed, turning LED off\n");
        led_off_dt(&led);
    }
}
INPUT_CALLBACK_DEFINE(NULL, on_key, NULL);


int main(void)
{
    printk("custom input callback example\n");

    return 0;
}