/*
 *	bootparams_getbyname.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)bootparams_getbyname.c	1.4	92/07/14 SMI"

/* Based on code in ether_addr.c */

#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"


#ifndef PIC
#define _bootparams_getbyname nisplus_bootparams_getbyname
#endif


static struct bootparamdata {
	nis_libcinfo	ni;
} *bootparamdata, *_bootparamdata();

static struct bootparamdata *
_bootparamdata()
{
	register struct bootparamdata *d = bootparamdata;

	if (d == 0) {
		d = (struct bootparamdata *)calloc(1, sizeof (struct bootparamdata));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_BOOTPARAM_RDN) == 0) {
			free(d);
			return 0;
		}
		bootparamdata = d;
	}
	return d;
}
int
_bootparams_getbyname(errp, host, linebuf, maxline)
	int *errp;
	char *host;
	char *linebuf;
	int maxline;
{
	struct bootparamdata *d = _bootparamdata();
	nis_result	*r = 0;
	nis_object	*obj;
	int		nobj;
	struct entry_col *ecol;
	char		*val;
	int		len;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		goto error_ret;
	}
	r = nisplus_match(&d->ni, NT_BOOTPARAM_TAG_KEY, host, strlen(host) + 1);
	if (r == 0) {
		*errp = __NSW_UNAVAIL;
		goto error_ret;
	}
	*errp = table_error_to_switch(NIS_RES_STATUS(r));
	if (*errp != __NSW_SUCCESS) {
		goto error_ret;
	}

	obj  = NIS_RES_OBJECT(r);
	nobj = NIS_RES_NUMOBJ(r);

	if (nobj == 0) {
		/* NIS+ must be curdled, no? */
		*errp = __NSW_UNAVAIL;
		goto error_ret;
	}

	/* ==== If we got multiple objects back, blithely ignore extras */

#define EC_LEN(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_len)
#define EC_VAL(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_val)
#define EC_SET(ecp,ndx,l,v)	((l) = EC_LEN(ecp,ndx), (v) = EC_VAL(ecp,ndx))

	if (obj->zo_data.zo_type != ENTRY_OBJ ||
	    /* ==== should check entry type? */
	    obj->EN_data.en_cols.en_cols_len < NT_BOOTPARAM_COL) {
		/* ==== ?? namespace is curdled, should do UNAVAIL ??*/
		*errp = __NSW_NOTFOUND;
		goto error_ret;
	}
	ecol = obj->EN_data.en_cols.en_cols_val;

	EC_SET(ecol, NT_BOOTPARAM_NDX_DATUM, len, val);
	if (len < 2) {
		/* zero length or a null string return */
		*linebuf = 0;	/* making it a null for sure */
	} else {
		val[len - 1] = 0;
		strncpy(linebuf, val, len);
	}
	nis_freeresult(r);
	*errp = __NSW_SUCCESS;
	return(*errp);

      error_ret:
	if (r != 0) {
		nis_freeresult(r);
	}
	return(*errp);
}
