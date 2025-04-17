：

1、env，env.cfg，： + name +  + value， mkenv_toolsenv.cfg；

2、shelltr，0xffenv.img，4Kenv.img；
tr '\000' '\377' < /dev/zero | dd of=./env.img bs=1024 count=4

3、linux，mkenv_tools./fw_setenv -s env.cfgenv.img；

4、linux，mkenv_tools./fw_printenv env.img。