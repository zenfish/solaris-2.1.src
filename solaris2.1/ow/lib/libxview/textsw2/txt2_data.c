#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_data.c 1.7 91/08/27";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_data.c	--- package definition for textsw code.
 * 
 * these are in the standard format expected by the xview packaging model.
 */

#include <xview/textsw2.h>

Pkg_private int txt2_xview_create();
Pkg_private Xv_opaque txt2_xview_set();
Pkg_private Xv_opaque txt2_xview_get();
Pkg_private int txt2_xview_destroy();

/*SUPPRESS 40*/
Xv_pkg          xv_textsw2_pkg = {
    "Textsw2",
    (Attr_pkg) ATTR_PKG_TEXTSW,
    sizeof(Xv_textsw),
    &xv_openwin_pkg,
    txt2_xview_create,
    txt2_xview_set,
    txt2_xview_get,
    txt2_xview_destroy,
    NULL
};
