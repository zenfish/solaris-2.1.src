#ident	"@(#)mutex.c	1.6	92/07/14 SMI" 

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/time.h>
#include "lwp.h"

int __lwp_mutex_lock(lwp_mutex_t *, int *);
int __lwp_mutex_unlock(lwp_mutex_t *, int *);

int
aio_lwp_mutex_lock(mp, err)
	lwp_mutex_t *mp;
	int *err;
{
	*err = 0;
	if (!_lock_try(&mp->lock)) {
		__lwp_mutex_lock(mp, err);
	}
	return (*err);
}


int
aio_lwp_trymutex_lock(mp)
	lwp_mutex_t *mp;
{
	return(_lock_try(&mp->lock)); 
}

int
aio_lwp_mutex_unlock(mp, err)
	lwp_mutex_t	*mp;
	int *err;
{
	*err = 0;
	_lock_clear(&mp->lock);
	if (mp->wanted && _lock_try(&mp->lock))
		__lwp_mutex_unlock(mp, err);
	return (*err);
}
