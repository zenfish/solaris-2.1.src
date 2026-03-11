/*
 * Copyright 1986, by Sun Microsystems, Inc.
 */

#ifndef _SYS_PR_DBLBUF_H
#define	_SYS_PR_DBLBUF_H

#pragma ident	"@(#)pr_dblbuf.h	1.6	92/07/14 SMI"	/* SunOS 1.7 */

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Attributes
 * Unless otherwise indicated, attributes can be used for gets and sets.
 */
#define	PR_DBL_AVAIL	1	/* AVAIL is get only. */
#define	PR_DBL_DISPLAY	2
#define	PR_DBL_WRITE	3
#define	PR_DBL_READ	4
#define	PR_DBL_DISPLAY_DONTBLOCK	5
	/* Similar to PR_DBL_DISPLAY, but DONTBLOCK is for set only. */
#define	PR_DBL_DEPTH	6	/* get only attribute */
#define	PR_DBL_WID	7	/* does wid allow multiple double buffering */
#define	PR_DBL_AVAIL_PG 8	/* Avail for a given plane group (get only) */

/*
 * Attribute values:
 */
#define	PR_DBL_EXISTS	1	/* Value for AVAIL only */
#define	PR_DBL_A	2
#define	PR_DBL_B	3
#define	PR_DBL_BOTH	4	/* for PR_DBL_WRITE only. */
#define	PR_DBL_NONE	5
	/* can only be returned by pr_dbl_get with PR_DBL_WRITE attribute. */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_PR_DBLBUF_H */
