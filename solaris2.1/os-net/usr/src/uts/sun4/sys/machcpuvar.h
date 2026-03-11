/*
 * Copyright 1990, Sun Microsystems,  Inc.
 */

#ifndef	_SYS_MACHCPUVAR_H
#define	_SYS_MACHCPUVAR_H

#pragma ident	"@(#)machcpuvar.h	1.3	92/07/14 SMI"

#ifdef  __cplusplus
extern "C" {
#endif

/*
 * XXX This needs to be cleaned up.  Right now this seems
 * the best place to put this.  It is only used in common/os/mutex.c
 * and the function exists for MP syncronization.
 */
#define	mem_sync()

#ifndef	_ASM
/*
 * Machine specific fields of the cpu struct
 * defined in common/sys/cpuvar.h.
 *
 * Note:  This is kinda kludgy but seems to be the best
 * of our alternatives.
 */
struct	machcpu {
	int	dummy;
};
#endif	_ASM

#ifdef  __cplusplus
}
#endif

#endif	_SYS_MACHCPUVAR_H
