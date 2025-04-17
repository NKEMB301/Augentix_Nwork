#ifndef _PLAT_MOTOR_H_
#define _PLAT_MOTOR_H_

#include "NK_Export.h"
#include "motor_drv.h"

#define PTZ_NAME					"[PTZ]"
#define AF_NAME						"[AF]"
#define MOTOR_NAME					"[MOTOR]"

#if 0

#define PTZ_DEBUG(fmt, ...)			NK_ERROR("%s: " fmt, PTZ_NAME, ##__VA_ARGS__)
#define AF_DEBUG(fmt, ...)			NK_ERROR("%s: " fmt, AF_NAME, ##__VA_ARGS__)
#define MOTOR_DEBUG(fmt, ...)		NK_ERROR("%s: " fmt, MOTOR_NAME, ##__VA_ARGS__)
#define MOTOR_ASSERT(exp)			NK_ASSERT(exp)

#else

#define PTZ_DEBUG(fmt, ...)
#define AF_DEBUG(fmt, ...)
#define MOTOR_DEBUG(fmt, ...)
#define MOTOR_ASSERT(exp)

#endif

#define PTZ_INFO(fmt, ...)			NK_INFO("%s: " fmt, PTZ_NAME, ##__VA_ARGS__)
#define PTZ_ERROR(fmt, ...)			NK_ERROR("%s: " fmt, PTZ_NAME, ##__VA_ARGS__)
#define AF_INFO(fmt, ...)			NK_INFO("%s: " fmt, AF_NAME, ##__VA_ARGS__)
#define AF_ERROR(fmt, ...)			NK_ERROR("%s: " fmt, AF_NAME, ##__VA_ARGS__)
#define MOTOR_INFO(fmt, ...)		NK_INFO("%s: " fmt, MOTOR_NAME, ##__VA_ARGS__)
#define MOTOR_ERROR(fmt, ...)		NK_ERROR("%s: " fmt, MOTOR_NAME, ##__VA_ARGS__)

enum ptz_device {
	PTZ_DEV_H = 0,      /* Horizontal(left, right) */
	PTZ_DEV_V,          /* Vertical(up, down) */
	PTZ_DEV_NUM         /* number of deivce */
};

enum ptz_turn_direction {
    PTZ_TURN_RESERVED = 0x00,
	PTZ_TURN_LEFT,
	PTZ_TURN_RIGHT,
	PTZ_TURN_UP,
	PTZ_TURN_DOWN
};

enum ptz_feedback_pin {
	PTZ_FEEDBACK_PIN_NONE = 0,
	PTZ_FEEDBACK_PIN_EXIST
};


/**
 * plat_ptz_open - init ptz, open motor device
 * return: 0 success; -1 failed
 */
int plat_ptz_open(void);

int plat_af_open(void);
/**
 * plat_ptz_check_self - motor check it self
 * @pin_type[IN]: feedback pin type in 'enum ptz_feedback_pin'
 * return: 0 success; -1 failed
 */
int plat_ptz_check_self(enum ptz_feedback_pin pin_type);
int plat_ptz_check_VHself(int Chan);

int plat_af_check_self(int FMax, int ZMax);

int plat_ptz_set_beat(int beat);
int plat_af_set_beat(int beat);

int plat_ptz_set_degree(int hMax, int vMax,int hSteps,int vSteps,int hCurSteps,int vCurSteps,int BootUpPTSelfCheck);

int plat_ptz_turn_oem(int vTurn, int hTurn);
int plat_af_set_oem(int ZoomOem, int FocusOem);
/**
 * plat_ptz_get_degree - get motor horizontal and vertical degree
 * @h_degre[IN]: absolute degree of horizontal
 * @v_degree[IN]: absolute degree of vertical
 * return: 0 success; -1 failed
 */
int plat_ptz_get_degree(int *h_degree, int *v_degree);

/**
 * plat_af_get_pos - get focus postion
 * @pos[OUT]: postion for FOCUS in steps
 * return: 0 success; -1 failed
 */
int plat_af_focus_get_pos(int *pos);
int plat_af_zoom_get_pos(int *pos);
int plat_af_focus_get_limit(int *limit);
int plat_af_zoom_get_limit(int *limit);

/**
 * plat_ptz_turn: command motor to turn to the relative position
 * @direct[IN]: ptz turn direction, [left,right,up,down]
 * @degree[IN]: relative degree of horizontal or vertical to current position
 * return: 0 success; -1 failed
 * note: degree of one circle is 360.
 */
int plat_ptz_turn(enum ptz_turn_direction direct, int degree);
int plat_ptz_turn_async(enum ptz_turn_direction direct, int degree);

int plat_af_focus_turn(enum af_focus_direction dir, int steps);

int plat_af_zoom_turn(enum af_zoom_direction dir, int steps);

/**
 * plat_ptz_turn_to_pos: command motor to turn to the object position
 * @left_degree[IN]:  absolute degree at  horizontal
 * @up_degree[IN]:  absolute degree of horizontal or vertical to start position
 * return: 0 success, -1 failed
 * note: degree of one circle is 360.
 */
int plat_ptz_turn_to_pos(int left_degree, int up_degree);
int plat_ptz_turn_to_pos_async(int left_degree, int up_degree);

int plat_ptz_turn_to_step(enum ptz_turn_direction direct, int step);

int plat_af_focus_turn_to_pos(int pos);
int plat_af_zoom_turn_to_pos(int pos);

int plat_motor_chan_get_pos(int chan, int *pos);
int plat_motor_chan_set_pos(int chan, int pos);

/**
 * plat_ptz_turn_stop: command motor to stop
 * @direct[IN]: ptz turn direction, [left,right,up,down]
 * return: 0 success, -1 failed
 */
int plat_ptz_turn_stop(enum ptz_turn_direction direct);

int plat_af_focus_stop(void);
int plat_af_zoom_stop(void);

/**
 * plat_ptz_set_speed: set appointed motor speed.
 * return: 0 success, -1 failed
 */
int plat_ptz_set_speed(enum ptz_device chan, int angle_speed);

/**
 * plat_af_set_speed: set speed for AF.
 * @speed_hz[IN]: speed frequency in steps.
 * return: 0 success, -1 failed
 */
//int plat_af_set_speed(int speed_hz);
int plat_af_focus_set_speed(int speed_hz);
int plat_af_zoom_set_speed(int speed_hz);

int plat_ptz_set_speed_ex(enum ptz_device chan, int hz_speed);

/**
 * plat_ptz_close - close motor, release motor resource
 * return: 0 success, -1 failed
 */
int plat_ptz_close(void);

int plat_af_close(void);

int plat_ptz_wait_idle(void);
int plat_af_wait_idle(void);
int plat_af_focus_wait_idle(void);
int plat_af_zoom_wait_idle(void);

#endif
