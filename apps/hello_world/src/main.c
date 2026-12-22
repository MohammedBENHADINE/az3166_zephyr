#include <zephyr/kernel.h>

int main(void)
{
    const int32_t sleep_time = 2000;

    while (1) {
        printk("Hello World! %s\n", CONFIG_BOARD);
        k_msleep(sleep_time);
    }
    return 0;
}