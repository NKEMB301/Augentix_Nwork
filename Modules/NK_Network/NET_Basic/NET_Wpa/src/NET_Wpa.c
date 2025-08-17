#include <stdbool.h>
#include <NK_Export.h>
#include "wpa/wpa_ctrl.h"

// run wpa   kill wpa    check wpa    send cmd to wpa

#define kNET_WLAN_WPA_SUPPLICANT_NAME "wpa_supplicant"
#define kNET_WLAN_WPA_UNIX_SOCKET "/tmp/wpa_skt"
#define TEMP_MAX_LEN 256 

/*
static int net_wpa_send_cmd_to_wpa(char *wl_interface_name,
                                   const char *send_cmd,
                                   char *res_buf, size_t res_buf_sz, ssize_t open_timeout_ms)
{
    int ret = 0;
    struct wpa_ctrl *h_wpa_ctrl = NULL;
    char *path_to_ctrl_socket;

    path_to_ctrl_socket = kNET_WLAN_WPA_UNIX_SOCKET;

    if (NULL == wl_interface_name) {
        NK_ERROR("interface name can't be NULL!");
        return -1;
    }

    char socket_path[128] = {0};
    snprintf(socket_path, sizeof(socket_path),
             "%s/%s",
             path_to_ctrl_socket, wl_interface_name);

    do {
        h_wpa_ctrl = wpa_ctrl_open(socket_path);
        if (NULL == h_wpa_ctrl) {
            if (open_timeout_ms <= 0) {
                NK_ERROR("wpa_ctrl_open failed! path: %s", socket_path);
                goto FAIL_RETURN;
            } else {
                usleep(1000000);
                open_timeout_ms -= 1000;
            }
        } else {
            break;
        }
    } while(1);


    size_t tmp_buf_len = res_buf_sz;

    ret = wpa_ctrl_request(h_wpa_ctrl,
                           send_cmd, strnlen(send_cmd, TEMP_MAX_LEN),
                           res_buf, &tmp_buf_len,
                           NULL);
    if (0 == ret) {
        tmp_buf_len = (tmp_buf_len + 1 > res_buf_sz) ?
                      (res_buf_sz - 1) : tmp_buf_len;
        res_buf[tmp_buf_len] = 0;
        NK_INFO("res of %s: %s, last 3 char: %d %d %d, rep len: %zu",
                send_cmd, res_buf,
                res_buf[tmp_buf_len-1], res_buf[tmp_buf_len], res_buf[tmp_buf_len+1],
                tmp_buf_len);
        ret = 0;
    } else if (-2 == ret) {
        NK_ERROR("wpa_ctrl_request timeout");
        ret = -1;
    } else {
        NK_ERROR("wpa_ctrl_request failed! ret: %d", ret);
        ret = -1;
    }



FUNC_RETURN:

    if (NULL != h_wpa_ctrl) {
        wpa_ctrl_close(h_wpa_ctrl);
    }

    return ret;

FAIL_RETURN:

    ret = -1;
    goto FUNC_RETURN;
}
*/

static int net_wpa_send_cmd_to_wpa(char *wl_interface_name,
                                   const char *send_cmd,
                                   char *res_buf, size_t res_buf_sz,
                                   ssize_t open_timeout_ms) {
    struct wpa_ctrl *h_wpa_ctrl = NULL;
    const char *path_to_ctrl_socket = kNET_WLAN_WPA_UNIX_SOCKET;
    int ret = -1;  // Initialize ret to error by default

    if (wl_interface_name == NULL) {
        NK_ERROR("interface name can't be NULL!");
        return -1;
    }

    char socket_path[128] = {0};
    snprintf(socket_path, sizeof(socket_path), "%s/%s", path_to_ctrl_socket, wl_interface_name);

    // Try to open WPA control socket with optional timeout
    do {
        h_wpa_ctrl = wpa_ctrl_open(socket_path);
        if (h_wpa_ctrl != NULL) {
            break;
        }
        if (open_timeout_ms <= 0) {
            NK_ERROR("wpa_ctrl_open failed! path: %s", socket_path);
            goto FAIL_RETURN;
        }
        usleep(1000000);  // sleep 1 sec
        open_timeout_ms -= 1000;
    } while (1);

    // Send command
    size_t tmp_buf_len = res_buf_sz;
    ret = wpa_ctrl_request(h_wpa_ctrl, send_cmd, strnlen(send_cmd, TEMP_MAX_LEN),
                           res_buf, &tmp_buf_len, NULL);

    if (ret == 0) {
        // Ensure null-termination
        if (tmp_buf_len >= res_buf_sz) {
            tmp_buf_len = res_buf_sz - 1;
        }
        res_buf[tmp_buf_len] = '\0';

        int prev = (tmp_buf_len > 0) ? res_buf[tmp_buf_len - 1] : -1;
        int curr = res_buf[tmp_buf_len];
        int next = (tmp_buf_len + 1 < res_buf_sz) ? res_buf[tmp_buf_len + 1] : -1;

        NK_INFO("res of %s: %s, last 3 char: %d %d %d, rep len: %zu",
                send_cmd, res_buf, prev, curr, next, tmp_buf_len);
        ret = 0;
    } else if (ret == -2) {
        NK_ERROR("wpa_ctrl_request timeout");
        ret = -1;
    } else {
        NK_ERROR("wpa_ctrl_request failed! ret: %d", ret);
        ret = -1;
    }

FAIL_RETURN:
    if (h_wpa_ctrl != NULL) {
        wpa_ctrl_close(h_wpa_ctrl);
    }

    return ret;
}


