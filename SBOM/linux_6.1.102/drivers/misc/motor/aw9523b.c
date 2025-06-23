#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/printk.h>
#include <linux/i2c.h>
#include <linux/gpio.h>
#include <linux/gpio/driver.h>
#include <linux/bitops.h>
#include <linux/delay.h>

#define AW9523B_DEBUG(fmt, ...)   pr_debug(fmt, ##__VA_ARGS__)
#define AW9523B_NAME    "aw9523b"

#define AW9523B_ID_ADDR		0x10
#define AW9523B_ID_VALUE	0x23

#define AW9523B_INPUT_PORT0		0x0
#define AW9523B_INPUT_PORT1		0x1
#define AW9523B_OUTPUT_PORT0	0x2
#define AW9523B_OUTPUT_PORT1	0x3
#define AW9523B_CONFIG_PORT0	0x4
#define AW9523B_CONFIG_PORT1	0x5
#define AW9523B_INT_PORT0		0x6
#define AW9523B_INT_PORT1		0x7
#define AW9523B_GCR				0x11

#define GPIO_LOW				0
#define GPIO_HIGH				1

static struct i2c_client *aw9523b_client;
static int bus = 1; /* i2c bus */
module_param(bus, int, 0644);
static int reset_gpio = 0; /* reset pin gpio number */
module_param(reset_gpio, int, 0644);
static unsigned long gpio_val = 0;
module_param(gpio_val, ulong, 0644);

static int aw9523b_id;
static struct kobject *aw9523b_attrs = NULL;

static void aw9523b_reset(void)
{
	gpio_direction_output(reset_gpio, GPIO_LOW);
	udelay(20);
	gpio_direction_output(reset_gpio, GPIO_HIGH);
	udelay(1);
}

static int aw9523b_write_byte(unsigned char reg, unsigned char dat)
{
	int ret;
	char buf[2] = {0x00};

	AW9523B_DEBUG("%s: reg = %02x, value = %02x\n", __func__, reg, dat);

	buf[0] = reg;
	buf[1] = dat;

	ret = i2c_master_send(aw9523b_client, buf, 2);
	if (ret < 0)
		aw9523b_reset();
	return ret > 0 ? 0 : -EIO;
}

static int aw9523b_read_byte(unsigned char reg, unsigned char *dat)
{
	int ret;
	struct i2c_msg msg[2];
	msg[0].addr  = aw9523b_client->addr;
	msg[0].flags = aw9523b_client->flags & I2C_M_TEN;
	msg[0].len   = 1;
	msg[0].buf   = &reg;

	msg[1].addr  = aw9523b_client->addr;
	msg[1].flags = aw9523b_client->flags & I2C_M_TEN;
	msg[1].flags |= I2C_M_RD;
	msg[1].len   = 1;
	msg[1].buf   = dat;
	ret = i2c_transfer(aw9523b_client->adapter, msg, 2);

	AW9523B_DEBUG("%s: reg = %02x, value = %02x\n", __func__, reg, *dat);
	if (ret < 0)
		aw9523b_reset();

	return ret > 0 ? 0 : -EIO;
}

static void aw9523b_gpio_group_set(struct gpio_chip *chip, unsigned long *mask, unsigned long *bits)
{
	unsigned long value;

	value = gpio_val & ~mask[0];
	value |= mask[0] & bits[0];
	gpio_val = value;

	/* set port0 */
	if (mask[0] & 0xff)
		aw9523b_write_byte(AW9523B_OUTPUT_PORT0, gpio_val & 0xff);

	/* set port1 */
	if ((mask[0] >> 8) & 0xff)
		aw9523b_write_byte(AW9523B_OUTPUT_PORT1, (gpio_val >> 8) & 0xff);
}

