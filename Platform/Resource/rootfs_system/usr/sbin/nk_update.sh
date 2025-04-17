#!/bin/sh
# File:				update.sh
# Provides:
# Description:      update zImage&rootfs under dir1/dir2/...
# Author:			xc

#
# main:
#

n1_mode=$1
n1_port=$2
n1_file=$3
n1_size=$4
n1_dev=$5
n1_ramfs=$6

echo $n1_ramfs

echo "start copy lib bin to tmp before update....."
cp -rf /usr/bin/nk_upgarde /tmp

if [[ -e /usr/local/metadata/product.json ]]; then
    cp -fr /usr/local/metadata/product.json /tmp
fi

if [ 1 == $n1_ramfs ];then
echo "ramfs upgrade..."
else
cp -rf /usr/bin/fuser /tmp


DIR_ROOT_TMP=/tmp/root
mkdir $DIR_ROOT_TMP
mtdblock=`cat /proc/mtd| grep "ROOT"| grep -E -o "mtd[0-9]+" | grep -E -o "[0-9]+"`
if [ "$mtdblock" != "" ];then
	mtdblock="/dev/mtdblock$mtdblock"
else
	mtdblock=/dev/root
fi
dd if=$mtdblock of=/dev/rootfstmp

echo "mkdir -p $DIR_ROOT_TMP"
mount -t squashfs /dev/rootfstmp $DIR_ROOT_TMP
/tmp/fuser -mk /usr
umount -l /usr
export LD_LIBRARY_PATH="$DIR_ROOT_TMP/lib"
export PATH="$DIR_ROOT_TMP/bin:$DIR_ROOT_TMP/sbin"
fi

ulimit -s 384
sleep 2

#
echo "the start_upgarde start"
/tmp/nk_upgarde ${n1_mode} ${n1_port} ${n1_file} ${n1_size} ${n1_dev}
echo "the start_upgarde end"
reboot -f