static int wpa_cmd_ping(char *wl_interface_name)
{
    char res_buf[64];
    size_t res_buf_sz = sizeof(res_buf);

    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, "PING", res_buf, res_buf_sz, 3000)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        return -1;
    }

    return 0;
}

static int wpa_cmd_scan(char *wl_interface_name)
{
    char res_buf[64];
    size_t res_buf_sz = sizeof(res_buf);

    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, "SCAN", res_buf, res_buf_sz, 0)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        return -1;
    }

    return 0;
}

static int wpa_cmd_scan_results(char *wl_interface_name)
{
    int ret = -1;
    char *res_buf = NULL;
    size_t res_buf_sz = 2048;


    res_buf = malloc(res_buf_sz);
    if (NULL == res_buf) {
        NK_ERROR("malloc failed");
        goto FAIL_RETURN;
    }

    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name,
                                     "SCAN_RESULTS",
                                     res_buf, res_buf_sz,
                                     0)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        goto FAIL_RETURN;
    }


    ret = 0;


FUNC_RETURN:

    if (NULL != res_buf) {
        free(res_buf);
    }

    return ret;

FAIL_RETURN:

    ret = -1;
    goto FUNC_RETURN;
}

static int wpa_cmd_add_network(char *wl_interface_name)
{
    char res_buf[64];
    size_t res_buf_sz = sizeof(res_buf);

    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, "ADD_NETWORK", res_buf, res_buf_sz, 0)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        return -1;
    }

    return 0;
}

static int wpa_cmd_list_networks(char *wl_interface_name)
{
    char res_buf[256];
    size_t res_buf_sz = sizeof(res_buf);

    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, "LIST_NETWORKS", res_buf, res_buf_sz, 0)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        return -1;
    }

    return 0;
}

static int wpa_cmd_set_network(char *wl_interface_name, int network_id, char *ssid, char *passwd)
{
    char res_buf[64];
    size_t res_buf_sz = sizeof(res_buf);
    char wpa_cmd_buf[64];
    size_t wpa_cmd_buf_sz = sizeof(wpa_cmd_buf);

    snprintf(wpa_cmd_buf, wpa_cmd_buf_sz, "SET_NETWORK %d ssid \"%s\"", network_id, ssid);
    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, wpa_cmd_buf, res_buf, res_buf_sz, 0)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        return -1;
    }

    snprintf(wpa_cmd_buf, wpa_cmd_buf_sz, "SET_NETWORK %d psk \"%s\"", network_id, passwd);
    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, wpa_cmd_buf, res_buf, res_buf_sz, 0)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        return -1;
    }

    return 0;
}

static int wpa_cmd_select_network(char *wl_interface_name, int network_id)
{
    char res_buf[64];
    size_t res_buf_sz = sizeof(res_buf);
    char wpa_cmd_buf[64];
    size_t wpa_cmd_buf_sz = sizeof(wpa_cmd_buf);


    snprintf(wpa_cmd_buf, wpa_cmd_buf_sz, "SELECT_NETWORK %d", network_id);
    if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, wpa_cmd_buf, res_buf, res_buf_sz, 0)) {
        NK_ERROR("net_wpa_send_cmd_to_wpa failed");
        return -1;
    }

    return 0;
}

static int wpa_cmd_status_wait_ok(char *wl_interface_name, ssize_t timeout_ms)
{
    char res_buf[512];
    size_t res_buf_sz = sizeof(res_buf);
    char wpa_cmd_buf[64];
    size_t wpa_cmd_buf_sz = sizeof(wpa_cmd_buf);

    const char *wpa_state_str = "wpa_state=";
    size_t wpa_state_str_len = strnlen(wpa_state_str, TEMP_MAX_LEN);

    const char *completed_str = "COMPLETED";
    size_t completed_str_len = strnlen(completed_str, TEMP_MAX_LEN);

    char *wpa_state_in_res = NULL;


    snprintf(wpa_cmd_buf, wpa_cmd_buf_sz, "STATUS");

    do {
        if (0 != net_wpa_send_cmd_to_wpa(wl_interface_name, wpa_cmd_buf, res_buf, res_buf_sz, 0)) {
            NK_ERROR("net_wpa_send_cmd_to_wpa failed");
            return -1;
        } else {
            wpa_state_in_res = strcasestr(res_buf, wpa_state_str);
            if (NULL == wpa_state_in_res) {
                NK_ERROR("failed to find %s in %s", wpa_state_str, res_buf);
                return -1;
            } else {
                if (0 != strncasecmp(wpa_state_in_res + wpa_state_str_len,
                                     completed_str, completed_str_len)) {

                    if (timeout_ms <= 0) {
                        NK_DEBUG("wait timeout");
                        return -1;
                    } else {
                        usleep(1000000);
                        timeout_ms -= 1000;
                    }
                } else {
                    return 0;
                }
            }
        }
    } while (1);
}

