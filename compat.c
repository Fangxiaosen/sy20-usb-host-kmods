/*
 * SY20 vendor-kernel compatibility shim.
 *
 * The Balong vendor kernel (5.10.210+) was built with several subsystems
 * trimmed, so it does NOT export a handful of symbols that mainline 5.10
 * drivers reference. Loading our out-of-tree USB host modules fails with
 * "Unknown symbol ... (err -2)". This module exports safe no-op / NULL
 * implementations of exactly those symbols, and is loaded first.
 *
 * All implementations are deliberately dependency-free: no kernel calls at
 * all, so compat.ko itself has no undefined symbols beyond module glue.
 */
#include <linux/module.h>

struct device_node;
struct device;
struct reset_control;

/* drivers/usb/core/of.c releases a device_node reference. The vendor kernel
 * keeps DT nodes for the whole uptime, so a no-op only leaks a refcount. */
void of_node_put(struct device_node *node) { }
EXPORT_SYMBOL(of_node_put);

/* dwc3 host: no reset controller / pinctrl states on this SoC.
 * Returning NULL makes the reset framework treat it as "absent". */
struct reset_control *devm_reset_control_array_get(struct device *dev, bool shared)
{
	return NULL;
}
EXPORT_SYMBOL(devm_reset_control_array_get);

int reset_control_assert(struct reset_control *rstc) { return 0; }
EXPORT_SYMBOL(reset_control_assert);

int reset_control_deassert(struct reset_control *rstc) { return 0; }
EXPORT_SYMBOL(reset_control_deassert);

int pinctrl_pm_select_default_state(struct device *dev) { return 0; }
EXPORT_SYMBOL(pinctrl_pm_select_default_state);

int pinctrl_pm_select_sleep_state(struct device *dev) { return 0; }
EXPORT_SYMBOL(pinctrl_pm_select_sleep_state);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SY20 vendor kernel missing-symbol compatibility shim");
