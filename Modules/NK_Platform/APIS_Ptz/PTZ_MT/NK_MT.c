#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include "NK_MT.h"

static void mt_reset_tracking_param(TRACKING_PARAM *param)
{
	param->invalid_rect_num = 0;       // no recorded invaild motion region
	param->valid_rect_num = 0;         // no recorded valid motion region
	param->valid_rect_left_num = 0;    // no recorded valid motion region on left, right, botoom, and top of valid video frame center
	param->valid_rect_right_num = 0;
	param->valid_rect_botoom_num = 0;
	param->valid_rect_top_num = 0;
	param->valid_rect_center_num = 0;  // no recorded valid motion region in the center of valid video frame
	param->current_max_invalid_rect_dis = 0;
	//param->current_wait_frames = 0;
	param->decision_enalbe = 0;  // disable change valid motion region
	param->undetected_num = 0;
	param->agl_v = 0;
	param->valid_rect_num_v = 0;
}

static void mt_member_copy(MT_RECTANGLE *rect1, MT_RECTANGLE *rect2)
{
	rect1->pt.px = rect2->pt.px;
	rect1->pt.py = rect2->pt.py;
	rect1->height = rect2->height;
	rect1->width = rect2->width;
}

static int mt_mrd_Isoutofcenter(TRACKING_PARAM * param, MT_RECTANGLE *rect, MT_POINT *distance, short len, short size_h, short size_v)
{
	signed char pos_x = rect->pt.px+rect->width/2; // horizontal position of motion region center, if the type of pos_x is unsigned char, the value of distanece->px will always be bigger than zero
	signed char pos_y = rect->pt.py+rect->height/2;
	static signed char pos_y_Last = 0;
	/* distance between detecting motion region center and video frame center */
	///8
	if(param->nMulti >= 8)
	{
		if(rect->pt.px < MT_H_SIZE/2)
		{
			distance->px = -1;
		}
		else if(rect->pt.px >= MT_H_SIZE/2)
		{
			distance->px = 1;
		}
		if(rect->height > rect->width)
		{
			distance->px = 0;
		}
	}
	else
	{
		////()
		if((pos_x > size_h) && (pos_x <= MT_H_SIZE - size_h) && abs(pos_y - pos_y_Last) > 1)
		{
			distance->px = 0;
		}
		else if((0 == rect->pt.py && abs(pos_x - MT_H_SIZE/2) < abs(pos_y - MT_V_SIZE/2)) ||
			((MT_V_SIZE == rect->pt.py + rect->width) && abs(pos_x - MT_H_SIZE/2) < abs(pos_y - MT_V_SIZE/2)))
		{
			////
			distance->px = 0;
		}
		else
		{
			distance->px = pos_x - MT_H_SIZE/2;
		}
		if (distance->px < 0)
			distance->px = distance->px - 1;
	}
	pos_y_Last = pos_y;
	if ((distance->px!=0) || (distance->py!=0))
		return 1;
	else
		return 0;
}

static void mt_tracking_max_distance(TRACKING_PARAM *param, MT_RECTANGLE *rect)
{
	unsigned short tmp_dis = 0;
	unsigned short i;
	/* calculate distance between detecting motion region and recorded invalid motion region, and return the max distance */
	for (i=0; i<param->invalid_rect_num; i++)
	{
		if (param->invalid_rect[i].width == 0)
		{
			tmp_dis = 0;
		}
		else
		{
			tmp_dis = (param->invalid_rect[i].pt.px-rect->pt.px)*(param->invalid_rect[i].pt.px-rect->pt.px)
				+ (param->invalid_rect[i].pt.py-rect->pt.py)*(param->invalid_rect[i].pt.py-rect->pt.py);
		}
		if (tmp_dis > param->current_max_invalid_rect_dis)
		{
			param->current_max_invalid_rect_dis = tmp_dis;
		}
	}
}

