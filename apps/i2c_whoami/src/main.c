#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>


#define WHOAMI_REG 0x0F

static const struct i2c_dt_spec th0 = I2C_DT_SPEC_GET(DT_ALIAS(th0));



int main(void)
{
    int ret;
    uint8_t whoami;
    if (!device_is_ready_dt(th0)) {
        printk("I2C bus device not ready.\n");
        return -ENODEV;
    }
    ret = i2c_reg_read_byte_dt(&th0, WHOAMI_REG, &whoami);
    if (ret) {
        printk("Failed to read WHOAMI register: %d\n", ret);
        return -1;
    }
    printk("WHOAMI register value: 0x%02X\n", whoami);

    return 0;
}