/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsShmem.cc 1.8     92/10/23 SMI"        /* SOURCE       */

//
// GP shared memory operations
//

#include <sys/types.h>
#include <sys/time.h>
#include "GsGpReg.h"
#include "GsBuff.h"	// for Shmem_t
// #include "GsMac.h"      // for PR_LOOP macro

extern int xgli_gs_gpsi_kern_gp_restart(int, int);

extern "C" _gp1_lock(u_char*);


/////////////////////////////////////////////////////////////////////
/*     The code listed below was leveraged from SunOS 4.1.2:
 *     /usr/include/pixrect/pr_impl_util.h version:
 *     @(#)pr_impl_util.h 1.10 89/05/19 SMI 
 *
 *     The PR_LOOP() macro is needed from pr_impl_util.h
 */

/*
 * code selection macros
 */
#define	IFTRUE(a,b) a
#define IFFALSE(a,b) b

typedef short   LOOP_T;         /* loop variable (for dbra loops) */

/*
 * lint garbage
 */
#ifdef lint

#define	IFLINT	IFTRUE

int _ZERO_;	/* "constant in conditional context" workaround */
int _loop;	/* "_loop redefinition hides earlier one" */

#else lint

#define	IFLINT	IFFALSE

#define	_ZERO_ 0

#endif lint

#ifdef sparc
#define	IFSPARC	IFTRUE
#else
#define	IFSPARC	IFFALSE
#endif


/*
 * misc. macros
 */

/* statement macro */
#define	_STMT(op)	do { op } while (_ZERO_)

/* loop macros */
#define	LOOP_DECR(var)	(--(var) != -1)

#define	PR_LOOPVP(var, op) 	do { op; } while (LOOP_DECR(var))
#define	PR_LOOPV(var, op)	_STMT(while (LOOP_DECR(var)) { op; })
#define	PR_LOOPP(count, op)	_STMT( \
	IFLINT(, register LOOP_T) _loop = (count); PR_LOOPVP(_loop, op);)
#define	PR_LOOP(count, op)	_STMT( \
	IFLINT(, register LOOP_T) _loop = (count); PR_LOOPV(_loop, op);)

/*    End of code leveraged from SunOS 4.1.2:
 *    /usr/include/pixrect/pr_impl_util.h
 */
/////////////////////////////////////////////////////////////////////


// Nominal 1 second timeout constant
#ifdef sparc
#define	GP1_TIMECONST		(2000 * 1000)
#endif

#ifndef GP1_TIMECONST
#define	GP1_TIMECONST		(1000 * 1000)
#endif

// Acquire/release GP semaphore
#define	gp1_lock(addr)		(_gp1_lock(addr))
#define	gp1_unlock(addr)	(*(addr) = 0)

//
// gp1_lock -- acquire GP semaphore
//
// This will normally be replaced by an inline function which uses
// an uninterruptable instruction.
//
#ifdef NOTDEF
static
_gp1_lock(u_char *sem_ptr)
{
	register u_char *sem   = sem_ptr;
	register u_char  semval;
	register long    count = GP1_TIMECONST * 8;

	do {
		semval = *sem;
		*sem = 1;
		if (semval == 0)
			return 0;
	} while (--count >= 0);

	return -1;
}
#endif

