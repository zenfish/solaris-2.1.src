/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)kstat.c	1.2	92/08/20 SMI"

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <unistd.h>
#include <memory.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include "kstat.h"

static void
kstat_zalloc(void **ptr, int size, int free_first)
{
	if (free_first && *ptr != NULL)
		free(*ptr);
	if ((*ptr = (void *) malloc (size)) != NULL)
		memset(*ptr, 0, size);
}

static void
free_kstat_chain(kstat_ctl_t *kc)
{
	kstat_t *ksp;

	if (kc->kc_chain != NULL) {
		for (ksp = kc->kc_chain; ksp; ksp = ksp->ks_next)
			if (ksp->ks_data != NULL)
				free(ksp->ks_data);
		free(kc->kc_chain);
		kc->kc_chain = NULL;
	}
	kc->kc_chain_id = 0;
}

kstat_ctl_t *
kstat_open(void)
{
	kstat_ctl_t *kc;
	int kd;

	kd = open("/dev/kstat", O_RDONLY);
	if (kd == -1)
		return (NULL);
	kstat_zalloc((void **) &kc, sizeof (kstat_ctl_t), 0);
	if (kc == NULL)
		return (NULL);
	kc->kc_kd = kd;
	kc->kc_chain = NULL;
	kc->kc_chain_id = 0;
	if (kstat_chain_update(kc) == -1) {
		kstat_close(kc);
		return (NULL);
	}
	return (kc);
}

int
kstat_close(kstat_ctl_t *kc)
{
	int rc;

	free_kstat_chain(kc);
	rc = close(kc->kc_kd);
	free(kc);
	return (rc);
}

kid_t
kstat_read(kstat_ctl_t *kc, kstat_t *ksp, void *data)
{
	kid_t kstat_chain_id = -1;

	if (ksp->ks_data == NULL && ksp->ks_data_size > 0) {
		kstat_zalloc((void **) &ksp->ks_data, ksp->ks_data_size, 0);
		if (ksp->ks_data == NULL)
			return (-1);
	}
	while (kstat_chain_id == -1) {
		kstat_chain_id = (kid_t) ioctl(kc->kc_kd, KSTAT_IOC_READ, ksp);
		if (kstat_chain_id == -1) {
			/*
			 * Mating dance for variable-size kstats.
			 * You start with a buffer of a certain size,
			 * which you hope will hold all the data.
			 * If your buffer is too small, the kstat driver
			 * returns ENOMEM and sets ksp->ks_data_size to
			 * the current size of the kstat's data.  You then
			 * resize your buffer and try again.  In practice,
			 * this almost always converges in two passes.
			 */
			if (errno == ENOMEM &&
			    (ksp->ks_flags & KSTAT_FLAG_VAR_SIZE)) {
				kstat_zalloc((void **) &ksp->ks_data,
					ksp->ks_data_size, 1);
				if (ksp->ks_data == NULL)
					return (-1);
			} else {
				return (-1);
			}
		}
	}
	if (data != NULL)
		memcpy(data, ksp->ks_data, ksp->ks_data_size);
	return (kstat_chain_id);
}

kid_t
kstat_write(kstat_ctl_t *kc, kstat_t *ksp, void *data)
{
	kid_t kstat_chain_id = -1;
	void *orig_ks_data = ksp->ks_data;

	if (data != NULL)
		ksp->ks_data = data;
	kstat_chain_id = (kid_t) ioctl(kc->kc_kd, KSTAT_IOC_WRITE, ksp);
	if (data != NULL)
		ksp->ks_data = orig_ks_data;
	return (kstat_chain_id);
}

/*
 * If the current KCID is the same as kc->kc_chain_id, return 0;
 * if different, load the new chain and return the new KCID.
 */
kid_t
kstat_chain_update(kstat_ctl_t *kc)
{
	kstat_t k0, *new_chain;
	int i;
	kid_t kstat_chain_id;

	kstat_chain_id = (kid_t) ioctl(kc->kc_kd, KSTAT_IOC_CHAIN_ID, NULL);
	if (kstat_chain_id == -1)
		return (-1);
	if (kstat_chain_id == kc->kc_chain_id)
		return (0);

	free_kstat_chain(kc);

	/*
	 * kstat 0's data is the kstat chain, so we can get the chain
	 * by doing a kstat_read() of this kstat.  The only fields the
	 * kstat driver needs are ks_kid (this identifies the kstat),
	 * ks_data (the pointer to our buffer), and ks_data_size (the
	 * size of our buffer).  We set ks_data = NULL and ks_data_size = 0,
	 * so that kstat_read() will automatically determine the size
	 * and allocate space for us.  Finally, we set ks_next = NULL,
	 * which informs the kstat driver that we are passing in a
	 * half-baked header, so that it will fill in the rest for us.
	 * (This is a feature of kstat 0's ks_copy() routine, not a
	 * generic feature of the driver.)
	 */
	k0.ks_kid = 0;
	k0.ks_data = NULL;
	k0.ks_data_size = 0;
	k0.ks_next = NULL;

	kstat_chain_id = kstat_read(kc, &k0, NULL);
	if (kstat_chain_id == -1)
		return (-1);
	new_chain = (kstat_t *) k0.ks_data;

	/*
	 * kstats always come back in order of increasing KID, so we know
	 * that the first entry corresponds to kstat 0.  Since kstat 0 is
	 * a variable-size kstat, its ks_ndata and ks_data_size fields
	 * are zero.  However, the just-returned k0 has current values for
	 * these fields, which the user may find useful; so we overwrite
	 * new_chain[0] with the more complete information in k0.
	 */
	new_chain[0] = k0;

	/*
	 * Chain the kstats together, and set the ks_data pointers to
	 * NULL (we don't have data for any of these yet).
	 */
	for (i = 0; i < k0.ks_ndata; i++) {
		new_chain[i].ks_next = new_chain + i + 1;
		new_chain[i].ks_data = NULL;
	}
	new_chain[i - 1].ks_next = NULL;

	kc->kc_chain = new_chain;
	kc->kc_chain_id = kstat_chain_id;
	return (kstat_chain_id);
}

kid_t
kstat_time(kstat_ctl_t *kc, kstime_t *data)
{
	return ((kid_t) ioctl(kc->kc_kd, KSTAT_IOC_TIME, data));
}

kstat_t *
kstat_lookup(kstat_ctl_t *kc, char *ks_module, int ks_instance, char *ks_name)
{
	kstat_t *ksp;

	for (ksp = kc->kc_chain; ksp; ksp = ksp->ks_next) {
		if ((ks_module == NULL || !strcmp(ksp->ks_module, ks_module)) &&
		    (ks_instance == -1 || ksp->ks_instance == ks_instance) &&
		    (ks_name == NULL || !strcmp(ksp->ks_name, ks_name)))
			return (ksp);
	}
	return (NULL);
}

void *
kstat_data_lookup(kstat_t *ksp, char *name)
{
	int i, size;
	char *namep, *datap;

	switch (ksp->ks_type) {

	    case KSTAT_TYPE_NAMED:
		size = sizeof (kstat_named_t);
		namep = KSTAT_NAMED_PTR(ksp)->name;
		break;
	    case KSTAT_TYPE_TIMER:
		size = sizeof (kstat_timer_t);
		namep = KSTAT_TIMER_PTR(ksp)->name;
		break;
	    default:
		return (NULL);
	}

	datap = (char *) ksp->ks_data;
	for (i = 0; i < ksp->ks_ndata; i++) {
		if (strcmp(name, namep) == 0)
			return ((void *) datap);
		namep += size;
		datap += size;
	}
	return (NULL);
}
