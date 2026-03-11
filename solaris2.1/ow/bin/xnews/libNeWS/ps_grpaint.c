#ident "@(#)ps_grpaint.c	24.10 91/07/06 LIBNEWS SMI"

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

#include <NeWS/PostScript.h>


static
int erasepage_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_erasepage(ee->gontext);
    JUMP_OLD;
}


static
int fill_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_fill(ee->gontext);
    JUMP_OLD;
}


static
int eofill_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_eofill(ee->gontext);
    JUMP_OLD;
}


static
int stroke_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_stroke(ee->gontext);
    JUMP_OLD;
}


initialize_ps_gr_paint()
{
    define_operator("erasepage", erasepage_prim);                
    define_operator("fill", fill_prim);                                
    define_operator("eofill", eofill_prim);                        
    define_operator("stroke", stroke_prim);                        
    /* image is not implemented */
    /* imagemask is not implemented */
}
