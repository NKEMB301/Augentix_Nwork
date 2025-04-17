
#ifndef _APIS_EXPORT_H_
#define _APIS_EXPORT_H_

#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <stdint.h>
#include <errno.h>
#include <dirent.h>
#include <netdb.h>
#include <semaphore.h>
#include <math.h>
#include <inttypes.h>

#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/ipc.h>
#include <sys/socket.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysinfo.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/vfs.h>

#include "APIS_Version.h" /////

#include "APIS_Types.h"  /////NK

#include "APIS_Struct.h" /////NK

#include "APIS_Command.h"//// NK

#include "APIS_Log/APIS_Log.h"

#include "APIS_Json/APIS_Json.h"

#include "APIS_Macro.h"

#include "APIS_Assert.h"

#include "APIS_Crc/APIS_Crc.h"

#include "APIS_Msg/APIS_Msg.h"

#include "APIS_Msg/APIS_Timer.h"

#include "APIS_MediaBuffer/APIS_MediaBuffer.h"

#include "APIS_Avmux/APIS_Avmux.h"

#include "APIS_Thread/APIS_Thread.h"

#include "APIS_H264utils/APIS_H264utils.h"

#include "APIS_NetTool/APIS_NetTool.h"

#include "APIS_SysTool/APIS_SysTool.h"

#include "APIS_IniFile/APIS_IniFile.h"

#include "APIS_System/APIS_System.h"

#include "APIS_System/APIS_Stdlib.h"

#include "APIS_Base64/APIS_Base64.h"

#include "APIS_Url/APIS_Url.h"

#include "APIS_Timer/APIS_TimeTick.h"

#include "APIS_Ntp/APIS_Ntp.h"

#include "APIS_Textenc/APIS_Textenc.h"

#include "APIS_RingBuffer/ringbuf.h"

#include "APIS_Compress/APIS_Compress.h"

#include "APIS_StreamRw/APIS_StreamRw.h"

#include "APIS_List/APIS_List.h"

#include "APIS_G711/APIS_G711.h"

#include "APIS_G711/NK_AudioCodec.h"

#include "APIS_Aes/APIS_Aes.h"

#include "APIS_Bmp/APIS_Bmp.h"

#include "APIS_SoftProbe/APIS_SoftProbe.h"

#include "APIS_THDManage/APIS_THDManage.h"

#ifdef SUPPORT_FAST_BOOT
#include "nk_arc_cfg.h"
#endif

#include "APIS_Overlay/APIS_Overlay.h"

#include "APIS_BackupMP4/backup_muxer.h"
#include "APIS_BackupMP4/backup_function.h"
#include "APIS_BackupMP4/web_recording.h"
#include "APIS_BackupMP4/web_muxer_flv.h"
#include "APIS_BackupMP4/flv_function.h"
#include "APIS_BackupMP4/flv-muxer.h"
#include "APIS_BackupMP4/flv-proto.h"

#endif /* _APIS_EXPORT_H_ */