static int mt_rect_optimization(TRACKING_PARAM *param)
{
	int i;
	MT_RECTANGLE *pre_rect = &param->valid_rect[param->valid_rect_num - 2];
	MT_RECTANGLE *after_rect = &param->valid_rect[param->valid_rect_num - 1];

	// the last recorded motion region is part of his nearest record
	if ((after_rect->pt.px >= pre_rect->pt.px)
		&& (after_rect->pt.px + after_rect->width <= pre_rect->pt.px + pre_rect->width)
		&& (after_rect->pt.py >= pre_rect->pt.py)
		&& (after_rect->pt.py + after_rect->height <= pre_rect->pt.py + pre_rect->height)
		&& (after_rect->height * after_rect->width * 10 < pre_rect->height * pre_rect->width * 5))
	{
		return -1;
	}

	for (i = 1; i < param->valid_rect_num; i++)
	{
		pre_rect = &param->valid_rect[param->valid_rect_num - i - 1];
		after_rect = &param->valid_rect[param->valid_rect_num - i];

		// there is no intersection between the latter motion region record and his nearest previous record
		if ((after_rect->pt.px >= pre_rect->pt.px + pre_rect->width)
			|| (after_rect->pt.px + after_rect->width <= pre_rect->pt.px)
			|| (after_rect->pt.py >= pre_rect->pt.py + pre_rect->height)
			|| (after_rect->pt.py + after_rect->height <= pre_rect->pt.py))
		{
			return param->valid_rect_num - i;
		}
	}
	return 0;
}

static int mt_get_rotation_angle_v(TRACKING_PARAM *param, short len, MT_RECTANGLE *rect)
{
	int nValue = 8;
	int nLenTmp = 5;
	int nVLimitTop = 6; ////
	int nVLimitBottom = len / 2 + 3; ////
	if(param->nMulti >= 2)
	{
		nValue = nValue * 2 / param->nMulti;
		nVLimitTop = nVLimitTop + (param->nMulti/3);
		nVLimitBottom = nVLimitBottom - (param->nMulti/3);
	}
	if (param->main_decision_dir_v > 0)
	{
		if (rect->pt.py <=  nVLimitTop)  ////4
		{
			param->agl_v = (-1) * nValue;
			return 1;
		}
		else if (rect->pt.py >= nVLimitBottom || rect->pt.py + rect->height >= len - 6)  ///
		{
			param->agl_v = nValue;
			return 1;
		}
		else
		{
			param->agl_v = 0;
			return 0;
		}
	}
	else
	{
		if (rect->pt.py + rect->height - 1  >= len * 7 / 8)
		{
			param->agl_v = -5;
			return 1;
		}
		else if ((rect->pt.py + rect->height - 1 <= len * 2 / 3 - 1) && (rect->pt.py <= 2))
		{
			param->agl_v = 5;
			return 1;
		}
		else
		{
			param->agl_v = 0;
			return 0;
		}
	}
}

// 
static int mt_get_rotation_angle(TRACKING_PARAM *param, short len)
{
    MT_RECTANGLE tmp_rect = {0};

    if (param == NULL || param->valid_rect_num <= 0)
        return 0;

    if (param->valid_rect_num == 1)
    {
        mt_member_copy(&tmp_rect, &param->valid_rect[0]);
    }
    else if (param->valid_rect_num == 2)
    {
        tmp_rect.pt.py = (param->valid_rect[0].pt.py + param->valid_rect[1].pt.py) / 2;
        tmp_rect.height = (param->valid_rect[0].height + param->valid_rect[1].height) / 2;
    }
    else if (param->valid_rect_num == 3)
    {
        tmp_rect.pt.py = (param->valid_rect[0].pt.py + param->valid_rect[1].pt.py + param->valid_rect[2].pt.py) / 3;
        tmp_rect.height = (param->valid_rect[0].height + param->valid_rect[1].height + param->valid_rect[2].height) / 3;
    }
    else
    {
        if (param->valid_rect_num >= 4) {
            tmp_rect.pt.py = (param->valid_rect[param->valid_rect_num - 2].pt.py * 5
                            + param->valid_rect[param->valid_rect_num - 3].pt.py * 3
                            + param->valid_rect[param->valid_rect_num - 4].pt.py * 2) / 10;
            tmp_rect.height = (param->valid_rect[param->valid_rect_num - 2].height * 5
                            + param->valid_rect[param->valid_rect_num - 3].height * 3
                            + param->valid_rect[param->valid_rect_num - 4].height * 2) / 10;
        } else {
            mt_member_copy(&tmp_rect, &param->valid_rect[param->valid_rect_num - 1]);
        }
    }

    int angle = 0;
    if (tmp_rect.height > len / 2)
        angle = 90;

    return angle;
}

