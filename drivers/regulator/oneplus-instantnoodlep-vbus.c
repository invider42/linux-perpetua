// SPDX-License-Identifier: GPL-2.0-only
/* OnePlus 8 Pro external USB VBUS power sequence. */
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/of_regulator.h>

struct instantnoodlep_vbus {
	struct gpio_desc *wireless;
	struct gpio_desc *boost;
	struct gpio_desc *output;
};

static int instantnoodlep_vbus_off(struct instantnoodlep_vbus *vbus)
{
	int ret, err;

	ret = gpiod_set_value_cansleep(vbus->output, 0);
	err = gpiod_set_value_cansleep(vbus->boost, 0);
	if (!ret)
		ret = err;
	msleep(20);
	err = gpiod_set_value_cansleep(vbus->wireless, 0);
	return ret ? ret : err;
}

static int instantnoodlep_vbus_enable(struct regulator_dev *rdev)
{
	struct instantnoodlep_vbus *vbus = rdev_get_drvdata(rdev);
	int ret;

	/* Follow the vendor USB PD policy, including its inter-stage delays. */
	ret = gpiod_set_value_cansleep(vbus->wireless, 1);
	if (ret)
		goto fail;
	msleep(20);
	ret = gpiod_set_value_cansleep(vbus->boost, 1);
	if (ret)
		goto fail;
	msleep(100);
	ret = gpiod_set_value_cansleep(vbus->output, 1);
	if (ret)
		goto fail;
	return 0;

fail:
	instantnoodlep_vbus_off(vbus);
	return ret;
}

static int instantnoodlep_vbus_disable(struct regulator_dev *rdev)
{
	return instantnoodlep_vbus_off(rdev_get_drvdata(rdev));
}

static int instantnoodlep_vbus_is_enabled(struct regulator_dev *rdev)
{
	struct instantnoodlep_vbus *vbus = rdev_get_drvdata(rdev);

	return gpiod_get_value_cansleep(vbus->output);
}

static const struct regulator_ops instantnoodlep_vbus_ops = {
	.enable = instantnoodlep_vbus_enable,
	.disable = instantnoodlep_vbus_disable,
	.is_enabled = instantnoodlep_vbus_is_enabled,
};

static const struct regulator_desc instantnoodlep_vbus_desc = {
	.name = "instantnoodlep-vbus",
	.type = REGULATOR_VOLTAGE,
	.owner = THIS_MODULE,
	.ops = &instantnoodlep_vbus_ops,
	.n_voltages = 1,
	.fixed_uV = 5000000,
};

static void instantnoodlep_vbus_cleanup(void *data)
{
	instantnoodlep_vbus_off(data);
}

static int instantnoodlep_vbus_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct regulator_config config = {};
	struct instantnoodlep_vbus *vbus;
	struct regulator_dev *rdev;
	int ret;

	vbus = devm_kzalloc(dev, sizeof(*vbus), GFP_KERNEL);
	if (!vbus)
		return -ENOMEM;

	/* Disconnect the port before configuring the upstream controls. */
	vbus->output = devm_gpiod_get(dev, "output-enable", GPIOD_OUT_LOW);
	if (IS_ERR(vbus->output))
		return dev_err_probe(dev, PTR_ERR(vbus->output), "output GPIO\n");
	vbus->boost = devm_gpiod_get(dev, "boost-enable", GPIOD_OUT_LOW);
	if (IS_ERR(vbus->boost))
		return dev_err_probe(dev, PTR_ERR(vbus->boost), "boost GPIO\n");
	vbus->wireless = devm_gpiod_get(dev, "wireless-mode", GPIOD_OUT_LOW);
	if (IS_ERR(vbus->wireless))
		return dev_err_probe(dev, PTR_ERR(vbus->wireless), "wireless GPIO\n");

	ret = devm_add_action_or_reset(dev, instantnoodlep_vbus_cleanup, vbus);
	if (ret)
		return ret;
	platform_set_drvdata(pdev, vbus);
	config.dev = dev;
	config.of_node = dev->of_node;
	config.driver_data = vbus;
	config.init_data = of_get_regulator_init_data(dev, dev->of_node,
						      &instantnoodlep_vbus_desc);
	if (!config.init_data)
		return -ENOMEM;
	rdev = devm_regulator_register(dev, &instantnoodlep_vbus_desc, &config);
	return PTR_ERR_OR_ZERO(rdev);
}

static void instantnoodlep_vbus_shutdown(struct platform_device *pdev)
{
	instantnoodlep_vbus_off(platform_get_drvdata(pdev));
}

static const struct of_device_id instantnoodlep_vbus_of_match[] = {
	{ .compatible = "oneplus,instantnoodlep-vbus" },
	{}
};
MODULE_DEVICE_TABLE(of, instantnoodlep_vbus_of_match);

static struct platform_driver instantnoodlep_vbus_driver = {
	.probe = instantnoodlep_vbus_probe,
	.shutdown = instantnoodlep_vbus_shutdown,
	.driver = {
		.name = "instantnoodlep-vbus",
		.of_match_table = instantnoodlep_vbus_of_match,
	},
};
module_platform_driver(instantnoodlep_vbus_driver);

MODULE_DESCRIPTION("OnePlus 8 Pro external USB VBUS power sequence");
MODULE_LICENSE("GPL");
