#! /bin/sh

MODE=$1
PATH=$PATH:/bin:/sbin:/usr/bin:/usr/sbin
usage()
{
	echo "Usage: $0 start|stop)"
	exit 3
}

stop()
{
	echo "we don't stop ipc service......"
}

start ()
{
	echo "start ipc service......"
	DEBUG_INI_PATH="/mnt/tf/debug.ini"
	PDTEST_INI_PATH="/mnt/tf/production_test.ini"
	MOUNT_DIR=/mnt/tf
	MMC_DEV=/dev/mmcblk0
	MMC_FS=/dev/mmcblk0p1
	LOG_REDIRECT=0
	umask 077
	ulimit -s 256
	echo 3 > /proc/sys/vm/drop_caches
	j=0
	while [ $j -le 2 ]
	do
		usleep 600000
		if [ -e $MMC_DEV ];then
				echo "exist mmcblk0"
				if [ -e $MMC_FS ];then
						echo "exist mmcblk0p1"
						mkdir $MOUNT_DIR
						mount $MMC_FS $MOUNT_DIR
						break
				fi
		fi
		let j++
	done

	if [ -f "$DEBUG_INI_PATH" ];then

		ulimit -c unlimited
		ulimit -a
		echo "/mnt/tf/%e_%t.core" > /proc/sys/kernel/core_pattern
		if [ -e $MOUNT_DIR/app.out_nostrip ];then
			mount --bind $MOUNT_DIR/app.out_nostrip /usr/bin/app.out
		fi

		if [ -f "$PDTEST_INI_PATH" ];then
			echo "production test mode, no redirect log"
		else
			LOG_REDIRECT=1
		fi
	
		if [ -f "/mnt/tf/log_no_redirect" ];then
			LOG_REDIRECT=0
		elif [ -f "/mnt/tf/log_redirect" ];then
			LOG_REDIRECT=1
		fi
	fi

	#pid=`pgrep app.out`
	if [ "$pid" = "" ]
	then
		if [ $LOG_REDIRECT == 1 ];then
			REBOOTTIMES=1;
			if [ -f "$MOUNT_DIR/.reboot" ];then
				REBOOTTIMES=`cat "$MOUNT_DIR/.reboot"`;let REBOOTTIMES+=1;
			fi

			echo "$REBOOTTIMES" > "$MOUNT_DIR/.reboot";
			cat /proc/kmsg >> $MOUNT_DIR/kmsg.$REBOOTTIMES.log & 2>&1

			CURTIME=`date +%y%m%d_%H%M%S`
			LOG_FILE=ipc_$CURTIME.$REBOOTTIMES.log
			echo $LOG_FILE
			touch "$MOUNT_DIR/$LOG_FILE"
			if [ -f "$MOUNT_DIR/$LOG_FILE" ];then
				app.out >> "$MOUNT_DIR/$LOG_FILE" 2>&1
			else
				app.out
			fi
		else
			app.out
		fi
		sync
		echo "app.out exit"
	fi
	touch /etc/jffs2/error_reboot
}

restart ()
{
	echo "restart ipc service......"
	stop
	start
}

#
# main:
#

case "$MODE" in
	start)
		start
		;;
	stop)
		stop
		;;
	restart)
		restart
		;;
	*)
		usage
		;;
esac
exit 0


