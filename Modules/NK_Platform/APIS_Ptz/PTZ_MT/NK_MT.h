#ifndef _NK_MT_H_
#define _NK_MT_H_

#include "NK_Export.h"

#define MT_LIB_VERSION	"MT Lib V1.0.09" 

typedef struct
{
    short px;
	short py;
}MT_POINT;

typedef struct
{
	MT_POINT pt;    // center coordinate of motion region
	signed char width;
	signed char height;
}MT_RECTANGLE;

#define FILTER_BIG_DEFAULT      12000     // default threshold that roughly detects motion region 
#define FILTER_SMALL_DEFAULT    6000      // default threshold that expands rough detection result

#define MAX_INVALID_FRAMES      200       // max frames to determine whether motion is invalid or not     
#define MAX_DECISION_FRAMES     3         // max frames to determine the position of largest size motion region
#define INVALID_FRAMES_CAP      400       // max frames to determine whether motion is invalid or not     
#define DECISION_FRAMES_CAP     20        // max frames to determine the position of largest size motion region
#define WAIT_FRAMES             20        // frames without motion region detection while camera rotates
#define WAIT_TIME               500       // waiting time for rotation

#define ANGLE_H                 30        // rotate angle in horizontal direction
#define ANGLE_V                 10        // rotate angle in vertical direction

#define MIN_ANGLE_H             0         // min access angle of camera in horizontal direction
#define MAX_ANGLE_H             350       // max access angle of camera in horizontal direction
#define MIN_ANGLE_V             0         // min access angle of camera in vertical direction
#define MAX_ANGLE_V             130       // max access angle of camera in vertical direction
#define DECISION_FRAMES_CAP_V   1         // max valid frames in vertical direction

#define INVALID_DISTANCE        8         // distance threshold to separate valid motion and invalid motion

typedef struct TRACKING_PARAM_STRU
{
	void *mt_handle;
	MT_RECTANGLE valid_rect_v[DECISION_FRAMES_CAP_V];
	unsigned char valid_rect_num_v;
	MT_RECTANGLE invalid_rect[INVALID_FRAMES_CAP];	 // invalid motion region 
	MT_RECTANGLE valid_rect[DECISION_FRAMES_CAP];   // valid motion region
	short invalid_rect_num;                      // invalid motion region count
	unsigned char valid_rect_num;                                 // valid motion region count
	unsigned char valid_rect_left_index[DECISION_FRAMES_CAP];     // valid motion region on the left 
	unsigned char valid_rect_left_num;                            // the count of valid motion region on the left 
	unsigned char valid_rect_right_index[DECISION_FRAMES_CAP];    // valid motion region on the right 
	unsigned char valid_rect_right_num;                           // the count of valid motion region on the right
	unsigned char valid_rect_botoom_index[DECISION_FRAMES_CAP];   // valid motion region on the botoom 
	unsigned char valid_rect_botoom_num;                          // the count of valid motion region on the botoom
	unsigned char valid_rect_top_index[DECISION_FRAMES_CAP];      // valid motion region on the top 
	unsigned char valid_rect_top_num;                             // the count of valid motion region on the top 
	unsigned char valid_rect_center_index[DECISION_FRAMES_CAP];   // valid motion region in the center 
	unsigned char valid_rect_center_num;                          // the count of valid motion region in the center
	short current_angle_h;     // current angle of camera  in horizontal direction    
	short current_angle_v;     // current angle of camera in vertical direction
	unsigned char current_max_invalid_rect_dis;   // current max distance between invalid motion region

	short fps;      // encode frames per second
	short size_min; // min and max size of valid motion region 
	short size_max;
	short boundary_size_h;  // horizontal and vertical distance between center region and video frame boundary
	short boundary_size_v;    
	signed char mt_enable;        // motion region detection switch
	signed char decision_enalbe;   // motion region changing switch
	signed char rotate_h_enable;   // camera horizontal rotation switch
	signed char rotate_v_enable;   // camera vertical rotation switch

	unsigned short max_invalid_fm;  // max frames to determine whether motion is invalid or not     
	unsigned char max_decision_fm;  // max frames to determine the position of largest size motion region
	unsigned char max_decision_fm_backup; // backup of max frames to determine the position of largest size motion region
	unsigned char wait_fm;          // frames without motion region detection while camera rotates
	unsigned short wait_time;        // waiting time for rotation
	
	short agl_h;  // rotate angle in horizontal direction
	short agl_v;  // rotate angle in vertical direction

	short rotation_dir_h; // camera rotation direction in horizontal and vertical direction
	short rotation_dir_v;
	short init_agl_h; // init camera angle position
	short init_agl_v;
	short min_agl_h;  // min accessible angle of camera in horizontal direction
	short max_agl_h;  // max accessible angle of camera in horizontal direction
	short min_agl_v;  // min accessible angle of camera in vertical direction
	short max_agl_v;  // max accessible angle of camera in vertical direction
	int mt_factor; // camera rotation factor
	short undetected_num; // undetected_num while making decision
	signed char main_decision_dir_v; // main decision direction in vertical direction

	unsigned char invalid_dis; // distance threshold to separate valid motion and invalid motion
	int nMulti;
}TRACKING_PARAM;

/**
 * NK_MT_init - init motion tracking parameters
 * return: motion tracking parameter handle
 * notes:
 */
void *NK_MT_init(void);