static int aw9523b_gpio_get(struct gpio_chip *chip, unsigned offset)
{
	int ret;
	unsigned char value;
	if (offset < 8) {
		ret = aw9523b_read_byte(AW9523B_INPUT_PORT0, &value);
		if (ret < 0) {
			pr_err("read aw9523b INPUT_PORT0 register failed\n");
			return ret;
		}
		return (value >> offset) & 1;
	} else if (offset < 16) {
		ret = aw9523b_read_byte(AW9523B_INPUT_PORT1, &value);
		if (ret < 0) {
			pr_err("read aw9523b INPUT_PORT1 register failed\n");
			return ret;
		}
		return (value >> (offset - 8)) & 1;
	}
	return -EINVAL;
}

static void aw9523b_gpio_set(struct gpio_chip *chip, unsigned offset, int value)
{
	if (value)
		set_bit(offset, &gpio_val);
	else
		clear_bit(offset, &gpio_val);

	if (offset < 8)
		aw9523b_write_byte(AW9523B_OUTPUT_PORT0, gpio_val & 0xff);
	else if (offset < 16)
		aw9523b_write_byte(AW9523B_OUTPUT_PORT1, (gpio_val >> 8) & 0xff);
}

static int aw9523b_get_direction(struct gpio_chip *chip, unsigned offset)
{
	int ret;
	unsigned char value;
	if (offset < 8) {
		ret = aw9523b_read_byte(AW9523B_CONFIG_PORT0, &value);
		if (ret < 0)
			return ret;
		return (value >> offset) & 1;
	} else if (offset < 16) {
		ret = aw9523b_read_byte(AW9523B_CONFIG_PORT1, &value);
		if (ret < 0)
			return ret;
		return (value >> (offset - 8)) & 1;
	}
	return -EINVAL;
}

static int aw9523b_direction_input(struct gpio_chip *chip, unsigned offset)
{
	int ret;
	unsigned long value;
	if (offset < 8) {
		ret = aw9523b_read_byte(AW9523B_CONFIG_PORT0, (unsigned char *)&value);
		if (ret < 0)
			return ret;
		set_bit(offset, &value);
		return aw9523b_write_byte(AW9523B_CONFIG_PORT0, value);
	} else if (offset < 16) {
		ret = aw9523b_read_byte(AW9523B_CONFIG_PORT1, (unsigned char *)&value);
		if (ret < 0)
			return ret;
		set_bit(offset - 8, &value);
		return aw9523b_write_byte(AW9523B_CONFIG_PORT1, value);
	}
	return -EINVAL;
}

static int aw9523b_direction_output(struct gpio_chip *chip, unsigned offset, int val)
{
	int ret;
	unsigned long value;
	if (offset < 8) {
		ret = aw9523b_read_byte(AW9523B_CONFIG_PORT0, (unsigned char *)&value);
		if (ret < 0)
			return ret;
		clear_bit(offset, &value);
		aw9523b_write_byte(AW9523B_CONFIG_PORT0, value);
	} else if (offset < 16) {
		ret =aw9523b_read_byte(AW9523B_CONFIG_PORT1, (unsigned char *)&value);
		if (ret < 0)
			return ret;
		clear_bit(offset - 8, &value);
		aw9523b_write_byte(AW9523B_CONFIG_PORT1, value);
	} else {
		return -EINVAL;
	}
	aw9523b_gpio_set(chip, offset, val);
	return 0;
}

static struct gpio_chip aw9523b_gpio_chip = {
	.label = AW9523B_NAME,
	.owner = THIS_MODULE,
	.base = -1,
	.ngpio = 16,
	.can_sleep = true,
	.get_direction = aw9523b_get_direction,
	.direction_input = aw9523b_direction_input,
	.direction_output = aw9523b_direction_output,
	.get = aw9523b_gpio_get,
	.set = aw9523b_gpio_set,
	//.set_multiple = aw9523b_gpio_group_set,
};

static struct i2c_board_info aw9523b_info =
{
	I2C_BOARD_INFO(AW9523B_NAME, 0x58),
};

static ssize_t aw9523b_device_read(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "%#x\n", aw9523b_id);
}

