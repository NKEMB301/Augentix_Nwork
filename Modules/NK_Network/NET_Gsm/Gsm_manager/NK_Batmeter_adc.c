#include "NK_Batmeter_adc.h"

typedef struct{
	NK_Int32 preCapacity;
	NK_Int32 lastVolt;
	NK_Int32 schmittTriggerVal;
	NK_Boolean rising;
}stBatteryPct,*pstBatteryPct;

static stBatteryPct BatteryPct={
	.preCapacity = -1,
	.lastVolt = 0,
	.schmittTriggerVal = -1,
	.rising = NK_False,
};
static const NK_UInt32 *gBatAttr = NK_Nil;

static NK_Int32 BATMETER_ConvCap(NK_Int32 voltage)
{
	NK_Int32 capacity = 0, decimals = 0, minDiff = 0, diff = 0, i = 0;
	for(i = 0; i < BATT_ATTR_SZ; i++)
	{
		diff = abs((NK_Int32)gBatAttr[i] - voltage);
		if(0 == i)
		{
			minDiff = diff;
			capacity = i;
		}

		if(diff < minDiff)
		{
			minDiff = diff;
			capacity = i;
		}
	}

	if(voltage > gBatAttr[capacity] && capacity < 100 && (gBatAttr[capacity + 1] != gBatAttr[capacity]))
	{
		decimals = (voltage - gBatAttr[capacity]) * 100 / (gBatAttr[capacity + 1] - gBatAttr[capacity]);
	}
	else if(voltage < gBatAttr[capacity] && capacity > 0 && (gBatAttr[capacity] != gBatAttr[capacity - 1]))
	{
		decimals = 100 - (gBatAttr[capacity] - voltage) * 100 / (gBatAttr[capacity] - gBatAttr[capacity - 1]);
		capacity -= 1;
	}
	else
	{
		decimals = 0;
	}

	if(100 <= decimals)
	{
		decimals = 0;
	}
	return capacity * 100 + decimals;
}

NK_Boolean NK_BATMETER_GetCapVolt(const NK_UInt32 *batAttr, NK_Boolean isUsbOnline, NK_Int inVol, NK_Int *outCap)
{
	if(!gBatAttr)
	{
		gBatAttr = batAttr;
	}
	NK_Int32 voltage = 0, capacity = 0, decimals = 0, minDiff = 0, diff = 0;
	NK_Int32 i = 0;
	static NK_UInt64 preTick = 0, curTick = 0;
	static NK_Int32 errCnt = 0;
	voltage = inVol;
	if((gBatAttr[0] > voltage) || (gBatAttr[BATT_ATTR_SZ-1] + 1000 < voltage))// could not be less than 9.6V or large than 13V
	{
		if(gBatAttr[BATT_ATTR_SZ-1] < voltage)
		{
			voltage = gBatAttr[BATT_ATTR_SZ-1];
		}
		else if(errCnt++ >= 3)
		{
			errCnt = 0;
			if(outCap)
			{
				*outCap = 0;
			}
			return NK_FALSE;
		}
	}
	else
	{
		errCnt = 0;
	}
	if(0 == BatteryPct.lastVolt)
	{
		BatteryPct.lastVolt = voltage;
	}
	voltage = ((100 - LPF_FILTER_FACTOR) * BatteryPct.lastVolt + LPF_FILTER_FACTOR * voltage) / 100;
	BatteryPct.lastVolt = voltage;

	capacity = BATMETER_ConvCap(voltage);

	decimals = capacity % 100;
	capacity /= 100;
	if(-1 == BatteryPct.preCapacity)
	{
		BatteryPct.preCapacity = capacity;
	}

	// filter capacity jitter
	if(capacity == (BatteryPct.preCapacity - 1))
	{
		if(decimals > 80)
		{
			capacity = BatteryPct.preCapacity;
		}
	}
	else if(capacity == (BatteryPct.preCapacity + 1) && 100 != capacity)
	{
		if(decimals < 20)
		{
			capacity = BatteryPct.preCapacity;
		}
	}

	//Schmitt Trigger
	if(-1 == BatteryPct.schmittTriggerVal)
	{
		BatteryPct.schmittTriggerVal = capacity;
		if(capacity >= (100 - SCHMITT_TRIGGER_INTERVAL))
		{
			BatteryPct.rising = NK_TRUE;
		}
		else
		{
			BatteryPct.rising = NK_FALSE;
		}
	}
	diff = capacity - BatteryPct.schmittTriggerVal;
	if(diff >= SCHMITT_TRIGGER_INTERVAL)
	{
		BatteryPct.rising = NK_TRUE;
	}
	else if(diff <= -SCHMITT_TRIGGER_INTERVAL)
	{
		BatteryPct.rising = NK_FALSE;
	}

	if(BatteryPct.rising)
	{
		if(0 < diff)
		{
			BatteryPct.schmittTriggerVal = capacity;
		}
		else
		{
			capacity = BatteryPct.schmittTriggerVal;
		}
	}
	else
	{
		if(0 > diff)
		{
			BatteryPct.schmittTriggerVal = capacity;
		}
		else
		{
			capacity = BatteryPct.schmittTriggerVal;
		}
	}
	if(capacity > BatteryPct.preCapacity)
	{
		if(!isUsbOnline)// not charging, hold capacity
		{
			capacity = BatteryPct.preCapacity;
		}
	}
	curTick = NK_GetClockSec();
	if(0 == preTick)
	{
		preTick = curTick;
	}

	if(BatteryPct.preCapacity != capacity) // slowly approchs the actual capacity
	{
		if((curTick - preTick) < CAPACITY_HOLD_TIME)
		{
			capacity = BatteryPct.preCapacity;
		}
		else
		{
			if(capacity > BatteryPct.preCapacity)
			{
				capacity = BatteryPct.preCapacity + 1;
			}
			else if(capacity < BatteryPct.preCapacity)
			{
				capacity = BatteryPct.preCapacity - 1;
			}
			preTick = curTick;
		}
		BatteryPct.preCapacity = capacity;
	}

	if(outCap)
	{
		*outCap = capacity;
	}
	return NK_True;
}

NK_Boolean NK_BATMETER_Init(const NK_UInt32 *batAttr, NK_Int capacity, NK_Int volt)
{
	NK_Int32 curCap = 0;
	if(batAttr)
	{
		gBatAttr = batAttr;
	}
	else
	{
		return NK_False;
	}
	if((gBatAttr[0] > volt) || (gBatAttr[BATT_ATTR_SZ-1] + 1000 < volt)) // could not be less than 9.6V or large than 13V
	{
		return NK_FALSE;
	}
	if((0 <= capacity) && (100 >= capacity)) // 
	{
		curCap = BATMETER_ConvCap(volt) / 100;
		if(0 < curCap)
		{
			if(capacity >= (100 - SCHMITT_TRIGGER_INTERVAL))
			{
				BatteryPct.rising = NK_TRUE;
			}
			else
			{
				BatteryPct.rising = NK_FALSE;
			}
			BatteryPct.preCapacity = capacity;
			BatteryPct.schmittTriggerVal = capacity;
			BatteryPct.lastVolt = gBatAttr[capacity];
		}
	}

	return NK_TRUE;
}