/**
 * NK_MT_destroy - release motion tracking parameter handle
 * @mt_handle[IN]: motion tracking parameter handle
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_destroy(void *mt_handle);

/**
 * NK_MT_set_fps - set encode frames per second
 * @mt_handle[IN]: motion tracking parameter handle
 * @fps[IN]: encode frames per second
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_fps(void *mt_handle, short fps);

/**
 * NK_MT_set_max_invalid_frames - set max frames to determine invalid motion
 * @mt_handle[IN]: motion tracking parameter handle
 * @nFrames[IN]: max frames to determine invalid motion
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_max_invalid_frames(void *mt_handle, unsigned short nFrames);

/**
 * NK_MT_set_max_decision_frames - set max frames to determine camera rotation
 * @mt_handle[IN]: motion tracking parameter handle
 * @nFrames[IN]: max frames to determine camera rotation
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_max_decision_frames(void *mt_handle, unsigned short nFrames);

/**
 * NK_MT_set_wait_time - set waiting time for camera rotation 
 * @mt_handle[IN]: motion tracking parameter handle
 * @msec[IN]: milliseconds to wait camera rotation 
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_wait_time(void *mt_handle, unsigned short msec);

/**
 * NK_MT_set_invalid_distance - set distance to seperate invalid and valid motion
 * @mt_handle[IN]: motion tracking parameter handle
 * @dis[IN]: distance to seperate invalid and valid motion 
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_invalid_distance(void *mt_handle, unsigned char dis);

/**
 * NK_MT_set_camera_rotation_range - set camera accessible rotation angle
 * @mt_handle[IN]: motion tracking parameter handle
 * @min_agl_h[IN]: min accessible angle of camera in horizontal direction
 * @max_agl_h[IN]: max accessible angle of camera in horizontal direction
 * @min_agl_v[IN]: min accessible angle of camera in vertical direction
 * @max_agl_v[IN]: max accessible angle of camera in vertical direction
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_camera_rotation_range(void *mt_handle, short min_agl_h, short max_agl_h,
	short min_agl_v, short max_agl_v);

/**
 * NK_MT_set_camera_init_angle - set camera init angle
 * @mt_handle[IN]: motion tracking parameter handle
 * @init_agl_h[IN]: init camera angle in horizontal direction
 * @init_agl_v[IN]: init camera angle in vertical direction
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_camera_init_angle(void *mt_handle, short init_agl_h, short init_agl_v);

/**
 * NK_MT_set_camera_rotation_factor - set camera rotation factor
 * @mt_handle[IN]: motion tracking parameter handle
 * @factor[IN]: camera rotation factor
 * return: 0 on success; -1 on failed
 * notes: if offset caused by motion speed isn't essential, set the input parameter factor = x(x is a negative number, example -1) 
 */
int NK_MT_set_camera_rotation_factor(void *mt_handle, int factor);

/**
 * NK_MT_update_camera_angle - update current camera direction angle
 * @mt_handle[IN]: motion tracking parameter handle
 * @agl_h[IN]: current camera angle in horizontal direction
 * @agl_v[IN]: current camera angle in vertical direction
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_update_camera_angle(void *mt_handle, short agl_h, short agl_v);

/**
 * NK_MT_open_camera_rotation_switch_v - open camera rotation switch in vertical direction
 * @mt_handle[IN]: motion tracking parameter handle
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_open_camera_rotation_switch_v(void *mt_handle);

/**
 * NK_MT_close_camera_rotation_switch_v - close camera rotation switch in vertical direction
 * @mt_handle[IN]: motion tracking parameter handle
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_close_camera_rotation_switch_v(void *mt_handle);

/**
 * NK_MT_reverse_rotation_direction_h - reverse camera rotation direction in horizontal direction
 * @mt_handle[IN]: motion tracking parameter handle
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_reverse_rotation_direction_h(void *mt_handle);

/**
 * NK_MT_reverse_rotation_direction_v - reverse camera rotation direction in vertical direction
 * @mt_handle[IN]: motion tracking parameter handle
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_reverse_rotation_direction_v(void *mt_handle);

/**
 * NK_MT_reverse_main_decision_direction_v - reverse main decision direction in vertical direction
 * @mt_handle[IN]: motion tracking parameter handle
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_reverse_main_decision_direction_v(void *mt_handle);

/**
 * NK_MT_set_params - set motion tracking parameters from outer input
 * @mt_handle[IN]: motion tracking parameter handle
 * @len[IN]: VPSS_MD_DIMENSION in vertical direction
 * @valid_size_min[IN]: min size of valid motion region
 * @valid_size_max[IN]: max size of valid motion region
 * @center_size_h[IN]: horizontal size of video frame center
 * @center_size_v[IN]: vertical size of video frame center
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_set_motion_region_params(void *mt_handle, short len, short valid_size_min,  short valid_size_max,
	short boundary_size_h, short boundary_size_v);

/**
 * NK_MT_wait_camera_rotation - wait camera rotation
 * @mt_handle[IN]: motion tracking parameter handle
 * return: 0 on success; -1 on failed
 * notes:
 */
int NK_MT_wait_camera_rotation(void *mt_handle);

/**
 * NK_MT_tracking - track the desired motion region
 * @mt_handle[IN]: motion tracking parameter handle
 * @len[IN]: VPSS_MD_DIMENSION in vertical direction
 * @rect[IN]: rectangle box of the largest motion region
 * @rt_angle[OUT]: absolute rotation angel in horizontal and vertical direction
 * return: 0 need no rotation; 1 need rotation; 2 need rotation and reset to inital position, -1 param error, no effect
 * notes:
 */
int NK_MT_tracking(void *mt_handle, short len, MT_RECTANGLE *rect, MT_POINT *rt_angle);

int NK_MT_TurnMulti(void *mt_handle, int nMulti);

#endif