void* NK_MT_init(void)
{
	TRACKING_PARAM *param = (TRACKING_PARAM *)malloc(sizeof(TRACKING_PARAM));
	if (NULL == param)
	{
		printf("memory allocation failed!\n");
		return NULL;
	}

	memset(param, 0, sizeof(TRACKING_PARAM));

	param->min_agl_h = MIN_ANGLE_H;
	param->max_agl_h = MAX_ANGLE_H;
	param->min_agl_v = MIN_ANGLE_V;
	param->max_agl_v = MAX_ANGLE_V;

	param->mt_enable = 1;
	mt_reset_tracking_param(param);

	param->init_agl_h = 180;
	param->init_agl_v = 65;
	param->current_angle_h = 180;
	param->current_angle_v = 65;

	param->rotate_h_enable = 1;
	param->rotate_v_enable = 1;
	param->size_min = 1;
	param->size_max = 768;
	param->boundary_size_h = 8;////
	param->boundary_size_v = 7;

	param->fps = 25;
	param->max_invalid_fm = MAX_INVALID_FRAMES;
	param->max_decision_fm = MAX_DECISION_FRAMES;
	param->max_decision_fm_backup = param->max_decision_fm;
	param->wait_fm = WAIT_FRAMES;
	param->wait_time = WAIT_TIME;

	param->agl_h = 0;
	param->agl_v = 0;

	param->rotation_dir_h = 1;
	param->rotation_dir_v = 1;
	param->main_decision_dir_v = 1;

	param->mt_factor = 256;

	param->invalid_dis = INVALID_DISTANCE;
	param->undetected_num = 0;

	param->mt_handle = param;

	return param;
}

int NK_MT_destroy(void *mt_handle)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_destroy: mt_handle is NULL\n");
		return -1;
	}

	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_destroy: input mt_handle is error\n");
		return -1;
	}
	free(param);
	return 0;
}

int NK_MT_set_fps(void *mt_handle, short fps)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_fps: mt_handle is NULL\n");
		return -1;
	}

	if (fps <= 0)
	{
		printf("ak_mt_set_fps: The value of fps %d is negative, use 25 instead\n", fps);
		fps = 25;
	}

	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_fps: input mt_handle is error\n");
		return -1;
	}

	param->fps = fps;

	return 0;
}

int NK_MT_set_max_invalid_frames(void *mt_handle, unsigned short nFrames)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_max_invalid_frames: mt_handle is NULL\n");
		return -1;
	}

	if (nFrames > INVALID_FRAMES_CAP)
	{
		printf("ak_mt_set_max_invalid_frames: input %d is out of capacity, now use the max accessible value %d instead\n",
			nFrames, INVALID_FRAMES_CAP);
		nFrames = INVALID_FRAMES_CAP;
	}

	if (nFrames < DECISION_FRAMES_CAP)
	{
		printf("ak_mt_set_max_invalid_frames: input %d is too small, now use the min accessible value %d instead\n",
			nFrames, DECISION_FRAMES_CAP);
		nFrames = DECISION_FRAMES_CAP;
	}

	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_max_invalid_frames: input mt_handle is error\n");
		return -1;
	}
	param->max_invalid_fm = nFrames;
	return 0;
}

