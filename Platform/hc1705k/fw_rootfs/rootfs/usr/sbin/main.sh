#!/bin/sh

function get_partition_dev()
{
	mtdblockid=`cat /proc/mtd| grep "$1"| grep -E -o "mtd[0-9]+" | grep -E -o "[0-9]+"`
	if [ "$mtdblockid" != "" ];then
		echo "/dev/mtdblock$mtdblockid"
	else
		echo ""
	fi
}

InsmodModuleWhenExists ()
{
	if [ -f "$1" ];then
		insmod "$1"
	else
		echo "$1 not exist "
	fi
}

#print kernel error default
echo 4 > /proc/sys/kernel/printk

#start ftp server, dir=root r/w, -t 600s(timeout)
#/usr/bin/tcpsvd 0 21 ftpd -w / -t 600 &


#start syslogd & klogd, log rotated 3 files(200KB) to /var/log/messages
#syslogd -D -n -O /var/log/messages -s 200 -b 3 & # -l prio
#klogd -n & # -c prio

ifconfig lo 127.0.0.1

ifconfig eth0 up

dmesg > /tmp/start_message

## set min free reserve bytes
echo 512 > /proc/sys/vm/min_free_kbytes

echo "/tmp/core_%e_%p_%t" > /proc/sys/kernel/core_pattern


#hwclock -s

/usr/mpp/script/load_mpp.sh -i
export FORCE_FSC=1

insmod /usr/modules/mmc_core.ko
insmod /usr/modules/mmc_block.ko
insmod /usr/modules/dw_mmc-host.ko
insmod /usr/modules/mmc_rescan.ko
insmod /usr/modules/exfat.ko
insmod /usr/modules/motor.ko
insmod /usr/modules/dwmac-dwc-qos-eth.ko

#echo "start usb driver..."
insmod /usr/modules/firmware_class.ko
insmod /usr/modules/libarc4.ko
insmod /usr/modules/cfg80211.ko
insmod /usr/modules/mac80211.ko
insmod /usr/modules/usb-common.ko
insmod /usr/modules/usbcore.ko
insmod /usr/modules/dwc2.ko
insmod /usr/modules/usbnet.ko
insmod /usr/modules/cdc_ether.ko
insmod /usr/modules/rndis_host.ko
insmod /usr/modules/usbserial.ko
insmod /usr/modules/usb_wwan.ko
insmod /usr/modules/option.ko
InsmodModuleWhenExists /usr/modules/ipv6/ipv6.ko
InsmodModuleWhenExists /usr/modules/ipv6/xfrm6_mode_beet.ko
InsmodModuleWhenExists /usr/modules/ipv6/xfrm6_mode_transport.ko
InsmodModuleWhenExists /usr/modules/ipv6/xfrm6_mode_tunnel.ko

cp -rf /usr/sbin/nk_update.sh /tmp

# mount yaffs2 file-system.
# mount -t yaffs2 /dev/mtdblock9 /data
partition_data=`get_partition_dev DATA`
if [ "$partition_data" != "" ];then
	echo "/bin/mount -t yaffs2 $partition_data /data"
	/bin/mount -t yaffs2 $partition_data /data
fi

#start system service
/usr/sbin/startup.sh start
