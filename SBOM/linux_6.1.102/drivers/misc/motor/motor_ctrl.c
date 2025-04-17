#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <string.h>
#include <errno.h>
#include "motor_drv.h"

#define APP_NAME	"motor_ctrl"

enum MOTOR_ACTION {
	ACTION_NONE = 0,
	ACTION_CONFIG,
	ACTION_INIT,
	ACTION_START,
	ACTION_TURN_TO,
	ACTION_STOP,
};

void usage(void)
{
	printf("usage: %s CHANNEL ACTION [ARGUMENT]\n", APP_NAME);
	printf("      CHANNEL: 0-3\n");
	printf("      ACTION: config | init | start | turnto | query | stop\n");
	printf("      ARGUMENT: config -> beat [BEAT] | speed [SPEED_HZ] | max_steps [MAX_STEPS] | oem [0/1]\n");
	printf("                get_param\n");
	printf("                init\n");
	printf("                start -> STEPS\n");
	printf("                back_forward_test STEPS CYCLES DELAY(ms)\n");
	printf("                turnto -> POSITION\n");
	printf("                query\n");
	printf("                stop\n");
	exit(0);
}

void wait_for_action_complete(int motor_fd, int chan)
{
	int ret;
	motor_status status;

	status.chan = chan;
	while (1) {
		ret = ioctl(motor_fd, MOTOR_GET_STATUS, &status);
		if (ret < 0) {
			fprintf(stderr, "%s: ioctl failed, cmd = MOTOR_GET_STATUS, chan = %d.\n", strerror(errno), chan);
			exit(-1);
		}
		if (status.state == MOTOR_STATE_READY)
			break;
	}
}

int motor_get_status(int motor_fd, int chan)
{
	int ret;

	motor_status status;
	status.chan = chan;

	ret = ioctl(motor_fd, MOTOR_GET_STATUS, &status);
	if (ret < 0) {
		fprintf(stderr, "%s: ioctl failed, cmd = MOTOR_GET_STATUS, chan = %d.\n", strerror(errno), chan);
		exit(-1);
	}
	return status.state;
}

int motor_get_position(int motor_fd, int chan)
{
	motor_param param;

	param.chan = chan;

	if (ioctl(motor_fd, MOTOR_GET_PARAM, &param) < 0)
		return -1;

	return param.cur_pos;
}

/* motor need init at the first time */
bool motor_need_init(int motor_fd, int chan)
{
	return motor_get_status(motor_fd, chan) == MOTOR_STATE_UNREADY;
}

void motor_init(int motor_fd, int chan)
{
	int ret;
	ret = ioctl(motor_fd, MOTOR_INIT, chan);
	if (ret < 0) {
		fprintf(stderr, "%s: ioctl failed, cmd = MOTOR_INIT, chan = %d.\n", strerror(errno), chan);
		exit(-1);
	}
}

void motor_move(int motor_fd, int chan, int direction, int steps)
{
	int ret;
	motor_task task;

	task.chan = chan;
	task.direction = direction;
	task.steps = steps;
	ret = ioctl(motor_fd, MOTOR_START, &task);
	if (ret < 0) {
		fprintf(stderr, "%s: ioctl failed, cmd = MOTOR_START, chan = %d.\n", strerror(errno), chan);
		exit(-1);
	}

}

void motor_stop(int motor_fd, int chan)
{
	ioctl(motor_fd, MOTOR_STOP, chan);
}

void motor_continue(int motor_fd, int chan)
{
	ioctl(motor_fd, MOTOR_CONTINUE, chan);
}

