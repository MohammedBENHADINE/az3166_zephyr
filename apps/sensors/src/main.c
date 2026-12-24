#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

const struct device *const dev = DEVICE_DT_GET(DT_ALIAS(th0));
struct sensor_value temp, hum;



int main(void)
{
    int ret;

    if (!device_is_ready(dev)) {
        printk("Sensor device not ready.\n");
        return 0;
    }

    while (1) {
        ret = sensor_sample_fetch(dev);
        if (ret) {
            printk("Sensor sample fetch error: %d\n", ret);
            return 0;
        }

        ret = sensor_channel_get(dev, SENSOR_CHAN_AMBIENT_TEMP, &temp);
        if (ret) {
            printk("Cannot read HTS221 temperature channel: %d\n", ret);
            return 0;
        }

        ret = sensor_channel_get(dev, SENSOR_CHAN_HUMIDITY, &hum);
        if (ret) {
            printk("Cannot read HTS221 humidity channel: %d\n", ret);
            return 0;
        }

        printk("Temperature: %d C\n", temp.val1);
        printk("Humidity: %d %%\n", hum.val1);

        k_sleep(K_MSEC(1000));

    }

    return 0;
}