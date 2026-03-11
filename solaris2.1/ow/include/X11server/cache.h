/*
 * @(#)cache.h 24.4 91/02/04 SMI
 */

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * cache.h:  this file contains all of the cached values that the X
 *	code uses.  Most notable is xcompat_private.
 */

#ifndef _cache_h
#define _cache_h

#include <NeWS/PostScript.h>

/*========================================================================
 * Please try to keep this list in a neat format.  The object is to
 * be able to find the object that you need with minimal difficulty,
 * and having a jumble of decl's will discourage people from looking...
 *
 * Also, be careful as to which init routine you put the look-up call into.
 * initialize_x_cache() gets called before any PostScript files get loaded
 * and is suitable for Keyword initialization, &c.   init_x_cache gets
 * called from the xinit PostScript operator and is executed after all
 * PostScript intialization but before the X interpreter loop starts.
 *========================================================================*/

#ifdef UNDEF_EXTERN
#define EXTERN
#else
#define EXTERN extern
#endif

/*
 * Dictionaries and arrays
 */
EXTERN DICT		*X11Package,
			*XKeyNamesDict;

/* Names */
EXTERN struct object	getselection_keyword,
			setselection_keyword,
			convertselection_keyword,
			getfontpath_keyword,
			grabexitnotify_keyword,
			grabenternotify_keyword,
			grabfocusoutnotify_keyword,
			grabfocusinnotify_keyword,
			listhosts_keyword,
			reply_keyword,
			newvalue_keyword,
			deleted_keyword;


/* Keywords */
EXTERN struct object	evmaskname_object,
                	messagename_object,
                	configure_x_object,
                	configure_y_object,
                	configure_width_object,
                	configure_height_object,
                	configure_border_object,
                	configure_detail_object,
                	configure_mask_object,
                	configure_window_object,
                	configure_sibling_object,
			substruct_redirect_object,
			resize_redirect_object;


/*
 * this macro ensures that if we ever want to redesign the cache interface
 * so that it is different/smarter/better-smelling/etc, we can.
 */
#define get_cache(name)		name
#define put_cache(name, value)	name = value

EXTERN void define_X_operator();

#undef EXTERN

#endif /* _cache_h */
