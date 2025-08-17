#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <string.h>

#include "Augentix_sensor_detect.h"
 
#define I2C_SLAVE       0x0703  /* Use this slave address */
#define I2C_SLAVE_FORCE 0x0706  /* Use this slave address, even if it is already in use by a driver! */
#define ISP_I2C_DEVICE "/dev/i2c-0"

static int s_mI2cFd = -1;

static NK_Int NK_Augentix_Isp_I2c_Init(NK_Void)
{
	if(s_mI2cFd >= 0)
	{
		return 0;
	}
	s_mI2cFd = open(ISP_I2C_DEVICE, O_RDWR);
	if(s_mI2cFd < 0)
	{
		NK_ERROR("Open %s Failed!", ISP_I2C_DEVICE);
		return -1;
	}
	return 0;
}

static NK_Int NK_Augentix_Isp_I2c_Exit(NK_Void)
{
	if(s_mI2cFd >= 0)
	{
		close(s_mI2cFd);
		s_mI2cFd = -1;
	}
	return 0;
}

static NK_Int NK_Augentix_Isp_I2c_read(NK_Int dev, NK_Int reg, NK_Int * val, NK_Int reg_s, NK_Int val_s)
{
	int nRet;
	unsigned char buf[4] = {0};

	if(s_mI2cFd < 0)
	{
		return -1;
	}

	dev = dev >> 1;
	nRet = ioctl(s_mI2cFd, I2C_SLAVE_FORCE, dev);
	if(nRet < 0)
	{
		NK_ERROR("Ioctl %02X Failed!", I2C_SLAVE_FORCE);
		return -1;
	}
	struct i2c_rdwr_ioctl_data rdwr;
	struct i2c_msg msg[2];

	memset(buf, 0, sizeof(buf));

	msg[0].addr   = dev;
	msg[0].flags  = 0;
	msg[0].len    = reg_s;
	msg[0].buf    = buf;

	msg[1].addr   = dev;
	msg[1].flags  = 0;
	msg[1].flags |= I2C_M_RD;
	msg[1].len    = val_s;
	msg[1].buf    = buf;

	rdwr.msgs  = &msg[0];
	rdwr.nmsgs = (__u32)2;

	if(reg_s == 2)
	{
		buf[0] = (reg >> 8) & 0xff;
		buf[1] = (reg >> 0) & 0xff;
	}
	else
	{
		buf[0] = (reg >> 0) & 0xff;
	}
	nRet = ioctl(s_mI2cFd, I2C_RDWR, &rdwr);
	if(nRet != 2)
	{
		NK_ERROR("Ioctl %02X ret:%d", I2C_RDWR, nRet);
		return -1;
	}
	if(val)
	{
		if(val_s == 2)
		{
			*val = buf[1] | (buf[0] << 8);
		}
		else
		{
			*val = buf[0];
		}
	}
	return 0;
}

static NK_Int NK_Augentix_Isp_I2c_write(NK_Int dev, NK_Int reg, NK_Int val, NK_Int reg_s, NK_Int val_s)
{
	unsigned char buf[8] = {0};
	NK_Int idx = 0;

	if(s_mI2cFd < 0)
	{
		return -1;
	}

	dev = dev >> 1;

	if(0 > ioctl(s_mI2cFd, I2C_SLAVE_FORCE, dev))
	{
		NK_ERROR("Ioctl %02X Failed!", I2C_SLAVE_FORCE);
		return -1;
	}

	if(reg_s == 2)
	{
		buf[idx++] = (reg >> 8) & 0xff;
		buf[idx++] = (reg >> 0) & 0xff;
	}
	else
	{
		buf[idx++] = (reg >> 0) & 0xff;
	}

	if(val_s == 2)
	{
		buf[idx++] = (val >> 8) & 0xff;
		buf[idx++] = (val >> 0) & 0xff;
	}
	else
	{
		buf[idx++] = (val >> 0) & 0xff;
	}

	if(0 > write(s_mI2cFd, buf, idx))
	{
		NK_ERROR("Write Failed!");
		return -1;
	}

	return 0;
}