static struct kobj_attribute aw9523b_device_obj = __ATTR(aw9523b_id, S_IRUGO, aw9523b_device_read, NULL);

static struct attribute *aw9523b_dump_attrs[] = {
	&aw9523b_device_obj.attr,
	NULL,
};

static struct attribute_group aw9523b_group = {
	.attrs = aw9523b_dump_attrs,
};

static int aw9523b_hw_init(void)
{
	unsigned char value;
	/* reset aw9523b */
	aw9523b_reset();

	/* check if aw9523b present */
	if (aw9523b_read_byte(AW9523B_ID_ADDR, &value) < 0 || value != AW9523B_ID_VALUE) {
		pr_err("aw9523b not present\n");
		return -ENODEV;
	}
	aw9523b_id = value;
	/* disable irq of aw9523b */
	aw9523b_write_byte(AW9523B_INT_PORT0, 0xff);
	aw9523b_write_byte(AW9523B_INT_PORT1, 0xff);

	/* set port0 to push-pull mode */
	aw9523b_write_byte(AW9523B_GCR, 0x10);

	/* set inititial value for aw9523b */
	aw9523b_write_byte(AW9523B_OUTPUT_PORT0, gpio_val & 0xff);
	aw9523b_write_byte(AW9523B_OUTPUT_PORT1, (gpio_val >> 8) & 0xff);

	return 0;
}

static int aw9523b_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
	int ret;
	struct device *dev = &client->dev;

	gpio_request(reset_gpio, "aw9523b_reset_gpio");

	ret = aw9523b_hw_init();
	if (ret < 0) {
		goto err_out;
	}

	aw9523b_gpio_chip.dev = dev;
	ret = gpiochip_add(&aw9523b_gpio_chip);
	if (ret) {
		dev_err(dev, "aw9523b probe failed\n");
		goto err_out;
	}

	dev_info(dev, "aw9523b probe success, gpio base = %d\n", aw9523b_gpio_chip.base);
	return 0;
err_out:
	gpio_free(reset_gpio);
	return ret;
}

static int aw9523b_remove(struct i2c_client *client)
{
	struct device *dev = &client->dev;

	gpiochip_remove(&aw9523b_gpio_chip);
	gpio_free(reset_gpio);

	dev_info(dev, "aw9523b remove success\n");
	return 0;
}

static const struct i2c_device_id aw9523b_ids[] = {
	{ AW9523B_NAME, 0 },
	{},
};

static struct i2c_driver aw9523b_driver = {
	.driver = {
		.name = AW9523B_NAME,
	},
	.probe = aw9523b_probe,
	.remove = aw9523b_remove,
	.id_table = aw9523b_ids,
};

static int __init aw9523b_init(void)
{
	struct i2c_adapter *i2c_adapter;
	/* create i2c device for aw9523b */
	i2c_adapter = i2c_get_adapter(bus);
	aw9523b_client = i2c_new_device(i2c_adapter, &aw9523b_info);
	i2c_put_adapter(i2c_adapter);

	aw9523b_attrs = kobject_create_and_add("aw9523b_info", NULL);
	if(aw9523b_attrs)
	{
		if(sysfs_create_group(aw9523b_attrs, &aw9523b_group))
		{
			kobject_put(aw9523b_attrs);
			aw9523b_attrs = NULL;
		}
	}

	return i2c_add_driver(&aw9523b_driver);
}

static void __exit aw9523b_exit(void)
{
	if(aw9523b_attrs)
	{
		sysfs_remove_group(aw9523b_attrs, &aw9523b_group);
		kobject_put(aw9523b_attrs);
	}

	i2c_del_driver(&aw9523b_driver);
	if (aw9523b_client)
		i2c_unregister_device(aw9523b_client);
}
module_init(aw9523b_init);
module_exit(aw9523b_exit);

MODULE_DESCRIPTION("AW9523B Driver");
MODULE_AUTHOR("");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.0.0");