void NET_WpaCtrlClose(struct wpa_ctrl *ctrl)
{
	return wpa_ctrl_close(ctrl);
}


int NET_WpaCtrlDetach(struct wpa_ctrl *ctrl)
{
	return wpa_ctrl_detach(ctrl);
}

int NET_WpaCtrlRecv(struct wpa_ctrl *ctrl, char *reply, size_t *reply_len)
{
	return wpa_ctrl_recv(ctrl, reply, reply_len);
}

int NET_WpaCtrlPending(struct wpa_ctrl *ctrl)
{
	return wpa_ctrl_pending(ctrl);
}

int NET_WpaCtrlAttach(struct wpa_ctrl *ctrl)
{
	return wpa_ctrl_attach(ctrl);
}

struct wpa_ctrl * NET_WpaCtrlOpen(const char *ctrl_path)
{
	return wpa_ctrl_open(ctrl_path);
}

int NET_Wpa_kill_wpa()
{
    int ret;
    char cmd[64];

    snprintf(cmd, sizeof(cmd), "killall "kNET_WLAN_WPA_SUPPLICANT_NAME);

    ret = system(cmd);
    if (0 == ret) {
        return 0;
    } else {
        return -1;
    }
}

int NET_Wpa_run_wpa(char *wl_interface_name, char *ssid, char *passwd)
{
    int ret = -1;
    char cmd[64];

    if (NULL == wl_interface_name) {
        NK_ERROR("wl_interface_name can't be NULL");
        return -1;
    }

    if (NULL == ssid) {
        NK_ERROR("ssid can't be NULL");
        return -1;
    }

    if (NULL == passwd) {
        NK_ERROR("passwd can't be NULL");
        return -1;
    }

    snprintf(cmd, sizeof(cmd), "wpa_supplicant -B -Dwext -i%s -C%s &", wl_interface_name, kNET_WLAN_WPA_UNIX_SOCKET);
    APIS_SysTool_Exec(cmd);


    //    char *send_cmd = "PING";
//    char *send_cmd = "SCAN";
//    char *send_cmd = "SCAN_RESULTS";
//    char *send_cmd = "ADD_NETWORK";
//    char *send_cmd = "LIST_NETWORKS";
//    char *send_cmd = "SET_NETWORK 0 PSK \"AABBCCDD\"";
//    char *send_cmd = "SET_NETWORK 0 ssid \"ABBCCC\"";
//    char *send_cmd = "SET_NETWORK 0 psk \"AABBCCDD\"";
//    char *send_cmd = "SELECT_NETWORK 0";
//    char *send_cmd = "DISCONNECT";
//    char *send_cmd = "RECONNECT";
//    char *send_cmd = "HELP";
    sleep(3);


    if (0 != wpa_cmd_ping(wl_interface_name)) {
        NK_ERROR("wpa_cmd_ping failed");
        goto FAIL_RETURN;
    }

    if (0 != wpa_cmd_scan(wl_interface_name)) {
        NK_ERROR("wpa_cmd_scan failed");
        goto FAIL_RETURN;
    }

    if (0 != wpa_cmd_scan_results(wl_interface_name)) {
        NK_ERROR("wpa_cmd_scan_results failed");
        goto FAIL_RETURN;
    }

    if (0 != wpa_cmd_add_network(wl_interface_name)) {
        NK_ERROR("wpa_cmd_add_network failed");
        goto FAIL_RETURN;
    }

    if (0 != wpa_cmd_list_networks(wl_interface_name)) {
        NK_ERROR("wpa_cmd_list_networks failed");
        goto FAIL_RETURN;
    }

    if (0 != wpa_cmd_set_network(wl_interface_name, 0, ssid, passwd)) {
        NK_ERROR("wpa_cmd_list_networks failed");
        goto FAIL_RETURN;
    }

    if (0 != wpa_cmd_select_network(wl_interface_name, 0)) {
        NK_ERROR("wpa_cmd_select_network failed");
        goto FAIL_RETURN;
    }

    if (0 != wpa_cmd_status_wait_ok(wl_interface_name, 8000)) {
        NK_ERROR("wpa_cmd_status_wait_ok failed");
        goto FAIL_RETURN;
    }


    ret = 0;


FUNC_RETURN:

    return ret;

FAIL_RETURN:

    NET_Wpa_kill_wpa();
    ret = -1;
    goto FUNC_RETURN;
}

//bool NET_Wpa_check_wpa_running()
//{
//    if (APIS_SysTool_Find_Pid(kNET_WLAN_WPA_SUPPLICANT_NAME) < 0) {
//        return false;
//    } else {
//        return true;
//    }
//}