int NK_MT_set_max_decision_frames(void *mt_handle, unsigned short nFrames)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_max_decision_frames: mt_handle is NULL\n");
		return -1;
	}

	if (nFrames > DECISION_FRAMES_CAP)
	{
		printf("ak_mt_set_max_decision_frames: input %d is out of capacity, now use the max accessible value %d instead\n",
			nFrames, DECISION_FRAMES_CAP);
		nFrames = DECISION_FRAMES_CAP;
	}

	if (nFrames < 3)
	{
		printf("ak_mt_set_max_decision_frames: input %d is too small, now use the min accessible value 3 instead\n",
			nFrames);
		nFrames = 3;
	}

	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_max_decision_frames: input mt_handle is error\n");
		return -1;
	}
	param->max_decision_fm = nFrames;
	param->max_decision_fm_backup = param->max_decision_fm;

	return 0;
}

int NK_MT_set_wait_time(void *mt_handle, unsigned short msec)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_wait_time: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_wait_time: input mt_handle is error\n");
		return -1;
	}
	param->wait_time = msec;
	return 0;
}

int NK_MT_set_invalid_distance(void *mt_handle, unsigned char dis)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_invalid_distance: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_invalid_distance: input mt_handle is error\n");
		return -1;
	}
	param->invalid_dis = dis;
	return 0;
}

int NK_MT_set_camera_rotation_range(void *mt_handle, short min_agl_h, short max_agl_h,
	short min_agl_v, short max_agl_v)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_camera_rotation_range: mt_handle is NULL\n");
		return -1;
	}

	if (min_agl_h > max_agl_h)
	{
		min_agl_h = min_agl_h + max_agl_h;
		max_agl_h = min_agl_h - max_agl_h;
		min_agl_h = min_agl_h - max_agl_h;
	}

	if (min_agl_v > max_agl_v)
	{
		min_agl_v = min_agl_v + max_agl_v;
		max_agl_v = min_agl_v - max_agl_v;
		min_agl_v = min_agl_v - max_agl_v;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_camera_rotation_range: input mt_handle is error\n");
		return -1;
	}
	param->min_agl_h = min_agl_h;
	param->max_agl_h = max_agl_h;
	param->min_agl_v = min_agl_v;
	param->max_agl_v = max_agl_v;

	return 0;
}

int NK_MT_set_camera_init_angle(void * mt_handle, short init_agl_h, short init_agl_v)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_camera_init_angle: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_camera_init_angle: input mt_handle is error\n");
		return -1;
	}

	if (init_agl_h < param->min_agl_h)
	{
		init_agl_h = param->min_agl_h;
	}

	if (init_agl_h > param->max_agl_h)
	{
		init_agl_h = param->max_agl_h;
	}

	if (init_agl_v < param->min_agl_v)
	{
		init_agl_v = param->max_agl_v;
	}

	if (init_agl_v > param->max_agl_v)
	{
		init_agl_v = param->max_agl_v;
	}
	param->init_agl_h = init_agl_h;
	param->init_agl_v = init_agl_v;
	return 0;
}

int NK_MT_set_camera_rotation_factor(void *mt_handle, int factor)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_camera_rotation_factor: mt_handle is NULL\n");
		return -1;
	}

	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_camera_rotation_factor: input mt_handle is error\n");
		return -1;
	}
	if (factor == 0)
	{
		factor = 256;
	}
	param->mt_factor = factor;
	return 0;
}

int NK_MT_update_camera_angle(void *mt_handle, short agl_h, short agl_v)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_update_camera_angle: mt_handle is NULL\n");
		return -1;
	}

	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_update_camera_angle: input mt_handle is error\n");
		return -1;
	}

	if (agl_h < param->min_agl_h)
	{
		agl_h = param->min_agl_h;
	}

	if (agl_h > param->max_agl_h)
	{
		agl_h = param->max_agl_h;
	}

	if (agl_v < param->min_agl_v)
	{
		agl_v = param->max_agl_v;
	}

	if (agl_v > param->max_agl_v)
	{
		agl_v = param->max_agl_v;
	}
	param->current_angle_h = agl_h;
	param->current_angle_v = agl_v;

	return 0;
}

