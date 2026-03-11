#ident "@(#)sh_GLOBAL.h	1.4 91/07/07 LIBSHAPES/INCLUDE SMI"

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


/*
 * sh_GLOBAL.h - Global declarations
 */

#ifndef _SH_GLOBAL
#define _SH_GLOBAL

enum {
    GLOBAL_RAS_MPG_PREP,
    GLOBAL_CT_LOAD_NOTIFY,
    GLOBAL_CT_CANVAS_NOTIFY,
};


struct sh_global_data {
    void	(*GLOBAL_RAS_MPG_PREP)();	/* mpg prepare function */
    void	(*GLOBAL_CT_LOAD_NOTIFY)();	/* to notify on cmap loading*/
    void	(*GLOBAL_CT_CANVAS_NOTIFY)();/* to notify for each raster*/
};

extern struct sh_global_data sh_global;

#define Get_Global(a)	(CAT(a,get))
#define Set_Global(a,val) CAT(a,get)=val

#define GLOBAL_RAS_MPG_PREPget 		sh_global.GLOBAL_RAS_MPG_PREP
#define GLOBAL_CT_LOAD_NOTIFYget 	sh_global.GLOBAL_CT_LOAD_NOTIFY
#define GLOBAL_CT_CANVAS_NOTIFYget 	sh_global.GLOBAL_CT_CANVAS_NOTIFY

#endif /*_SH_GLOBAL*/