int main(int argc, char *argv[])
{
	int chan;
	int motor_fd;
	int i, ret;

	/* parse arguments, get which channel to control */
	if (argc < 3)
		usage();

	chan = strtoul(argv[1], NULL, 10);
	if (!motor_chan_valid(chan)) {
		fprintf(stderr, "bad chan: %d\n", chan);
		return -1;
	}

	motor_fd = open("/dev/motor", O_RDWR);
	if (motor_fd == -1) {
		fprintf(stderr, "%s: open /dev/motor failed.\n", strerror(errno));
		return -1;
	}

	if (!strcmp(argv[2], "config")) {
		motor_param param;

		param.chan = chan;
		if ((ret = ioctl(motor_fd, MOTOR_GET_PARAM, &param)) < 0) {
			fprintf(stderr, "MOTOR_GET_PARAM failed\n");
			exit(-1);
		}
		printf("MOTOR_GET_PARAM: chan = %d, beat = %d, oem = %d, hz = %d, max_steps = %d, cur_pos = %d\n", param.chan, param.beat, param.oem, param.hz, param.max_steps, param.cur_pos);
		for (i = 3; i < argc; ++i) {
			if (!strcmp(argv[i], "beat") && i + 1 < argc) {
				i++;
				param.beat = strtoul(argv[i], NULL, 10);
				if (!motor_beat_valid(param.beat))
					goto error_out;
			}
			else if(!strcmp(argv[i], "speed") && i + 1 < argc) {
				i++;
				param.hz= strtoul(argv[i], NULL, 10);
				if (!motor_speed_valid(param.hz))
					goto error_out;
			}
			else if(!strcmp(argv[i], "oem") && i + 1 < argc) {
				i++;
				param.oem = strtoul(argv[i], NULL, 10);
			}
			else if (!strcmp(argv[i], "max_steps") && i + 1 < argc) {
				i++;
				param.max_steps = strtoul(argv[i], NULL, 10);
			}
			else if (!strcmp(argv[i], "cur_pos") && i + 1 < argc) {
				i++;
				param.cur_pos = strtoul(argv[i], NULL, 10);
			}
			else
				usage();
		}
		printf("MOTOR_SET_PARAM: chan = %d, beat = %d, oem = %d, hz = %d, max_steps = %d, cur_pos = %d\n", param.chan, param.beat, param.oem, param.hz, param.max_steps, param.cur_pos);
		if ((ret = ioctl(motor_fd, MOTOR_SET_PARAM, &param)) < 0)
			fprintf(stderr, "MOTOR_SET_PARAM failed, ret = %d\n", ret);
	}
	else if(!strcmp(argv[2], "get_param")) {
		motor_param param;

		param.chan = chan;
		if ((ret = ioctl(motor_fd, MOTOR_GET_PARAM, &param)) < 0) {
			fprintf(stderr, "MOTOR_GET_PARAM failed\n");
			exit(-1);
		}
		printf("MOTOR_GET_PARAM: chan = %d, beat = %d, oem = %d, hz = %d, max_steps = %d, cur_pos = %d\n", param.chan, param.beat, param.oem, param.hz, param.max_steps, param.cur_pos);
	}
	else if(!strcmp(argv[2], "init")) {
		int wait = 1;
		motor_init(motor_fd, chan);
		if (wait) {
			printf("motor_wait_for_complete: chan = %d\n", chan);
			wait_for_action_complete(motor_fd, chan);
		}
	}
	else if (!strcmp(argv[2], "start")) {
		int direction = MOTOR_DIR_P;
		int steps = 0;
		if (argc > 3)
			steps = strtol(argv[3], NULL, 10);

		printf("motor_move: chan = %d, steps = %d\n", chan, steps);
		if (steps < 0) {
			direction = MOTOR_DIR_N;
			steps = 0 - steps;
		}
		motor_move(motor_fd, chan, direction, steps);
		if (1 || argc > 4 && !strcmp(argv[4], "wait")) {
			printf("motor_wait_for_complete: chan = %d\n", chan);
			wait_for_action_complete(motor_fd, chan);
		}
	}
	else if (!strcmp(argv[2], "turnto") && argc > 3) {
		int position, cur_position;
		int steps, direction = MOTOR_DIR_P;

		position = strtol(argv[3], NULL, 10);
		cur_position = motor_get_position(motor_fd, chan);
		if (cur_position < 0) {
			printf("motor_get_position failed\n");
			goto error_out;
		}
		steps = position - cur_position;
		if (steps < 0) {
			steps = 0 - steps;
			direction = MOTOR_DIR_N;
		}
		motor_move(motor_fd, chan, direction, steps);
		wait_for_action_complete(motor_fd, chan);
	}
	else if (!strcmp(argv[2], "query")) {
		motor_status status;
		status.chan = chan;

		if (ioctl(motor_fd, MOTOR_GET_STATUS, &status) < 0) {
			fprintf(stderr, "%s: ioctl failed, cmd = MOTOR_GET_STATUS, chan = %d.\n", strerror(errno), chan);
			goto error_out;
		}
		printf("chan %d: status = %d, steps_left = %d\n", chan, status.state, status.steps_left);
	}
	else if (!strcmp(argv[2], "stop")) {
		printf("motor_stop: chan = %d\n", chan);
		motor_stop(motor_fd, chan);
	}
	else if (!strcmp(argv[2], "back_forward_test")) {
		int steps, direction, cycles, us_delay;
		steps = 0;
		direction = MOTOR_DIR_P;
		us_delay = 0;
		cycles = 1;
		if (argc < 5)
			goto error_out;
		steps = strtol(argv[3], NULL, 10);
		cycles = strtoul(argv[4], NULL, 10);
		if (argc > 5)
			us_delay = strtoul(argv[5], NULL, 10);

		printf("do back_forward_test: steps = %d, cycles = %d, us_delay = %d\n", steps, cycles, us_delay);
		if (steps < 0) {
			steps = 0 - steps;
			direction = MOTOR_DIR_N;
		}
		for (i = 0; i < cycles; ++i) {
			/* move forward */
			printf("do %d forward_test\n", i);
			motor_move(motor_fd, chan, direction, steps);
			wait_for_action_complete(motor_fd, chan);
			direction = (direction == MOTOR_DIR_P) ? MOTOR_DIR_N : MOTOR_DIR_P;
			usleep(us_delay);
			printf("do %d backward_test\n", i);
			motor_move(motor_fd, chan, direction, steps);
			wait_for_action_complete(motor_fd, chan);
			direction = (direction == MOTOR_DIR_P) ? MOTOR_DIR_N : MOTOR_DIR_P;
			usleep(us_delay);
		}
		printf("do back_forward_test finished\n");
	}
	else {
error_out:
		usage();
	}

	close(motor_fd);
	return 0;
}