int NK_MT_open_camera_rotation_switch_v(void *mt_handle)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_open_camera_rotation_switch_v: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_open_camera_rotation_switch_v: input mt_handle is error\n");
		return -1;
	}
	param->rotate_v_enable = 1;
	return 0;
}

int NK_MT_close_camera_rotation_switch_v(void *mt_handle)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_close_camera_rotation_switch_v: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_close_camera_rotation_switch_v: input mt_handle is error\n");
		return -1;
	}
	param->rotate_v_enable = 0;
	return 0;
}

int NK_MT_reverse_rotation_direction_h(void *mt_handle)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_reverse_rotation_direction_h: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_reverse_rotation_direction_h: input mt_handle is error\n");
		return -1;
	}
	param->rotation_dir_h *= -1;
	return 0;
}

int NK_MT_reverse_rotation_direction_v(void *mt_handle)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_reverse_rotation_direction_v: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_reverse_rotation_direction_v: input mt_handle is error\n");
		return -1;
	}
	param->rotation_dir_v *= -1;
	return 0;
}

int NK_MT_reverse_main_decision_direction_v(void *mt_handle)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_reverse_main_decision_direction_v: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_reverse_main_decision_direction_v: input mt_handle is error\n");
		return -1;
	}
	param->main_decision_dir_v *= -1;
	return 0;
}

int NK_MT_set_motion_region_params(void *mt_handle, short len, short valid_size_min,  short valid_size_max,
	short boundary_size_h, short boundary_size_v)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_set_motion_region_params: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_set_motion_region_params: input mt_handle is error\n");
		return -1;
	}
	if (len < 1 || len > MT_H_SIZE)
	{
		printf("ak_mt_set_motion_region_params: input %d is out of range ,the avaliable value of parameter len is 1 to %d\n", len , MT_H_SIZE);
		return -1;
	}
	if (valid_size_min > valid_size_max)
	{
		valid_size_min = valid_size_min + valid_size_max;
		valid_size_max = valid_size_min - valid_size_max;
		valid_size_min = valid_size_min - valid_size_max;
	}
	if (valid_size_max < 1)
	{
		valid_size_max = 1;
	}
	if (boundary_size_h < 0)
	{
		boundary_size_h *= -1;
	}
	if (boundary_size_h*2 > MT_H_SIZE)
	{
		boundary_size_h = MT_H_SIZE/2;
	}
	if (boundary_size_v < 0)
	{
		boundary_size_v *= -1;
	}
	if (boundary_size_v*2 > len)
	{
		boundary_size_v = len/2;
	}
	param->size_min = valid_size_min;
	param->size_max = valid_size_max;
	param->boundary_size_h = boundary_size_h;
	param->boundary_size_v = boundary_size_v;
	return 0;
}

int NK_MT_wait_camera_rotation(void *mt_handle)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_wait_camera_rotation: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_wait_camera_rotation: input mt_handle is error\n");
		return -1;
	}
	mt_reset_tracking_param(param);
	param->mt_enable = 0;
	return 0;
}

int NK_MT_TurnMulti(void *mt_handle, int nMulti)
{
	if (NULL == mt_handle)
	{
		printf("ak_mt_wait_camera_rotation: mt_handle is NULL\n");
		return -1;
	}
	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
	if (mt_handle != param->mt_handle)
	{
		printf("ak_mt_wait_camera_rotation: input mt_handle is error\n");
		return -1;
	}
	param->nMulti = nMulti;
	if(nMulti >= 2)
	{
		////
		param->boundary_size_h = param->boundary_size_h + nMulti/2;  ////boundary_size_h:7,10
		if(param->boundary_size_h > 10)
		{
			param->boundary_size_h = 10;
		}
	}
	return 0;
}

