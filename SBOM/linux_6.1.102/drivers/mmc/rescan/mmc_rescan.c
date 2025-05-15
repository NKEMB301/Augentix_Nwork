#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
#include <linux/device.h>

#define DEVICE_NAME "mmc_rescan"
#define IOCTL_RESCAN _IOW('a', 1, int)

extern int agtx_sdio_rescan(int id_slot);
extern int agtx_sdio_set_power(int id_slot, int power_on);

static int dev_open(struct inode *inodep, struct file *filep)
{
	printk(KERN_INFO "mmc_rescan: Device opened\n");
	return 0;
}

static int dev_release(struct inode *inodep, struct file *filep)
{
	printk(KERN_INFO "mmc_rescan: Device closed\n");
	return 0;
}

static ssize_t dev_write(struct file *f, const char __user *str, size_t sz, loff_t *off)
{
	char cmd[64] = {};
	int size = sz > 64 ? 64 : sz;
	int slot = 0, sleep_ms = 0, ret = 0;

	copy_from_user(&cmd, str, size);
	char *opt = strchr(cmd, ' ');
	if (opt)
	{
		*opt++ = '\0';
		sscanf(opt, "%d%d", &slot, &sleep_ms);
	}

	if (strcasecmp(cmd, "reset") == 0 || strcasecmp(cmd, "rescan") == 0)
	{
		agtx_sdio_set_power(slot, 0);
		ret = agtx_sdio_set_power(slot, 1);
		printk("%smmc_rescan: ""sd%d %s %dms ret %d\n", ret == 0 ? KERN_INFO : KERN_ERR, slot, cmd, sleep_ms, ret);
	}
	else if (strcasecmp(cmd, "off") == 0)
	{
		ret = agtx_sdio_set_power(slot, 0);
		printk("%smmc_rescan: ""sd%d power%s ret %d\n", ret == 0 ? KERN_INFO : KERN_ERR, slot, cmd, ret);
	}
	else if (strcasecmp(cmd, "on") == 0)
	{
		ret = agtx_sdio_set_power(slot, 1);
		printk("%smmc_rescan: ""sd%d power%s ret %d\n", ret == 0 ? KERN_INFO : KERN_ERR, slot, cmd, ret);
	}
	//
	//	more functions to be fixed
	//

	return sz;

}

static long dev_ioctl(struct file *filep, unsigned int cmd, unsigned long arg)
{
	int slot_id;
	int result;

	switch (cmd)
	{
		case IOCTL_RESCAN:
			if (copy_from_user(&slot_id, (int *)arg, sizeof(int)))
			{
				return -EFAULT;
			}
			result = agtx_sdio_rescan(slot_id);
			return result;
		default:
			return -EINVAL;
	}
}

static struct file_operations fops = {
	.open = dev_open,
	.release = dev_release,
	.unlocked_ioctl = dev_ioctl,
	.write = dev_write,
};

static int major;
static struct class *cls;

static int __init mmc_rescan_init(void)
{
	major = register_chrdev(0, DEVICE_NAME, &fops);
	if (major < 0)
	{
		printk(KERN_ALERT "mmc_rescan failed to register a major number\n");
		return major;
	}
	cls = class_create(THIS_MODULE, DEVICE_NAME);
	device_create(cls, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
	printk(KERN_INFO "mmc_rescan: Module loaded\n");
	return 0;
}

static void __exit mmc_rescan_exit(void)
{
	device_destroy(cls, MKDEV(major, 0));
	class_unregister(cls);
	class_destroy(cls);
	unregister_chrdev(major, DEVICE_NAME);
	printk(KERN_INFO "mmc_rescan: Module unloaded\n");
}

module_init(mmc_rescan_init);
module_exit(mmc_rescan_exit);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Pierre.Hsieh");
MODULE_DESCRIPTION("Kernel module for testing mmc_rescan from user space");
