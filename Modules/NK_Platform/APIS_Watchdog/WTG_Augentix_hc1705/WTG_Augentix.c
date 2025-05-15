#include "../APIS_WatchdogInterface.h"
#include "watchdog.h"

#define WATCHDOG_FILE_PATH 	"/dev/watchdog"

#define WDT_SLEEP_TIME	(4)

static int g_wdt_fd = -1; /* device fd define */
static int g_wdt_feed_time = 0; /* watch dog feed time define */
static int g_wdt_sleep_time = 0;

int wdt_open(unsigned int feed_time)
{
	/* arguments check */
    if (g_wdt_fd >= 0)
    {
        NK_ERROR("watch dog have been opened.");
        return NK_FALSE;
    }
    /* feed time should > 0 */
    if (feed_time < 1)
    {
        NK_ERROR("invalid arg.");
        return NK_FALSE;
    }
	/* open watch dog device */
	g_wdt_fd = open("/dev/watchdog", O_RDWR);
	if (g_wdt_fd < 0)
	{
		perror("Can't not open /dev/watchdog.");
		return NK_FALSE;
	}

	g_wdt_feed_time = feed_time;
	if (0 != ioctl(g_wdt_fd, WDIOC_SETTIMEOUT, &g_wdt_feed_time))
    {
        NK_ERROR("ioctl fail.");
        return NK_FALSE;
    }
	return NK_TRUE;
}

int wdt_feed(void)
{
    /* not open watch dog */
    if (g_wdt_fd < 0)
    {
        NK_ERROR("watch dog not opened.");
        return NK_FALSE;
    }
    if (0 != ioctl(g_wdt_fd, WDIOC_KEEPALIVE, 0))
    {
        NK_ERROR("ioctl fail.");
        return NK_FALSE;
    }

    return NK_TRUE;
}

int wdt_close(void)
{
    if (g_wdt_fd < 0)
    {
        NK_ERROR("watch dog not opened.");
        return NK_FALSE;
    }
    if(write(g_wdt_fd, "V", 1) != 1)
    {
        NK_ERROR("write 'V' to /dev/watchdog fail.");
        return NK_FALSE;
    }
    /* close device */
    if (close(g_wdt_fd) < 0)
    {
        NK_ERROR("close watch_dog fail.");
        return NK_FALSE;
    }
    g_wdt_fd = -1;
    return NK_TRUE;
}


static HTHREAD 	g_hThrad;
static void* feed_watchdog(void * lparam)
{
    HTHREAD phThread = (HTHREAD)lparam;

    if (NK_Nil == phThread)
    {
        return NK_Nil;
    }
    APIS_THR_SetName("thr_wtd");
    while (APIS_THR_Triger(phThread))
    {
        wdt_feed();
        sleep(1);
    }
    NK_TRACE("thr watchdog exit!");
    APIS_THR_Cancel(phThread);
	sync();
	NK_INFO("sync Success! \n");
    return NK_Nil;
}


NK_Int AGT_WTG_Start(NK_Int nTimeout)
{
    unsigned int feed_time = nTimeout;
    if (NK_FALSE == wdt_open(feed_time))
    {
        return NK_FALSE;
    }

    g_hThrad = APIS_THR_CreateEx(feed_watchdog, NK_Nil);
    if (NK_Nil == g_hThrad)
    {
        return NK_FALSE;
    }

    NK_DEBUG("[WTG_Start] -----ok!\n");
    return NK_TRUE;
}

NK_Int AGT_WTG_Stop()
{
    if(wdt_close() == NK_FALSE)
    {
        NK_DEBUG("[WTG_Stop] -----failed!\n");
    }
    if (NK_Nil != g_hThrad)
    {
        APIS_THR_Destory(g_hThrad);
        g_hThrad = NK_Nil;
    }
    NK_DEBUG("[WTG_Stop] -----ok!\n");
    return NK_TRUE;
}

NK_Int AGT_WTG_SetParam(enAPISWTGTYPE enmuType, NK_Int nValue)
{
	switch(enmuType)
	{
		case EN_APIS_WTG_STOP:
		{
			APIS_THR_Cancel(g_hThrad);
		}
		break;
		default:
		break;
	}
	return NK_TRUE;
}

WTGCALLBACK	g_WTGCallBack = {
	.WTG_Start					= AGT_WTG_Start,
	.WTG_Stop					= AGT_WTG_Stop,
	.WTG_SetParam				= AGT_WTG_SetParam,
};

WTGCALLBACK*	g_pWTGCallBack = &g_WTGCallBack;





