/*
 * simple_mac80211_fixed.c - Working skeleton for a mac80211 driver
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/etherdevice.h>
#include <net/mac80211.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antigravity");
MODULE_DESCRIPTION("Simple mac80211 Stub Driver - Fixed");

static int simple_start(struct ieee80211_hw *hw)
{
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

static int simple_config(struct ieee80211_hw *hw, u32 changed)
{
    printk(KERN_INFO "simple_mac80211: Config changed\n");
    return 0;
}

static void simple_tx(struct ieee80211_hw *hw,
                     struct ieee80211_tx_control *control,
                     struct sk_buff *skb)
{
    printk(KERN_INFO "simple_mac80211: TX packet\n");
    ieee80211_free_txskb(hw, skb);
}

static struct ieee80211_ops simple_ops = {
    .tx = simple_tx,
    .start = simple_start,
    .stop = simple_stop,
    .add_interface = simple_add_interface,
    .remove_interface = simple_remove_interface,
    .config = simple_config,
};

static struct ieee80211_hw *my_hw;

static int __init simple_init(void)
{
    int ret;
    
    printk(KERN_INFO "simple_mac80211: Initializing module\n");
    
    my_hw = ieee80211_alloc_hw(0, &simple_ops);
    if (!my_hw) {
        printk(KERN_ERR "simple_mac80211: Failed to allocate hw\n");
        return -ENOMEM;
    }

    SET_IEEE80211_DEV(my_hw, NULL);
    
    my_hw->wiphy->interface_modes = BIT(NL80211_IFTYPE_STATION);
    my_hw->wiphy->bands[NL80211_BAND_2GHZ] = NULL;
    my_hw->queues = 1;
    
    ret = ieee80211_register_hw(my_hw);
    if (ret) {
        printk(KERN_ERR "simple_mac80211: Failed to register hw: %d\n", ret);
        ieee80211_free_hw(my_hw);
        return ret;
    }

    printk(KERN_INFO "simple_mac80211: Successfully registered!\n");
    return 0;
}

static void __exit simple_exit(void)
{
    if (my_hw) {
        ieee80211_unregister_hw(my_hw);
        ieee80211_free_hw(my_hw);
    }
    printk(KERN_INFO "simple_mac80211: Exiting module\n");
}

module_init(simple_init);
module_exit(simple_exit);
