#ifndef lint
#define lint
static char sccsid [] = "@(#)type_fp.h 1.4 92/05/29 Sun Microsystems, Inc.";
#endif
/*
 * @(#) type_fp.h 4.1 92/05/07
 *
 */
/*
 *   -----------------------------------------------------------------
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved.
 *            Notice of copyright on this source code
 *            product does not indicate publication.
 *
 *                    RESTRICTED RIGHTS LEGEND:
 *   Use, duplication, or disclosure by the Government is subject
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of
 *   the Rights in Technical Data and Computer Software clause at
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA
 *   FAR Supplement.
 *   -----------------------------------------------------------------
 */

#define TRUE			1
#define FALSE			0

enum return_types {
	CANNOT_STAT =	0,	/* stat failed (see errno) */
	CANNOT_READ =	1,	/* cannot read font */
	NOT_LICENSED =	2,	/* font is not licensed for device, so use */
	LICENSED =		3,	/* font is requires a license for device */
	FONT_NOT_OK =	4,	/* font requires a license but none found */
	FONT_OK =		5	/* font requires a license and we found one */
};

#define PRINTER		0
#define SCREEN 		1
#define ANY 		2
#define NONE 		3
#define PATHFORALL	4
#define XP		5

static PSTR dev_type[] = {
	(PSTR)"PRINTER",	/* devices for NeWSprint */
	(PSTR)"SCREEN",		/* display devices */
	(PSTR)"ANY",		/* permission needed on all devices */
	(PSTR)"NONE",		/* no permission needed on any device */
	(PSTR)"PATHFORALL",	/* path protection */
	(PSTR)"XP",		/* devices for NeWSprint XP */
	(PSTR)0
};

static ushort license_mask[] = {	/* masks for device type (see font_prot.h */
	0x80, 0x40, 0x20, 0x10,			/*   for currently used switches) */
	0x08, 0x04, 0x02, 0x01,
	0x00
};