//
// xgli_gs_gpsi_alloc -- allocate a command block
//
int xgli_gs_gpsi_alloc(Shmem_t *shmem, 
		       int      numblk, 
		       u_int   *bitvec, 
		       int      minordev, 
		       int      fd)
{
	register struct gp1_shmem *shp = (struct gp1_shmem *) shmem;
	register int block;

	if (_gp1_lock(&shp->alloc_sem)) {
		if (fd >= 0 && !xgli_gs_gpsi_kern_gp_restart(fd, 0))
		    return xgli_gs_gpsi_alloc((Shmem_t*) shp, numblk, 
					      bitvec, minordev, -1);
		return 0;
	}

	if (numblk == 1) {
		register short hosth, hostl, free;
		long count;
		struct timeval sleep_interval;

		block = 0;
		// count = GP1_TIMECONST * 10 / 10;
		// before sleeping was added
		count = GP1_TIMECONST * 10 / 100;

		hosth = shp->host_alloc_h;
		hostl = shp->host_alloc_l;

		do {
			free = ~(shp->gp_alloc_h ^ hosth);

			if (free) {
				do
					block++;
				while ((free <<= 1) >= 0);

				free = 0x8000 >> block;
				shp->block_owners[GP1_OWNER_INDEX(block)] = 
					minordev;
				shp->host_alloc_h = hosth ^ free;
				gp1_unlock(&shp->alloc_sem);
				*bitvec = (u_short) free << 16;

				return block << 9;
			}

			free = ~(shp->gp_alloc_l ^ hostl);

			if (free) {
				free >>= 1;
				do
					block++;
				while ((free <<= 1) >= 0);

				free = 0x10000 >> block;
				block += 15;
				shp->block_owners[GP1_OWNER_INDEX(block)] = 
					minordev;
				shp->host_alloc_l = hostl ^ free;
				gp1_unlock(&shp->alloc_sem);
				*bitvec = (u_short) free;

				return block << 9;
			}

			sleep_interval.tv_sec = 0;
			sleep_interval.tv_usec = 10;
			(void) select (32, 0, 0, 0, &sleep_interval);

		} while (--count >= 0);
	}
	else if (numblk > 1 && numblk <= 8) {
		register u_int want, free;

                free = ~( (shp->host_alloc_h ^ shp->gp_alloc_h) << 16 |
                          (shp->host_alloc_l ^ shp->gp_alloc_l) );

		want = 0xff00 >> 8 - numblk & 0xff00;
		block = 24 - numblk;

		do {
			if ((free & want) == want) {
				u_char *ownp;

				ownp = shp->block_owners + 
					GP1_OWNER_INDEX(block);
				PR_LOOP(numblk, *ownp-- = minordev);

				shp->host_alloc_h ^= want >> 16;
				shp->host_alloc_l ^= want;
				gp1_unlock(&shp->alloc_sem);
				*bitvec = want;

				return block << 9;
			}

			want <<= 1;
		} while (--block > 0);
	}

	gp1_unlock(&shp->alloc_sem);

	if (numblk == 1 && 
		fd >= 0 && !xgli_gs_gpsi_kern_gp_restart(fd, 1))
		return xgli_gs_gpsi_alloc((Shmem_t*) shp, numblk, 
					  bitvec, minordev, -1);

	return 0;
}

//
// xgli_gs_gpsi_post -- post a command
//
int xgli_gs_gpsi_post(Shmem_t *shmem, int offset, int fd)
{
	register struct gp1_shmem *shp = (struct gp1_shmem *) shmem;

	if (_gp1_lock(&shp->post_sem) == 0) {
		register u_short *postslot;
		register long count = GP1_TIMECONST * 2;

		postslot = 
			&shp->post_buf[shp->host_count & GP1_POST_SLOTS - 1];

		do {
			if (*postslot == 0) {
				*postslot = offset;
				shp->host_count++;
				gp1_unlock(&shp->post_sem);
				return 0;
			}
		} while (--count >= 0);

		gp1_unlock(&shp->post_sem);
	}

	if (fd >= 0 && !xgli_gs_gpsi_kern_gp_restart(fd, 0))
		return xgli_gs_gpsi_post((Shmem_t*)shp, offset, -1);

	return -1;
}

//
// xgli_gs_gpsi_wait0 -- wait for a shared memory word to become zero
//
int xgli_gs_gpsi_wait0(short *addr_ptr, int fd)
{
	register short *addr  = addr_ptr;
	register long   count = GP1_TIMECONST * 5;

	do {
		if (*addr == 0)
			return 0;
	} while (--count >= 0);

	(void) xgli_gs_gpsi_kern_gp_restart(fd, 0);
	return -1;
}

// 
// xgli_gs_gpsi_sync -- wait for the GP to finish executing all pending commands 
//
int xgli_gs_gpsi_sync(Shmem_t *shmem, int fd)
{
	register short *shp, host, diff;
	register long count;

	shp = (short *) &((struct gp1_shmem *) shmem)->host_count;
	host = *shp++;	// Point to gp_count
	count = GP1_TIMECONST * 8;

	do {
		diff = *shp - host;
		if (diff >= 0)
			return 0;
	} while (--count >= 0);

	if (fd >= 0 && !xgli_gs_gpsi_kern_gp_restart(fd, 0))
		return xgli_gs_gpsi_sync(shmem, -1);

	return -1;
}
