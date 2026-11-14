/*
 * No-flower build (RL_SPEED_LIMITS=OFF): a shaper that does nothing.
 *
 * sys/control.c still runs the schedule/quota evaluation every minute. Keeping the same entry points
 * means the daemon, the config parser, the unit tests and the ubus API stay untouched, while no tc
 * binary, HTB qdisc, flower filter or ifb device is ever used. The package therefore does not need
 * tc-tiny, kmod-sched-core, kmod-sched-flower or kmod-ifb.
 *
 * Quotas that used to "slow down" are turned into plain blocks by sys/config.c in this build, so
 * exceeding a quota still cuts the device off (nftables), instead of silently doing nothing.
 */
#include <stdbool.h>
#include <stddef.h>

#include "sys/shaper.h"

/* Non-NULL so the daemon's "is the control loop up" checks keep their meaning; never dereferenced. */
static unsigned char shaper_sentinel;

rl_shaper *rl_shaper_new(const char *marker)
{
	(void)marker;
	return (rl_shaper *)&shaper_sentinel;
}

void rl_shaper_free(rl_shaper *s, bool clear)
{
	(void)s;
	(void)clear;
}

void rl_shaper_set_ports(rl_shaper *s, const char (*ports)[IFNAMSIZ], int n)
{
	(void)s;
	(void)ports;
	(void)n;
}

bool rl_shaper_set_rules(rl_shaper *s, const rl_tc_rule *rules, size_t n)
{
	(void)s;
	(void)rules;
	(void)n;
	return false; /* nothing ever changes: control.c never announces a speed-limit setup */
}

int rl_shaper_sync(rl_shaper *s, bool check)
{
	(void)s;
	(void)check;
	return 0;
}

const char *rl_shaper_error(const rl_shaper *s)
{
	(void)s;
	return "";
}

void rl_shaper_retry(rl_shaper *s)
{
	(void)s;
}

size_t rl_shaper_rules(const rl_shaper *s, const rl_tc_rule **out)
{
	(void)s;
	*out = NULL;
	return 0;
}
