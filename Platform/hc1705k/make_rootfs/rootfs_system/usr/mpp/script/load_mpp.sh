#!/bin/sh
# Usage: source load_mpp.sh [-i]
#

####################Variables Definition##########################

PID_DRV=/usr/modules/pid.ko
VB_DRV=/usr/modules/vb.ko
SR_DRV=/usr/modules/sr.ko
IS_DRV=/usr/modules/is.ko
ISP_DRV=/usr/modules/isp.ko
ENC_DRV=/usr/modules/enc.ko
RC_DRV=/usr/modules/rc.ko
SENIF_DRV=/usr/modules/senif.ko
OSD_DRV=/usr/modules/osd.ko
ADC_DRV=/usr/modules/adc.ko
AEC_DRV=/usr/modules/aec.ko
PCM_DRV=/usr/modules/audio_pcm.ko
AUDIO_MACH_DRV=/usr/modules/audio_machine.ko
OTP_DRV=/usr/modules/otp-agtx.ko
# POWER_ON_SCRIPT_PATH=/usr/modules/script/
VIDEO_DRV_INSERT=/tmp/mpp_video_driver.lock
AUDIO_DRV_INSERT=/tmp/mpp_audio_driver.lock

##################################################################

load_usage()
{
	echo "Usage:  source load_mpp.sh [-option]"
	echo "options:"
	echo "    -i  initialize MPP"
	echo "    -iv initialize video modules of MPP"
	echo "    -ia initialize audio modules of MPP"
	echo "    -f  active fastboot of MPP"
	echo "    -e  exit MPP"
	echo "    -a  exit MPP first, then initialize MPP"
	echo "    -h  help information"
	echo -e "example: source load_mpp.sh -i\n"
}

insert_video_ko()
{
        # install video modules
        if [ -f $PID_DRV ]; then
                insmod $PID_DRV
        else
                echo "Cannot find $PID_DRV!"
                exit 1
        fi

        if [ -f $OTP_DRV ]; then
                insmod $OTP_DRV
        else
                echo "Cannot find $OTP_DRV!"
                exit 1
        fi

        if [ -f $SR_DRV ]; then
                insmod $SR_DRV
        else
                echo "Cannot find $SR_DRV!"
                exit 1
        fi

        if [ -f $VB_DRV ]; then
                insmod $VB_DRV param_vb_size_kb=21504
        else
                echo "Cannot find $VB_DRV!"
                exit 1
        fi

        if [ -f $IS_DRV ]; then
                insmod $IS_DRV param_wp_buffer_num=1,1,1,1
        else
                echo "Cannot find $IS_DRV!"
                exit 1
        fi

        if [ -f $SENIF_DRV ]; then
                insmod $SENIF_DRV
        else
                echo "Cannot find $SENIF_DRV!"
                exit 1
        fi

        if [ -f $ISP_DRV ]; then
		if [ $b_arg_fastboot == 1 ]; then
			insmod $ISP_DRV param_frame_drop_at_start=0
		else
			insmod $ISP_DRV
		fi
        else
                echo "Cannot find $ISP_DRV!"
                exit 1
        fi

        if [ -f $OSD_DRV ]; then
                insmod $OSD_DRV
        else
                echo "Cannot find $OSD_DRV!"
                exit 1
        fi

        if [ -f $RC_DRV ]; then
                insmod $RC_DRV
        else
                echo "Cannot find $RC_DRV!"
                exit 1
        fi

        if [ -f $ENC_DRV ]; then
                insmod $ENC_DRV g_vbr_qp_table=36,35,34,33,32,30,20,16,14,12
        else
                echo "Cannot find $ENC_DRV!"
                exit 1
        fi

}

insert_audio_ko()
{
        # install audio modules
	if [ -f $ADC_DRV ]; then
                insmod $ADC_DRV
        else
                echo "Cannot find $ADC_DRV!"
                exit 1
        fi

        if [ -f $AEC_DRV ]; then
                insmod $AEC_DRV
        else
                echo "Cannot find $AEC_DRV!"
                exit 1
        fi

        if [ -f $PCM_DRV ]; then
                insmod $PCM_DRV
        else
                echo "Cannot find $PCM_DRV!"
                exit 1
        fi

        if [ -f $AUDIO_MACH_DRV ]; then
                insmod $AUDIO_MACH_DRV
        else
                echo "Cannot find $AUDIO_MACH_DRV!"
                exit 1
        fi
}

remove_ko()
{
	#Remove modules
	rmmod audio_machine.ko
	rmmod audio_pcm.ko
	rmmod aec.ko
	rmmod adc.ko
	rmmod enc.ko
	rmmod senif.ko
	rmmod rc.ko
	rmmod osd.ko
	rmmod isp.ko
	rmmod is.ko
	rmmod vb.ko
	rmmod sr.ko
	rmmod pid.ko
	rmmod otp-agtx.ko
}

init_mpp_video()
{
	#Insert video modules
	insert_video_ko
}

init_mpp_audio()
{
	#Insert audio modules
	insert_audio_ko
}

exit_mpp()
{
        #Remove modules
        remove_ko
}

######################parse arg###################################

b_arg_exit=0
b_arg_init_video=0
b_arg_init_audio=0
b_arg_fastboot=0

for arg in $@
do
	case $arg in
	"-i")
		b_arg_init_video=1;
		b_arg_init_audio=1;
		;;
	"-iv")
                b_arg_init_video=1;
		;;
	"-ia")
                b_arg_init_audio=1;
                ;;
	"-f")
                b_arg_fastboot=1;
		;;
	"-e")
		b_arg_exit=1;
		;;
	"-a")
		b_arg_init_video=1;
		b_arg_init_audio=1;
		b_arg_exit=1;
		;;
	"-h")
		load_usage;
		;;
		*)
	echo "Invalid Parameter"
	;;
	esac
done

#######################parse arg end########################


#######################Action###############################

if [ $# -lt 1 ]; then
    load_usage;
    exit 0;
fi

if [ $b_arg_exit == 1 ]; then
	exit_mpp;
	rm -f $VIDEO_DRV_INSERT
	rm -f $AUDIO_DRV_INSERT
	exit 0
fi

if [ ! -f $VIDEO_DRV_INSERT ] && [ $b_arg_init_video == 1 ]; then
		touch $VIDEO_DRV_INSERT
		init_mpp_video;
fi

if [ ! -f $AUDIO_DRV_INSERT ] && [ $b_arg_init_audio == 1 ]; then
		touch $AUDIO_DRV_INSERT
		init_mpp_audio;
fi

if [ $b_arg_exit == 0 ] && [ $b_arg_init_video == 0 ] && [ $b_arg_init_audio == 0 ]; then
	echo "Nothing happen since initialization script has not yet been run!"
fi
