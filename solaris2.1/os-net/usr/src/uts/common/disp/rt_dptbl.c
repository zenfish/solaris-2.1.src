/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ident	"@(#)rt_dptbl.c	1.3	92/07/14 SMI"

#include <sys/proc.h>
#include <sys/priocntl.h>
#include <sys/class.h>
#include <sys/disp.h>
#include <sys/rt.h>
#include <sys/rtpriocntl.h>

/*
 * The purpose of this file is to allow a user to make their own
 * rt_dptbl. The contents of this file should be included in the
 * rt_dptbl(4) man page with proper instructions for making
 * and replacing the RT_DPTBL.kmod in modules/sched. This was the
 * only way to provide functionality equivalent to the mkboot/cunix
 * method in SVr4 without having the utilities mkboot/cunix in
 * SunOS/Svr4.
 * It is recommended that the system calls be used to change the time
 * quantums instead of re-building the module.
 */

#ifndef BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct mod_ops mod_miscops;

/*
 * Module linkage information for the kernel.
 */

static struct modlmisc modlmisc = {
	&mod_miscops, "realtime dispatch table"
};

static struct modlinkage modlinkage = {
	MODREV_1, &modlmisc, 0
};

_init()
{
	return (mod_install(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif BUILD_STATIC

rtdpent_t	config_rt_dptbl[] = {
/*   prilevel Time quantum */
	100,	100,
	101,	100,
	102,	100,
	103,	100,
	104,	100,
	105,	100,
	106,	100,
	107,	100,
	108,	100,
	109,	100,
	110,	80,
	111,	80,
	112,	80,
	113,	80,
	114,	80,
	115,	80,
	116,	80,
	117,	80,
	118,	80,
	119,	80,
	120,	60,
	121,	60,
	122,	60,
	123,	60,
	124,	60,
	125,	60,
	126,	60,
	127,	60,
	128,	60,
	129,	60,
	130,	40,
	131,	40,
	132,	40,
	133,	40,
	134,	40,
	135,	40,
	136,	40,
	137,	40,
	138,	40,
	139,	40,
	140,	20,
	141,	20,
	142,	20,
	143,	20,
	144,	20,
	145,	20,
	146,	20,
	147,	20,
	148,	20,
	149,	20,
	150,	10,
	151,	10,
	152,	10,
	153,	10,
	154,	10,
	155,	10,
	156,	10,
	157,	10,
	158,	10,
	159,	10,
};

/*
 * Return the address of config_rt_dptbl
 */
rtdpent_t *
rt_getdptbl()
{
	return (config_rt_dptbl);
}
