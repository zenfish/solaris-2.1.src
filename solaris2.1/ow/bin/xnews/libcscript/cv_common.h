#ident "@(#)cv_common.h	24.8 91/07/06 LIBCSCRIPT SMI"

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
 * private CScript definitions
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#ifndef _cv_common_h
#define _cv_common_h

#include <Core/core.h>
#include <Core/defs.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>

#ifndef abs
#define abs(v) ((v)<0 ? -(v) : (v))
#endif

/* 
 * REMIND
 * This is risky, but should work temporarily.  This stuff should be
 * reorganized.  
 */
#ifndef min
#define min(a,b) ((a)<(b) ? (a) : (b))
#define max(a,b) ((a)>(b) ? (a) : (b))
#endif

#define sadd(a,b) ((short)(((short)(a))+((short)(b))))
#define ssub(a,b) ((short)(((short)(a))-((short)(b))))

#ifndef NULL
#define NULL 0
#endif

#ifdef DEBUG
#define rcanvas_of(ref) 					     \
	(assert((ref).type == xn_canvas_type || 		     \
			(ref).type == null_type), 		     \
	((RCANVAS)(entity_addr((ref)))))
#else
#define rcanvas_of(ref) 					     \
	((RCANVAS)(entity_addr((ref))))
#endif
#define ocanvas_of(ref) ((OCANVAS)(entity_addr((ref))))

extern RASTER cv_theEmptyRaster; 	/* Defined in utilities.c */
extern CONTEXT cv_theScratchContext; 	/* Defined in utilities.c */

#define cv_the_empty_raster()		cv_theEmptyRaster
#define cv_the_scratch_context()	cv_theScratchContext

#ifndef cv_cursorout
extern void cv_cursorout();
#endif
#ifndef cv_cursorin
extern void cv_cursorin();
#endif
#ifndef cv_kill_only_context
extern void cv_kill_only_context();
#endif
#ifndef cv_flcurrentpoint
extern int cv_flcurrentpoint();
#endif
#ifndef cv_frcurrentpoint
extern int cv_frcurrentpoint();
#endif
#ifndef cv_delete_overlay_from_active_list
extern void cv_delete_overlay_from_active_list();
#endif
#ifndef cv_wipeoverlaydata
extern void cv_wipeoverlaydata();
#endif
#ifndef cv_uninstall_cmap
extern void cv_uninstall_cmap();
#endif
#ifndef cv_newpath
extern void cv_newpath();
#endif
#ifndef cv_damage_canvas
extern void cv_damage_canvas();
#endif
#ifndef cv_invalidate_clip
extern void cv_invalidate_clip();
#endif
#ifndef cv_set_pos
extern void cv_set_pos();
#endif
#ifndef cv_save_and_invalidate
extern int cv_save_and_invalidate();
#endif
#ifndef cv_extend_damage
extern void cv_extend_damage();
#endif
#ifndef cv_unmap
extern void cv_unmap();
#endif
#ifndef cv_validate_clip
extern void cv_validate_clip();
#endif
#ifndef cv_rectarea
extern void cv_rectarea();
#endif
#ifndef cv_cast_point_to_fracts
extern int cv_cast_point_to_fracts();
#endif
#ifndef cv_cast_point_to_floats
extern int cv_cast_point_to_floats();
#endif
#ifndef cv_only_opaque_children
extern SHAPE cv_only_opaque_children();
#endif
#ifndef cv_compute_visible_part
extern SHAPE cv_compute_visible_part();
#endif
#ifndef cv_setcurfgpixel
extern void cv_setcurfgpixel();
#endif
#ifndef cv_setcurbgpixel
extern void cv_setcurbgpixel();
#endif

extern struct font_opsvector* encoding_table[];

#define cv_methods_for_font(font) encoding_table[(unsigned)(font)->encoding]

enum { BB_ITRANSFORM, BB_IDTRANSFORM };

#endif /* _cv_common_h_ */