int NK_MT_tracking(void *mt_handle, short len, MT_RECTANGLE *rect, MT_POINT *rt_angle)
{
    if (mt_handle == NULL || rect == NULL || rt_angle == NULL)
        return -1;

    TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;

    // Update invalid_rect buffer safely
    if (param->invalid_rect_num < INVALID_FRAMES_CAP)
    {
        mt_member_copy(&param->invalid_rect[param->invalid_rect_num], rect);
        param->invalid_rect_num++;
    }
    else
    {
        // Optional: shift array or discard
        memmove(&param->invalid_rect[0], &param->invalid_rect[1],
                sizeof(MT_RECTANGLE) * (INVALID_FRAMES_CAP - 1));
        mt_member_copy(&param->invalid_rect[INVALID_FRAMES_CAP - 1], rect);
    }

    rt_angle->px = 0; // Placeholder logic
    rt_angle->py = mt_get_rotation_angle(param, len);

    return 0;
}

// int NK_MT_tracking(void *mt_handle, short len, MT_RECTANGLE *rect,MT_POINT *rt_angle)
// {
// 	if (NULL == mt_handle)
// 	{
// 		printf("ak_mt_tracking: mt_handle is NULL\n");
// 		return -1;
// 	}

// 	if (NULL == rt_angle)
// 	{
// 		printf("ak_mt_tracking: rt_angle pointer is NULL\n");
// 		return -1;
// 	}

// 	if (len < 1)
// 	{
// 		len = 1;
// 	}

// 	if (len > MT_H_SIZE)
// 	{
// 		len = MT_H_SIZE;
// 	}

// 	TRACKING_PARAM *param = (TRACKING_PARAM *)mt_handle;
// 	if (mt_handle != param->mt_handle)
// 	{
// 		printf("ak_mt_tracking: input mt_handle is error\n");
// 		return -1;
// 	}

// 	rt_angle->px = 0;
// 	rt_angle->py = 0;

// 	/* camera rotation is completed, so motion tracking is allowed */
// 	if (1 == param->mt_enable)
// 	{
// 		int ret = 0;
// 		if (rect->width && rect->height
// 			&& (rect->width*rect->height>=param->size_min) && (rect->width*rect->height<=param->size_max))
// 			ret = 1;

// 		if (1 == ret)  // motion region is detected
// 		{
// 			MT_POINT distance = {0};
// 			ret = mt_mrd_Isoutofcenter(param, rect, &distance, len,
// 				param->boundary_size_h, param->boundary_size_v);
// 			if (1 == ret) // motion region is out of video frame center
// 			{
// 				param->valid_rect_num_v = 0;
// 				param->decision_enalbe = 1; // motion region change switch is open

// 				/* record  valid motion region and corresponding count */
// 				if (distance.px > 0)
// 				{
// 					if (param->valid_rect_right_num > 0)
// 					{
// 						param->valid_rect_right_num = 0;
// 						param->valid_rect_num = 0;
// 					}

// 					param->valid_rect_left_num += 1;
// 				}
// 				else if (distance.px < 0)
// 				{
// 					if (param->valid_rect_left_num > 0)
// 					{
// 						param->valid_rect_left_num = 0;
// 						param->valid_rect_num = 0;
// 					}

// 					param->valid_rect_right_num += 1;
// 				}

// 				mt_member_copy(&param->valid_rect[param->valid_rect_num], rect);
// 				param->valid_rect_num += 1;

// 				ret = mt_get_rotation_angle(param, len);
// 				/* determine the rotation direction */
// 				// max_decision_frame is accessible or motion region is ready to leave certain areas
// 				if (1 == ret)
// 				{
// 					short rotate_angle_h = 0;   // unsigned short will cause 0-n>0
// 					short rotate_angle_v = 0;

