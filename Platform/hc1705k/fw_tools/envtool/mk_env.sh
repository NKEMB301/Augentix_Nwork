#! /bin/bash

cd $(dirname $(readlink -f $0))

ENV_CFG=$3

tr '\000' '\377' < /dev/zero | dd of=./env.img bs=1024 count=4

cp $3.cfg tmp.cfg

sed -i '/ model /d' tmp.cfg
sed -i '/ product /d' tmp.cfg

echo " model $1" >> tmp.cfg
echo " product $2" >> tmp.cfg

if [ $4 -eq 1 ]
then
	echo " u_flag uart_debug=1" >> tmp.cfg
fi

sed -i 's/\r//g' tmp.cfg

./fw_setenv -s tmp.cfg
./fw_printenv

cp -av env.img $3.img
