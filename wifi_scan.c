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
        printf("No BSS info found.\n");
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
            int signal_mbm = nla_get_u32(bss[NL80211_BSS_SIGNAL_MBM]);
            printf(" Signal: %d.%02d dBm", signal_mbm / 100, (signal_mbm % 100));
        }
        printf("\n");
        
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

    // 1. Trigger Scan (Simplification: Assuming interface index 3 for 'wlan0' - normally find this dynamically)
    // Note: To properly run this, you need to pass the proper IFINDEX via command line.
    // For this example, we assume the user will just compile and run to test header compatibility.
    
    // 2. Dump Scan Results
    struct nl_msg *msg = nlmsg_alloc();
    // Using NL80211_CMD_GET_SCAN to retrieve cached results
    genlmsg_put(msg, NL_AUTO_PORT, NL_AUTO_SEQ, family_id, 0, NLM_F_DUMP, NL80211_CMD_GET_SCAN, 0);
    // Hardcoded IFINDEX just for compiling demonstration - replace with real look up
    nla_put_u32(msg, NL80211_ATTR_IFINDEX, 3); 

    nl_send_auto(sk, msg);
    nl_socket_modify_cb(sk, NL_CB_VALID, NL_CB_CUSTOM, callback_scan, NULL);
    nl_recvmsgs_default(sk);

    nlmsg_free(msg);
    nl_socket_free(sk);
    return 0;
}

