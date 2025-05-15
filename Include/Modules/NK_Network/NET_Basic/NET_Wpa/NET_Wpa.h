#ifndef NK_V2_IPC_NET_WPA_H
#define NK_V2_IPC_NET_WPA_H

struct wpa_ctrl {
#ifdef CONFIG_CTRL_IFACE_UDP
	int s;
#ifdef CONFIG_CTRL_IFACE_UDP_IPV6
	struct sockaddr_in6 local;
	struct sockaddr_in6 dest;
#else /* CONFIG_CTRL_IFACE_UDP_IPV6 */
	struct sockaddr_in local;
	struct sockaddr_in dest;
#endif /* CONFIG_CTRL_IFACE_UDP_IPV6 */
	char *cookie;
	char *remote_ifname;
	char *remote_ip;
#endif /* CONFIG_CTRL_IFACE_UDP */
#ifdef CONFIG_CTRL_IFACE_UNIX
	int s;
	struct sockaddr_un local;
	struct sockaddr_un dest;
#endif /* CONFIG_CTRL_IFACE_UNIX */
#ifdef CONFIG_CTRL_IFACE_NAMED_PIPE
	HANDLE pipe;
#endif /* CONFIG_CTRL_IFACE_NAMED_PIPE */
};


void NET_WpaCtrlClose(struct wpa_ctrl *ctrl);
int NET_WpaCtrlDetach(struct wpa_ctrl *ctrl);
int NET_WpaCtrlRecv(struct wpa_ctrl *ctrl, char *reply, size_t *reply_len);
int NET_WpaCtrlPending(struct wpa_ctrl *ctrl);
int NET_WpaCtrlAttach(struct wpa_ctrl *ctrl);
struct wpa_ctrl * NET_WpaCtrlOpen(const char *ctrl_path);

int NET_Wpa_kill_wpa();
int NET_Wpa_run_wpa(char *wl_interface_name, char *ssid, char *passwd);


#endif //NK_V2_IPC_NET_WPA_H
