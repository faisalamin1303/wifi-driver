/*
 * simple_mac80211.c - Minimal working mac80211 driver
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/etherdevice.h>
#include <linux/platform_device.h>
#include <net/mac80211.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antigravity");
MODULE_DESCRIPTION("Simple mac80211 Stub Driver");

static struct platform_device *pdev;
static struct ieee80211_hw *my_hw;

// Define supported channels for 2.4GHz
static struct ieee80211_channel simple_channels_2ghz[] = {
    { .band = NL80211_BAND_2GHZ, .center_freq = 2412, .hw_value = 1, },
};

// Define supported rates for 2.4GHz
static struct ieee80211_rate simple_rates[] = {
    { .bitrate = 10 },
    { .bitrate = 20 },
    { .bitrate = 55 },
    { .bitrate = 110 },
};

// Band definition
static struct ieee80211_supported_band simple_band_2ghz = {
    .channels = simple_channels_2ghz,
    .n_channels = ARRAY_SIZE(simple_channels_2ghz),
    .bitrates = simple_rates,
    .n_bitrates = ARRAY_SIZE(simple_rates),
};

static int simple_start(struct ieee80211_hw *hw) {
    printk(KERN_INFO "simple_mac80211: Starting hardware\n");
    return 0;
}

static void simple_stop(struct ieee80211_hw *hw)
{
    printk(KERN_INFO "simple_mac80211: Stopping hardware\n");
}

static int simple_add_interface(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
    printk(KERN_INFO "simple_mac80211: Interface added\n");
    return 0;
}

static void simple_remove_interface(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
    printk(KERN_INFO "simple_mac80211: Interface removed\n");
}

static void simple_tx(struct ieee80211_hw *hw,
                     struct ieee80211_tx_control *control,
                     struct sk_buff *skb)
{
    printk(KERN_INFO "simple_mac80211: TX packet\n");
    ieee80211_free_txskb(hw, skb);
}

static int simple_config(struct ieee80211_hw *hw, u32 changed)
{
    printk(KERN_INFO "simple_mac80211: Config changed\n");
    return 0;
}

static struct ieee80211_ops simple_ops = {
    .tx = simple_tx,
    .start = simple_start,
    .stop = simple_stop,
    .add_interface = simple_add_interface,
    .remove_interface = simple_remove_interface,
    .config = simple_config,
};

static int __init simple_init(void)
{
    int ret;
    
    printk(KERN_INFO "simple_mac80211: Initializing module\n");
    
    // Create a dummy platform device
    pdev = platform_device_register_simple("simple_wifi", -1, NULL, 0);
    if (IS_ERR(pdev)) {
        printk(KERN_ERR "simple_mac80211: Failed to register platform device\n");
        return PTR_ERR(pdev);
    }
    
    // Allocate hardware structure
    my_hw = ieee80211_alloc_hw(0, &simple_ops);
    if (!my_hw) {
        printk(KERN_ERR "simple_mac80211: Failed to alloc hw\n");
        platform_device_unregister(pdev);
        return -ENOMEM;
    }

    // Set the device
    SET_IEEE80211_DEV(my_hw, &pdev->dev);
    
    // Set a MAC address
    eth_zero_addr(my_hw->wiphy->perm_addr);
    my_hw->wiphy->perm_addr[0] = 0x02; // Locally administered
    my_hw->wiphy->perm_addr[5] = 0x01;
    
    // Initialize capabilities
    my_hw->wiphy->interface_modes = BIT(NL80211_IFTYPE_STATION);
    my_hw->wiphy->bands[NL80211_BAND_2GHZ] = &simple_band_2ghz;
    my_hw->queues = 1;
    
    // Register with mac80211
    ret = ieee80211_register_hw(my_hw);
    if (ret) {
        printk(KERN_ERR "simple_mac80211: Failed to register hw: %d\n", ret);
        ieee80211_free_hw(my_hw);
        platform_device_unregister(pdev);
        return ret;
    }

    printk(KERN_INFO "simple_mac80211: Successfully registered! Device: %s\n", 
           wiphy_name(my_hw->wiphy));
    return 0;
}

static void __exit simple_exit(void)
{
    if (my_hw) {
        ieee80211_unregister_hw(my_hw);
        ieee80211_free_hw(my_hw);
    }
    if (pdev)
        platform_device_unregister(pdev);
    
    printk(KERN_INFO "simple_mac80211: Exiting module\n");
}

module_init(simple_init);
module_exit(simple_exit);
