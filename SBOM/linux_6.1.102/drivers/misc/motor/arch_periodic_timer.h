#ifndef __ARCH_PERIODIC_TIMER_H_
#define __ARCH_PERIODIC_TIMER_H_

#ifdef __KERNEL__

#include <linux/interrupt.h>

#define ARCH_PERIODIC_TIMER_INVALID_CHAN	-1

typedef void (*periodic_timer_handler_t)(void *arg);

struct arch_periodic_timer {
	periodic_timer_handler_t handler;
	void *arg;
};

/**@brief	init function for periodic timer, do the hardware initialize mostly.
 * @return	0 if success, -errno if error.
 */
int arch_periodic_timer_init(void);

/**@brief	exit function for periodic timer.
 */
int arch_periodic_timer_exit(void);

/**@brief	get the avaliable timers number.
 * @return	how many periodic timers could use.
 */
int arch_get_periodic_timer_number(void);

/**@brief	init the periodic timer with initial arguments.
 * @param	chan		the periodic timer number.
 * @param	handler		the handler for the timer.
 * @param	interval_us	the interval(us) for the periodic timer.
 * @param	arg			the argument for handler.
 * @return	0 if success, -errno if error.
 */
int periodic_timer_init(int *chan, periodic_timer_handler_t handler, int interval_us, void *arg);

int periodic_timer_exit(int chan);

/**@brief	enable a initilized timer.
 * @param	chan	the periodic timer number.
 * @return	0 if success, -errno if error.
 */
int periodic_timer_enable(int chan);

/**@brief	disable a enabled timer.
 * @param	chan	the periodic timer number.
 */
int periodic_timer_disable(int chan);

/**@brief	update the interval for periodic timer chan.
 * @param	chan			the periodic timer number.
 * @param	interval_us	the interval to update.
 */
int periodic_timer_update_interval(int chan, int interval_us);

#endif

#endif
