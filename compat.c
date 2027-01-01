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

/* Memory-management / DMI symbols trimmed from the vendor kernel.
 * Implemented by calling the generic (exported) counterparts; node id is
 * irrelevant on this single-cluster nosmp SoC. No kernel headers are
 * included here on purpose: only <linux/module.h>, so that Kconfig-dependent
 * macros (kmalloc_node, alloc_pages, ...) cannot collide with our definitions.
 */
typedef unsigned long c_size_t;
typedef unsigned int c_gfp_t;

extern void *__kmalloc(c_size_t size, c_gfp_t flags);
extern void *kmem_cache_alloc(void *cachep, c_gfp_t flags);

void *__kmalloc_node(c_size_t size, c_gfp_t flags, int node)
{
	return __kmalloc(size, flags);
}
EXPORT_SYMBOL(__kmalloc_node);

void *kmem_cache_alloc_node(void *cachep, c_gfp_t flags, int node)
{
	return kmem_cache_alloc(cachep, flags);
}
EXPORT_SYMBOL(kmem_cache_alloc_node);

const char *dmi_get_system_info(int field) { return 0; }
EXPORT_SYMBOL(dmi_get_system_info);

/* xhci-plat uses soc_device_match() for SoC quirks; no match on this SoC. */
const void *soc_device_match(const void *matches) { return 0; }
EXPORT_SYMBOL(soc_device_match);

/* r8152 needs NUMA-flavoured page allocation. Route to the generic
 * page allocator with NUMA_NO_NODE (-1) and no nodemask. Use the real
 * kernel types here: <linux/module.h> already pulled in <linux/gfp.h>,
 * so matching the in-tree prototypes avoids conflicting-types errors. */
extern struct page *__alloc_pages_nodemask(gfp_t gfp_mask, unsigned int order,
					   int preferred_nid, nodemask_t *nodemask);

struct page *alloc_pages_current(gfp_t gfp_mask, unsigned int order)
{
	return __alloc_pages_nodemask(gfp_mask, order, -1, NULL);
}
EXPORT_SYMBOL(alloc_pages_current);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SY20 vendor kernel missing-symbol compatibility shim");
