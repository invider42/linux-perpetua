/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __PHY_QCOM_QMP_H
#define __PHY_QCOM_QMP_H

#include <linux/errno.h>
#include <linux/kconfig.h>

struct phy;

/*
 * Serialize external USB3/DP lane changes with the USB controller. prepare()
 * must leave the controller's PIPE interface awake until complete() is called.
 * Both callbacks may sleep. A failed prepare() must undo its own changes;
 * complete() is called exactly once for each successful prepare().
 */
struct qcom_qmp_usb_reconfig_ops {
	int (*prepare)(void *data);
	void (*complete)(void *data);
};

#if IS_REACHABLE(CONFIG_PHY_QCOM_QMP_COMBO)
int qcom_qmp_usb_reconfig_register(struct phy *phy,
		const struct qcom_qmp_usb_reconfig_ops *ops, void *data);
void qcom_qmp_usb_reconfig_unregister(struct phy *phy, void *data);
#else
static inline int qcom_qmp_usb_reconfig_register(struct phy *phy,
		const struct qcom_qmp_usb_reconfig_ops *ops, void *data)
{
	return -EOPNOTSUPP;
}

static inline void qcom_qmp_usb_reconfig_unregister(struct phy *phy, void *data)
{
}
#endif
#endif
