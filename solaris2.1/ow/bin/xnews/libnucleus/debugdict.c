#ident "@(#)debugdict.c	24.7 91/07/07 LIBNUCLEUS SMI"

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

DICT *debugdict;
static struct object debugdict_obj;

void
initialize_debugdict()
{
    extern void init_reffinder();

    debugdict = (DICT *) new_composite(NO_POOL, &debugdict_obj,
        dictionary_type, 5000, (char *)NULL);

    init_reffinder();
}

dno_ps_debugdict(NeWSPackage)
    DICT *NeWSPackage;
{
    struct object debug_keyword;

    debug_keyword = new_name_from_str("debugdict");
    define_object_in_dictionary(debug_keyword, debugdict_obj,
			NeWSPackage, (ENTITY *) 0);
}