// 					if ((param->valid_rect_left_num>param->valid_rect_right_num)
// 						&& (param->valid_rect_left_num>param->valid_rect_center_num))
// 					{
// 						rt_angle->px = param->rotation_dir_h;
// 					}
// 					if ((param->valid_rect_right_num>param->valid_rect_left_num)
// 						&& (param->valid_rect_right_num>param->valid_rect_center_num))
// 					{
// 						rt_angle->px = -1*param->rotation_dir_h;
// 					}
// 					rotate_angle_h = param->current_angle_h + rt_angle->px*param->agl_h;
// 					rotate_angle_v = param->current_angle_v + param->rotation_dir_v * param->agl_v;

// 					if (rotate_angle_h < param->min_agl_h)
// 					{
// 						rotate_angle_h = param->min_agl_h;
// 					}
// 					if (rotate_angle_h > param->max_agl_h)
// 					{
// 						rotate_angle_h = param->max_agl_h;
// 					}
// 					if (rotate_angle_v < param->min_agl_v)
// 					{
// 						rotate_angle_v = param->min_agl_v;
// 					}
// 					if (rotate_angle_v > param->max_agl_v)
// 					{
// 						rotate_angle_v = param->max_agl_v;
// 					}
// 					rt_angle->px = rotate_angle_h;
// 					rt_angle->py = rotate_angle_v;

// 					/* if  vertical rotation are forbidden, rotate camera in horizontal direction only */
// 					if (0 == param->rotate_v_enable)
// 						rt_angle->py = param->current_angle_v;
// 					if (0 == param->rotate_h_enable)
// 						rt_angle->px = param->current_angle_h;
// 					if ((rt_angle->px - param->current_angle_h)
// 						|| (rt_angle->py - param->current_angle_v))
// 					{
// 						//printf("camera is ready to track motion region!\n");
// 						mt_reset_tracking_param(param);
// 						if (param->max_decision_fm == param->max_decision_fm_backup)
// 						{
// 							param->max_decision_fm = param->max_decision_fm - 2;
// 						}

// 						//printf("inner output, angle_h: %d, angle_v: %d\n", rt_angle->px, rt_angle->py);
// 						return 1;
// 					}
// 					else
// 					{
// 						//printf("fake out of center\n");
// 						param->decision_enalbe = 0;
// 						param->valid_rect_num = 0;
// 						param->valid_rect_left_num = 0;
// 						param->valid_rect_right_num = 0;
// 						param->valid_rect_botoom_num = 0;
// 						param->valid_rect_top_num = 0;
// 						param->valid_rect_center_num = 0;
// 						return 0;
// 					}
// 				}
// 			}
// 			/* if motion region is not out of video frame center, do which follows */
// 			else
// 			{
// 				/* if vertical rotation switch is opened, do motion tracking in vertical direction */
// 				if (1 == param->rotate_v_enable)
// 				{
// 					int i = 0;
// 					int weight[DECISION_FRAMES_CAP_V] = {0};
// 					weight[0] = 2;
// 					MT_RECTANGLE tmp_rect = {{0}};
// 					mt_member_copy(&param->valid_rect_v[param->valid_rect_num_v], rect);
// 					param->valid_rect_num_v += 1;
// 					if (param->valid_rect_num_v >= DECISION_FRAMES_CAP_V)
// 					{
// 						int t_py = 0;
// 						int t_height = 0; // if use MT_RECTANGLE originally, the value will overflow
// 						tmp_rect.pt.py = rect->pt.py;
// 						tmp_rect.height = rect->height;
// 						ret = mt_get_rotation_angle_v(param, 18, &tmp_rect);
// 						if (ret)
// 						{
// 							rt_angle->px = param->current_angle_h;
// 							rt_angle->py = param->current_angle_v + param->rotation_dir_v * param->agl_v;
// 							if (rt_angle->py < param->min_agl_v)
// 							{
// 								rt_angle->py = param->min_agl_v;
// 							}
// 							if (rt_angle->py > param->max_agl_v)
// 							{
// 								rt_angle->py = param->max_agl_v;
// 							}
// 							if (rt_angle->py - param->current_angle_v)
// 							{
// 								mt_reset_tracking_param(param);
// 								return 1;
// 							}
// 						}
// 						param->valid_rect_num_v = 0;
// 					}
// 				}

