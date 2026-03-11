#ident "@(#)sv_win_misc_data.c	1.2 91/07/07 LIBSUNWIN SMI"  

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
  

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#ifdef SYSV
/*
 * win_misc_data.c: fix for shared libraries in SunOS4.0.  Code was isolated
 *		    from win_misc.c and win_screen.c
 */

#include <sys/sun.h>
#include <sys/win_struct.h>

extern	int win_errordefault();
int	(*win_error)() = win_errordefault;

unsigned win_screendestroysleep;	/* (See win_screendestroy) */

int	 winscreen_print;		/* Debugging flag */
int	sv_journal = FALSE;
#endif /* SYSV */
