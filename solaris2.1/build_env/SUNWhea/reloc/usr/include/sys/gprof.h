/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef	_SYS_GPROF_H
#define	_SYS_GPROF_H

#pragma ident	"@(#)gprof.h	1.9	92/08/17 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

/*
 *	kernel profiling structs and defines
 *
 */
#define	PROFILE_NCPUS	0
#define	PROFILE_STATUS	1
#define	PROFILE_INIT 	2
#define	PROFILE_ON	3
#define	PROFILE_OFF	4
#define	PROFILE_DUMP	5
#define	PROFILE_SNAP	6
#define	PROFILE_RESET	7
#define	PROFILE_DEALLOC	8
#define	PROFILE_QUERY	9

#define	NCPUS_PROFILING    	_IOR('p', 0, int)
#define	INIT_PROFILING    	_IOR('p', 1, int)
#define	DEALLOC_PROFILING    	_IOR('p', 2, int)
#define	MCOUNT_TRACING    	_IOR('p', 3, int)

#define	EPROFILING	 -2
#define	ENOTPROFILING	 -3
#define	EPROF_UNDEF	 -4
#define	ENOTINIT	 -5

#ifndef _ASM
struct phdr {
		char	*lpc;
		char	*hpc;
		int	ncnt;
};

#define	ARCDENSITY	2
#define	MINARCS		50
#define	MAXARCS		65535*2

struct tostruct {
	char		*selfpc;
	long		count;
	unsigned short	link;
};

typedef struct kern_profiling {
	int		profiling;
	int 		tolimit;
	int		tossize;
	unsigned short	*froms;
	struct		tostruct *tos;
	unsigned short	*kcount;
	int		kernel_textsize;
	char 		*kernel_lowpc;
	char 		*kernel_highpc;
	int		module_textsize;
	char  		*module_lowpc;
	char		*module_highpc;
	int		text_size;
	unsigned char	profiling_lock;
	u_int		reg0;
	u_int		reg1;
	u_int		reg2;
	u_int		reg3;
	u_int		reg4;
	u_int		reg5;
	u_int		reg6;
	u_int		reg7;
} kernp_t;

/*
 *	histogram counters are unsigned shorts (according to the kernel).
 */
#define	HISTCOUNTER	unsigned short

/*
 *	fraction of text space to allocate for histogram counters
 *	here, 1/2
 */
#define	HISTFRACTION	2

/*
 *	Fraction of text space to allocate for from hash buckets.
 *	The value of HASHFRACTION is based on the minimum number of bytes
 *	of separation between two subroutine call points in the object code.
 *	Given MIN_SUBR_SEPARATION bytes of separation the value of
 *	HASHFRACTION is calculated as:
 *
 *		HASHFRACTION = MIN_SUBR_SEPARATION / (2 * sizeof (short) - 1);
 *
 *	For the VAX, the shortest two call sequence is:
 *
 *		calls	$0,(r0)
 *		calls	$0,(r0)
 *
 *	which is separated by only three bytes, thus HASHFRACTION is
 *	calculated as:
 *
 *		HASHFRACTION = 3 / (2 * 2 - 1) = 1
 *
 *	Note that the division above rounds down, thus if MIN_SUBR_FRACTION
 *	is less than three, this algorithm will not work!
 *
 *	NB: for the kernel we assert that the shortest two call sequence is:
 *
 *		calls	$0,_name
 *		calls	$0,_name
 *
 *	which is separated by seven bytes, thus HASHFRACTION is	calculated as:
 *
 *		HASHFRACTION = 7 / (2 * 2 - 1) = 2
 *
 *
 *	On a SPARC, the shortest two call sequence is:
 *
 *		call	func1
 *		<delay slot instruction>
 *		call	func2
 *
 *	which is separated by 8 bytes.  So HASHFRACTION is:
 *
 *		HASHFRACTION = 8/((2*2)-1) = 2
 *
 *
 */
#define	HASHFRACTION	2

/*
 * the profiling granularity is the number of bytes of text space each
 * element in the froms array represents
 */

#define	PROFILE_GRANULARITY	4

/*
 *	percent of text space to allocate for tostructs
 *	with a minimum.
 */

/*
 *	a raw arc,
 *	    with pointers to the calling site and the called site
 *	    and a count.
 */
struct rawarc {
	unsigned long	raw_frompc;
	unsigned long	raw_selfpc;
	long		raw_count;
};

/*
 *	general rounding functions.
 */
#define	PROFILE_ROUNDDOWN(x, y)	(((x)/(y))*(y))
#define	PROFILE_ROUNDUP(x, y)	((((x)+(y)-1)/(y))*(y))

#ifdef	__cplusplus
}
#endif

#endif _ASM

#endif	/* _SYS_GPROF_H */
