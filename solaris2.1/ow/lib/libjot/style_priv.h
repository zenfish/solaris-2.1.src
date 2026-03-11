/*
 *	@(#)style_priv.h 1.3 92/05/06 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#define ref_mparam(s, i) \
    ((Jot_mparam *) (&Bytestring_CharAt((s)->mods, \
					(i) * sizeof (Jot_mparam))))

/* A reference to a style from a text */
typedef struct {
    int         pos;	    /* position in the document */
    JotRuler	*ruler;	    /* the ruler information */
} Jot_rulerref;

#define ref_rulerref(t, i) \
    ((Jot_rulerref *) (&Bytestring_CharAt((t)->rulers, \
					  (i) * sizeof (Jot_rulerref))))

typedef struct {
    int		pos;	    /* position and ... */
    int		span;	    /* length of styleref */
    short	parent;	    /* parent of this styleref */
    Jot_mparam	mod;
} Jot_styleref;

#define ref_styleref(t, n) \
    ((Jot_styleref *) &Bytestring_CharAt((t)->stylerefs, \
					 (n)*sizeof(Jot_styleref)))

