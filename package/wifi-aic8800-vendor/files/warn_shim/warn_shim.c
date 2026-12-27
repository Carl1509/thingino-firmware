/*
 * Provide warn_slowpath_null() for kernels built without CONFIG_BUG, as
 * required by the AIC8800 vendor network driver.
 */
#include <linux/kernel.h>
#include <linux/module.h>

void warn_slowpath_null(const char *file, int line)
{
	printk(KERN_WARNING "WARNING: at %s:%d\n", file, line);
}
EXPORT_SYMBOL(warn_slowpath_null);

MODULE_DESCRIPTION("warn_slowpath_null shim");
MODULE_LICENSE("GPL");
