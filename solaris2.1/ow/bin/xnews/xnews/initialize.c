#ident "@(#)initialize.c	24.30 91/08/14 XNEWS SMI"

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

/*
 * Initialization invocation 
 *
 * This module just defines the one routine which invokes all the
 * other initialization routines.
 */

void
apply_initialization()
{
	/*
	 * init all core data structure info - none of these create operators.
	 */
	initialize_0_core();
	initialize_0_cscript();
	initialize_0_keywords();
	initialize_0_nucleus();
	initialize_0_dictionary();
	initialize_1_PostScript();
	initialize_4_utilities();
	initialize_5_image();
	initialize_5_text();
	initialize_5_transform();

	/*
	 * Build all debugging stuff
	 */
	initialize_debug();
	initialize_debugdict();

#ifdef DEBUG
	initialize_cs_debug();

#ifndef SYSV
        initialize_leaks();
#endif  SYSV

#endif  /* DEBUG */

	/*
	 * Build all package related "stuff"
	 */
	initialize_package();
	initialize_x_package();
	initialize_dno();

	initialize_bitmapfam();
	initialize_canvas();
	initialize_cs_cmap();
	initialize_cs_canvas();
	initialize_compile();
	initialize_copy();
	initialize_cs_cursor();
	initialize_definefont();
	initialize_dict_trace();
	initialize_environdict();
	initialize_focus();
	initialize_fontdict();
	initialize_input();
	initialize_inputdist();
	initialize_interest();
	initialize_miscellaneous();
	initialize_objects();
	initialize_processes();
	initialize_keyboard();
	initialize_repeatkeys();
	initialize_scheduler();
	initialize_time();
	initialize_main();
	initialize_xresource();
	initialize_server_client();
	initialize_displayinfo();

#ifdef SYSV
	initialize_sysVOSI();
#else
	initialize_sunOSI();
#endif /* SYSV */

	initialize_svrstr();
	initialize_typedprint();
	initialize_ps_canvasdict();/* must come before initialize_x_canvas */

	initialize_0_x();
	initialize_grabs();
	initialize_x_cache();
	initialize_x_canvas(); /* must come after initialize_ps_canvasdict */

	initialize_colordict();

	initialize_arrayexec();
        initialize_packedexec();

	initialize_objectexec();
	initialize_ps_array();
	initialize_ps_canvas();
	initialize_ps_cmap();
	initialize_ps_cmapdict();
	initialize_ps_control();
	initialize_ps_cursordict();
	initialize_ps_debug();
	initialize_ps_device();
	initialize_ps_dict();
	initialize_ps_envdict();
	initialize_ps_errors();
	initialize_ps_event();
	initialize_ps_eventdict();
	initialize_ps_file();
	initialize_ps_font();
	initialize_ps_fontdict();
	initialize_ps_gr_cache();
	initialize_ps_gr_color();
	initialize_ps_gr_image();
	initialize_ps_gr_matrix();
	initialize_ps_gr_paint();
	initialize_ps_gr_path();
	initialize_ps_gr_state();
	initialize_ps_gr_string();
	initialize_ps_halftone();
	initialize_ps_math();
	initialize_ps_misc();
	initialize_ps_monitor();
	initialize_ps_object();
	initialize_ps_osi();
	initialize_ps_perf();
	initialize_ps_poly();
	initialize_ps_process();
	initialize_ps_processdict();
	initialize_ps_relational();
	initialize_ps_send();
	initialize_ps_stack();
	initialize_ps_string();
	initialize_ps_sysdict();
	initialize_ps_time();
	initialize_ps_visualdict();
	initialize_ps_vm();
	initialize_devices();
	initialize_displayinfo_pixmapFormats();
	initialize_atoms();	/* banner fonts need atoms for properties */
}
