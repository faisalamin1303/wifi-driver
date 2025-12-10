/*
 * wifi_scan.c - Simple NL80211 Scanner
 *
 * Compile with:
 *   gcc wifi_scan.c -o wifi_scan -I linux-src/include/uapi -lnl-3 -lnl-genl-3
 *
 * This version strictly uses the local kernel source headers:
 *   linux-src/include/uapi/linux/nl80211.h
 */

#include <stdio.h>
#include <errno.h>
#include <netlink/netlink.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <linux/nl80211.h>

static int callback_scan(struct nl_msg *msg, void *arg) {
    struct nlattr *tb[NL80211_ATTR_MAX + 1];
    struct genlmsghdr *gnlh = nlmsg_data(nlmsg_hdr(msg));
    struct nlattr *bss[NL80211_BSS_MAX + 1];
    
    nla_parse(tb, NL80211_ATTR_MAX, genlmsg_attrdata(gnlh, 0),
              genlmsg_attrlen(gnlh, 0), NULL);

    if (!tb[NL80211_ATTR_BSS]) {
        // printf("No BSS info found in this message.\n"); 
        return NL_SKIP;
    }

    if (nla_parse_nested(bss, NL80211_BSS_MAX, tb[NL80211_ATTR_BSS], NULL)) {
        printf("Failed to parse BSS nested attributes.\n");
        return NL_SKIP;
    }

    if (bss[NL80211_BSS_BSSID]) {
        char buf[20];
        unsigned char *mac = nla_data(bss[NL80211_BSS_BSSID]);
        sprintf(buf, "%02x:%02x:%02x:%02x:%02x:%02x",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        printf("Found Network BSSID: %s", buf);
        
        if (bss[NL80211_BSS_SIGNAL_MBM]) {
             // signal is in mBm (1/100 dBm). e.g. -5000 = -50.00 dBm
            int signal_mbm = (int)nla_get_u32(bss[NL80211_BSS_SIGNAL_MBM]);
            printf(" Signal: %d.%02d dBm", signal_mbm / 100, (signal_mbm % 100));
        }
        
        if (bss[NL80211_BSS_INFORMATION_ELEMENTS]) {
            // Here you could parse SSID from IEs
            // Note: SSID is inside the IEs, not a direct attribute of BSS in recent kernels usually, 
            // though sometimes NL80211_BSS_STATUS triggers it.
            // For simplicity we just print that we found it.
        }
        printf("\n");
        
    }

    return NL_SKIP;
}

static int callback_if_info(struct nl_msg *msg, void *arg) {
    struct genlmsghdr *gnlh = nlmsg_data(nlmsg_hdr(msg));
    struct nlattr *tb[NL80211_ATTR_MAX + 1];

    nla_parse(tb, NL80211_ATTR_MAX, genlmsg_attrdata(gnlh, 0),
              genlmsg_attrlen(gnlh, 0), NULL);

    if (tb[NL80211_ATTR_IFNAME] && tb[NL80211_ATTR_IFINDEX]) {
        char *ifname = nla_get_string(tb[NL80211_ATTR_IFNAME]);
        int ifidx = nla_get_u32(tb[NL80211_ATTR_IFINDEX]);
        
        printf("Found Interface: %s (Index: %d)\n", ifname, ifidx);
        
        // Store the first interface index we find into our argument
        int *main_if_index = (int *)arg;
        if (*main_if_index == 0) {
            *main_if_index = ifidx;
        }
    }
    return NL_SKIP;
}

int main(int argc, char **argv) {
    struct nl_sock *sk = nl_socket_alloc();
    if (!sk) {
        fprintf(stderr, "Failed to allocate socket.\n");
        return -1;
    }

    genl_connect(sk);
    int family_id = genl_ctrl_resolve(sk, "nl80211");
    if (family_id < 0) {
        fprintf(stderr, "nl80211 not found.\n");
        nl_socket_free(sk);
        return -1;
    }

    // 1. Enumerate All Interfaces
    // We switch from searching for "wlan0" to DUMPing all interfaces.
    // This allows us to see what really exists (wlan1, wlan2, etc.)
    int if_index = 0;
    struct nl_msg *msg_idx = nlmsg_alloc();
    genlmsg_put(msg_idx, NL_AUTO_PORT, NL_AUTO_SEQ, family_id, 0, NLM_F_DUMP, NL80211_CMD_GET_INTERFACE, 0);
    
    nl_send_auto(sk, msg_idx);
    nl_socket_modify_cb(sk, NL_CB_VALID, NL_CB_CUSTOM, callback_if_info, &if_index);
    nl_recvmsgs_default(sk);
    nlmsg_free(msg_idx);

    if (if_index == 0) {
        fprintf(stderr, "No wireless interfaces found. Check mac80211_hwsim or physical wifi.\n");
        nl_socket_free(sk);
        return -1;
    }
    printf("Using interface index: %d for scanning.\n", if_index);

    // 2. Dump Scan Results
    struct nl_msg *msg = nlmsg_alloc();
    // Using NL80211_CMD_GET_SCAN to retrieve cached results
    genlmsg_put(msg, NL_AUTO_PORT, NL_AUTO_SEQ, family_id, 0, NLM_F_DUMP, NL80211_CMD_GET_SCAN, 0);
    nla_put_u32(msg, NL80211_ATTR_IFINDEX, if_index); 

    nl_send_auto(sk, msg);
    nl_socket_modify_cb(sk, NL_CB_VALID, NL_CB_CUSTOM, callback_scan, NULL);
    nl_recvmsgs_default(sk);

    nlmsg_free(msg);
    nl_socket_free(sk);
    return 0;
}