static stAGSENSOR s_mSensorProbeTable[] = {
	//{0x6E, 1, 1, 2, {  0xF0,   0xF1,   0x00}, {0x20, 0x53, 0x00}, EN_SENSOR_TYPE_GC2063, "GC2063"}, //Sensor GC2063/GC2053
	//{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0x32, 0x35, 0x00}, EN_SENSOR_TYPE_SC4236, "SC4236"}, //Sensor SC4236
	//{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCC, 0x05, 0x00}, EN_SENSOR_TYPE_SC3235, "SC3235"}, //Sensor SC3235
	{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCC, 0x1A, 0x00}, EN_ISP_SENSOR_SC3335, "sc3335"}, //Sensor SC3335
	{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCB, 0x34, 0x00}, EN_ISP_SENSOR_SC230AI, "sc230AI"}, //Sensor SC230AI
	{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCC, 0x41, 0x00}, EN_ISP_SENSOR_SC3336, "sc3336"}, //Sensor SC3336
	{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCB, 0x3A, 0x00}, EN_ISP_SENSOR_SC2336, "sc2336"}, //Sensor SC223A
	{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCB, 0x3E, 0x00}, EN_ISP_SENSOR_SC223a, "sc223A"}, //Sensor SC223A
	{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCB, 0x5C, 0x00}, EN_ISP_SENSOR_SC2331, "sc2331"}, //Sensor SC2331
	{0x52, 2, 1, 2, {0x03f0, 0x03f1,   0x00}, {0x46, 0x53, 0x00}, EN_ISP_SENSOR_GC4653, "gc4653"}, //Sensor GC4653
	//{0x60, 2, 1, 3, {0x3107, 0x3108, 0x3109}, {0x22, 0x32, 0x20}, EN_SENSOR_TYPE_SC2231, "SC2231"}, //Sensor SC2231
	//{0x60, 2, 1, 2, {0x3107, 0x3108,   0x00}, {0xCB, 0x07, 0x00}, EN_SENSOR_TYPE_SC2232H, "SC2232H"}, //Sensor SC2232H
	{0x80, 1, 1, 2, {0x000a, 0x000b,   0x00}, {0x08, 0x41, 0x00}, EN_ISP_SENSOR_F37P, "jxf37p"}, //Sensor f37p
};

static NK_Int s_mSenserType = -1;

/*NK_Int NK_GetSensorType(NK_Void)
{
	NK_Int ii = 0, jj = 0;

	if(s_mSenserType >= 0)
	{
		return s_mSenserType;
	}

	NK_Augentix_Isp_I2c_Init();
	for(ii = 0; ii < sizeof(s_mSensorProbeTable)/sizeof(s_mSensorProbeTable[0]); ii += 1)
	{
		stAGSENSOR *tmp = &s_mSensorProbeTable[ii];
		NK_Int tmpFlg = 0;
		for(jj = 0; jj < tmp->RegNumb; jj += 1)
		{
			NK_Int tmpReg = 0;
			if(0 != NK_Augentix_Isp_I2c_read(tmp->DevAddr, tmp->RegAddr[jj], &tmpReg, tmp->RegSize, tmp->DatSize))
			{
				break;
			}

			if(tmpReg != tmp->RegData[jj])
			{
				break;
			}
			tmpFlg += 1;
		}
		if(tmpFlg == tmp->RegNumb)
		{
			s_mSenserType = tmp->SnsType;
			NK_TRACE("Sensor type: %s[%d]", tmp->SnsName, s_mSenserType);
			break;
		}
	}
	NK_Augentix_Isp_I2c_Exit();
	return s_mSenserType;
}

*/

NK_Int NK_GetSensorType(NK_Void)
{
    NK_Int ii = 0, jj = 0;

    // Return cached type if already detected
    if (s_mSenserType >= 0) {
        return s_mSenserType;
    }

    NK_Augentix_Isp_I2c_Init();

    NK_Int totalSensors = sizeof(s_mSensorProbeTable) / sizeof(s_mSensorProbeTable[0]);

    for (ii = 0; ii < totalSensors; ii++) {
        stAGSENSOR *tmp = &s_mSensorProbeTable[ii];
        NK_Int tmpFlg = 0;

        // Protect against out-of-bounds access
        NK_Int maxRegs = sizeof(tmp->RegAddr) / sizeof(tmp->RegAddr[0]);
        NK_Int maxData = sizeof(tmp->RegData) / sizeof(tmp->RegData[0]);
        NK_Int loopLimit = tmp->RegNumb;

        if (loopLimit > maxRegs || loopLimit > maxData) {
            NK_TRACE("Warning: RegNumb (%d) exceeds array bounds. Capping to min(%d, %d).",
                     loopLimit, maxRegs, maxData);
            loopLimit = (maxRegs < maxData) ? maxRegs : maxData;
        }

        for (jj = 0; jj < loopLimit; jj++) {
            NK_Int tmpReg = 0;
            if (NK_Augentix_Isp_I2c_read(tmp->DevAddr, tmp->RegAddr[jj],
                                         &tmpReg, tmp->RegSize, tmp->DatSize) != 0) {
                break;
            }

            if (tmpReg != tmp->RegData[jj]) {
                break;
            }

            tmpFlg += 1;
        }

        if (tmpFlg == loopLimit) {
            s_mSenserType = tmp->SnsType;
            NK_TRACE("Sensor type detected: %s [%d]", tmp->SnsName, s_mSenserType);
            break;
        }
    }

    NK_Augentix_Isp_I2c_Exit();
    return s_mSenserType;
}



NK_Int NK_GetSensorString(NK_Char *pBuf, NK_Int nSize)
{
	NK_Int ii = 0;
	NK_Int senserType = NK_GetSensorType();
	stAGSENSOR *tmp = NULL;

	for(ii = 0; ii < sizeof(s_mSensorProbeTable)/sizeof(s_mSensorProbeTable[0]); ii += 1)
	{
		tmp = &s_mSensorProbeTable[ii];
		if(senserType == tmp->SnsType && pBuf && nSize > 0)
		{
			NK_TRACE("Sensor type: %s", tmp->SnsName);
			snprintf(pBuf, nSize, "%s", tmp->SnsName);
			return 0;
		}
	}

	return -1;
}


