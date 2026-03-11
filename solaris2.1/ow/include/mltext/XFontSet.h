#ifndef XFontSet_h_DEFINED
#define XFontSet_h_DEFINED

#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)XFontSet.h 1.9 91/08/12";
#endif
#endif

/*
 *      (c) Copyright 1990 Sun Microsystems, Inc. Sun design patents
 *      pending in the U.S. and foreign countries. See LEGAL NOTICE
 *      file for terms of the license.
 */


#include <X11/Xlib.h>
#include <widec.h>

#define BufferOverflow 		-4

typedef unsigned long	XFontSet;

typedef struct {
    XRectangle      max_ink_extent;
    XRectangle      max_logical_extent;
} XFontSetExtents;

typedef struct {
    wchar_t     *chars;                  
    int         nchars;            
    int         delta;                
    XFontSet    font_set;            
} XwcTextItem;

typedef struct {
    char     	*chars;                  
    int         nchars;            
    int         delta;                
    XFontSet    font_set;            
} XmbTextItem;

extern XFontSetExtents		*XExtentsOfFontSet();

#endif XFontSet_h_DEFINED

