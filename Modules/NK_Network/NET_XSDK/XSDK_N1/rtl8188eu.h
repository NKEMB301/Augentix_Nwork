
#include <n1_device.h>
#include <NkUtils/macro.h>
#include "ifconf.h"
#if defined(_WIN32)
#include <NkEmbedded/crossadapter.h>
#endif
#if !defined(N1_TEST_RTL8188EU_H_)
#define N1_TEST_RTL8188EU_H_
NK_CPP_EXTERN_BEGIN

////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////
// interface


/**
 *  ESSID 
 */
static NK_Boolean
CHECK_WIFI_CONNECTION(NK_PChar essid)
{
	NK_Char result[1024 * 4];
	NK_SSize result_len = 0;

	/**
	 * 
	 */
	result_len = SCRIPT2(result, sizeof(result), "pidof wpa_supplicant");
	if (result_len > 0)  {

		printf("%s\r\n", result);
		/**
		 *  ESSID
		 */
		result_len = SCRIPT2(result, sizeof(result), "cat /tmp/wpa_supplicant.conf | grep \"%s\"", essid);
		if (result_len > 0) {
			NK_Log()->info("Test: Hot Spot( ESSID = %s ) Already Connected.", essid);
			return NK_True;
		}
	}

	return NK_False;
}


static NK_N1Error
RTL8188EU_SCAN_WIFI_HOTSPOTS(NK_PChar if_name, NK_WiFiHotSpot *HotSpots, NK_Size *hotSpot_count)
{
	/**
	 *  RTL8188EUS 
	 */
	NK_SSize survey_info_size = 0;
	NK_Char survey_info[1024 * 8];
	NK_Int count = 0;

	/**
	 * 
	 */
	SCRIPT("iwlist %s scanning > /tmp/iwlist.log", if_name);
//	SCRIPT("cat /proc/net/rtl8188eu/%s/survey_info", if_name);

	/**
	 *  survey_info 
	 */
	survey_info_size = SCRIPT2(survey_info, sizeof(survey_info), "cat /proc/net/rtl8188eu/%s/survey_info", if_name);
	if (survey_info_size > 0) {
		survey_info[survey_info_size] = '\0';
	} else {
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}

	/**
	 *  survey_info 
	 */
	do {
		NK_Char each_info[1024];
		NK_PChar line_begin = NK_Nil;
		NK_PChar line_end = NK_Nil;

		line_begin = survey_info;
		while (NK_Nil != (line_end = strchr(line_begin, '\n'))) {

			/**
			 * 
			 * 
			 */
			if (!(count <= *hotSpot_count)) {
				break;
			}

			/**
			 * 
			 */
			strncpy(each_info, line_begin, line_end - line_begin);
			line_begin += strlen(each_info) + 1;

			if (NK_PREFIX_STRCMP(each_info, "index")) {
				/**
				 * 
				 */
				continue;
			} else {
				/**
				 * 
				 */
				NK_WiFiHotSpot *const HotSpot = &HotSpots[count];
				NK_Int index = 0, ch = 0, dbm = 0, sdbm = 0, noise = 0, age = 0;
				NK_Char bssid[32], flag[16], essid[128];

				NK_BZERO(HotSpot, sizeof(HotSpot[0]));
				NK_BZERO(bssid, sizeof(bssid));
				NK_BZERO(essid, sizeof(essid));
				if (9 == sscanf(each_info, "%d  %31s  %d  %d  %d  %d %d  %15s  %127s",
							&index, bssid, &ch, &dbm, &sdbm, &noise, &age, flag, essid)) {

					NK_STR_TRIM(bssid, HotSpot->bssid, sizeof(HotSpot->bssid));
					HotSpot->channel = ch;
					HotSpot->dBm = dbm;
					HotSpot->sdBm = sdbm;
					HotSpot->age = age;
					NK_STR_TRIM(essid, HotSpot->essid, sizeof(HotSpot->essid));

					++count;
				}
			}
		}
	} while (0);

	/**
	 * 
	 */
	*hotSpot_count = count;
	return NK_N1_ERR_NONE;
}

static NK_N1Error
RTL8188EU_CONNECT_WIFI_HOTSPOT(NK_PChar if_name, NK_N1LanSetup *LanSetup)
{
	NK_Char conf[1024 * 4];
	NK_SSize len = 0;
	FILE *fID = NK_Nil;
	NK_Char ipaddr[64], netmask[64], gateway[64], dns[64];

	/**
	 * \n
	 * 
	 */
	if (!CHECK_WIFI_CONNECTION(LanSetup->NetWiFi.ESSID.val)) {
		/**
		 * 
		 */
		len = snprintf(conf, sizeof(conf),
				"ctrl_interface=/tmp/wpa_supplicant\n"
				"update_config=1\n"
				"network={\n"
				"    ssid=\"%s\"\n"
				"    psk=\"%s\"\n"
				"    scan_ssid=1\n"
				"}\n",
				LanSetup->NetWiFi.ESSID.val, LanSetup->NetWiFi.PSK.val);

		fID = fopen("/tmp/wpa_supplicant.conf", "wb");
		if (!fID) {
			return NK_N1_ERR_DEVICE_NOT_SUPPORT;
		}
		fwrite(conf, 1, len, fID);
		fclose(fID);

		SCRIPT("kill -9 `pidof wpa_supplicant` > /dev/null");
		SCRIPT("ifconfig %s down", if_name);
		usleep(200000);
		SCRIPT("ifconfig wlan0 up");
		usleep(200000);
		SCRIPT("wpa_supplicant -Dwext -i %s -c /tmp/wpa_supplicant.conf -B", if_name);

		NK_Log()->info("Test: Connect Wi-Fi NVR( ESSID = %s).", LanSetup->NetWiFi.ESSID.val);
	}

	/**
	 *  IP 
	 */
	if (LanSetup->NetWiFi.EnableDHCP.val) {

		SCRIPT("udhcpc -i %s", if_name);

	} else {

		NK_N1_PROP_IPV4_NTOA(&LanSetup->NetWiFi.IPAddress, ipaddr, sizeof(ipaddr));
		NK_N1_PROP_IPV4_NTOA(&LanSetup->NetWiFi.Netmask, netmask, sizeof(netmask));
		NK_N1_PROP_IPV4_NTOA(&LanSetup->NetWiFi.Gateway, gateway, sizeof(gateway));
		NK_N1_PROP_IPV4_NTOA(&LanSetup->NetWiFi.DomainNameServer, dns, sizeof(dns));

		/**
		 * 
		 *  Wi-Fi 
		 *  DNS 
		 */
		IFCONFIG_SET(if_name, ipaddr, netmask, gateway, dns);
	}

	/**
	 * 
	 */
	return NK_N1_ERR_NONE;
}

NK_CPP_EXTERN_END
#endif /* N1_TEST_RTL8188EU_H_ */
