#ident "@(#)ps_dno.c	1.6 91/07/06 LIBNEWS SMI"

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

extern void dno_ps_cursor();
extern void dno_ps_defs();
extern void dno_ps_device();
extern void dno_ps_misc();
extern void dno_ps_cmap();

DICT *NeWSPackage;

static int
initNeWSoperators_prim(ee)
    register struct execution_environment *ee;
{
    struct dstack_ent *ds;

    /* -- => -- */

    check_dstackunderflow(1, 0);

    ds = ee->dstack_ptr - 1;
    if (ds->dict.type != dictionary_type) {
	declare_error(typecheck);
    }

    if (!is_writeable(&ds->dict)) {
	declare_error(invalidaccess);
    }
    NeWSPackage = dict_of(ds->dict);

    dno_ps_canvas(NeWSPackage);
    dno_ps_cmap(NeWSPackage);
    dno_ps_cursor(NeWSPackage);
    dno_ps_defs(NeWSPackage);
    dno_ps_device(NeWSPackage);
    dno_ps_event(NeWSPackage);
    dno_ps_env(NeWSPackage);
    dno_ps_gr_state(NeWSPackage);
    dno_ps_misc(NeWSPackage);
    dno_ps_osi(NeWSPackage);
    dno_ps_send(NeWSPackage);
    dno_ps_time(NeWSPackage);
    dno_ps_grimage(NeWSPackage);
    dno_ps_grpath(NeWSPackage);
    dno_ps_file(NeWSPackage);
    dno_ps_grcolor(NeWSPackage);
    dno_ps_monitor(NeWSPackage);
    dno_ps_vm(NeWSPackage);
    dno_ps_proc(NeWSPackage);
    dno_ps_procd(NeWSPackage);
    dno_ps_object(NeWSPackage);
    dno_ps_math(NeWSPackage);
    dno_ps_font(NeWSPackage);
    dno_ps_package(NeWSPackage);
    dno_ps_poly(NeWSPackage);
    dno_ps_main(NeWSPackage);
    dno_ps_devices(NeWSPackage);
    dno_ps_debugdict(NeWSPackage);
    dno_ps_repeatkeys(NeWSPackage);
    dno_ps_colordict(NeWSPackage);
#ifdef notdef
    dno_ps_perf(NeWSPackage);
#endif

    JUMP_OLD;
}


void
initialize_dno()
{
    define_operator("initNeWSoperators", initNeWSoperators_prim);
}