// 				/* once motion region change switch opened, motion region which is not out of center is also recorded */
// 				if (1 == param->decision_enalbe)
// 				{
// 					param->decision_enalbe = 0;
// 					param->valid_rect_num = 0;
// 					param->valid_rect_left_num = 0;
// 					param->valid_rect_right_num = 0;
// 					param->valid_rect_botoom_num = 0;
// 					param->valid_rect_top_num = 0;
// 					param->undetected_num = 0;
// 				}
// 				/* if invalid motion region has not been detected, record the first invalid motion region */
// 				if (param->invalid_rect_num == 0)
// 				{
// 					mt_member_copy(&param->invalid_rect[param->invalid_rect_num], rect);
// 					param->invalid_rect_num += 1;
// 				}
// 				/* calculate the max distance between recorded invalid motion region,
// 				once the value is greater than given threshold, recorded invalid motion region count is reset to zero */
// 				else
// 				{
// 					mt_tracking_max_distance(param, rect);
// 					mt_member_copy(&param->invalid_rect[param->invalid_rect_num], rect);
// 					param->invalid_rect_num += 1;
// 					if (param->current_max_invalid_rect_dis > param->invalid_dis)
// 					{
// 						//printf("valid distance is accessible, invalid rects is reset\n");
// 						param->invalid_rect_num = 0;
// 						param->current_max_invalid_rect_dis = 0;
// 					}
// 				}

// 				/* once invalid motion region count is greater than given threshold, camera and tracking parameters are reset*/
// 				if (param->invalid_rect_num >= param->max_invalid_fm)
// 				{
// 					rt_angle->px = param->init_agl_h;
// 					rt_angle->py = param->init_agl_v;
// 					mt_reset_tracking_param(param);

// 					if (param->max_decision_fm != param->max_decision_fm_backup)
// 					{
// 						param->max_decision_fm = param->max_decision_fm_backup;
// 					}

// 					if ((param->current_angle_h!=param->init_agl_h) || (param->current_angle_v!=param->init_agl_v))
// 					{
// 						return 2;
// 					}
// 					else
// 					{
// 						return 0;
// 					}
// 				}
// 			}
// 		}

// 		/* motion region is not deteted, so increase the count of invalid motion region */
// 		else
// 		{
// 			param->valid_rect_num_v = 0;

// 			if (1 == param->decision_enalbe)
// 			{
// 				if (param->undetected_num < 2 * param->max_decision_fm)
// 				{
// 					param->undetected_num++;
// 				}
// 				else
// 				{
// 					param->decision_enalbe = 0;
// 					param->valid_rect_num = 0;
// 					param->valid_rect_left_num = 0;
// 					param->valid_rect_right_num = 0;
// 					param->valid_rect_botoom_num = 0;
// 					param->valid_rect_top_num = 0;
// 					param->undetected_num = 0;
// 				}
// 			}

// 			mt_member_copy(&param->invalid_rect[param->invalid_rect_num], rect);
// 			param->invalid_rect_num += 1;
// 		    if (param->invalid_rect_num >= param->max_invalid_fm)
// 			{
// 				rt_angle->px = param->init_agl_h;
// 				rt_angle->py = param->init_agl_v;
// 				mt_reset_tracking_param(param);

// 				if (param->max_decision_fm != param->max_decision_fm_backup)
// 				{
// 					param->max_decision_fm = param->max_decision_fm_backup;
// 				}

// 				if ((param->current_angle_h!=param->init_agl_h) || (param->current_angle_v!=param->init_agl_v))
// 				{
// 					return 2;
// 				}
// 				else
// 				{
// 					return 0;
// 				}
// 			}
// 		}
// 	}
// 	else    // wait for camera rotation
// 	{
// 		usleep(param->wait_time*1000);
// 		param->mt_enable = 1;
// 	}
// 	return 0;
// }
