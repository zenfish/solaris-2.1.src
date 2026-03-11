#ident "@(#)sh_main.h	23.11 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * SH_MAIN.H - Main Shapes header
 * Includes headers needed by all other headers
 * Defines object types and classes
 * 
 * Compile time flags:
 *
 *   -DSH_NO_CURSOR configures out cursor support
 *   -DSH_NO_GLYPHS configures out glyph support
 */

#ifndef	_SH_MAIN
#include "config.h"

#define	SH_DD_SLOTS	4

#ifdef	SH_USER
#define	NO_RACHE
#endif	/* SH_USER */

#ifdef	SH_NO_CG6
#define	NO_RACHE
#endif	/* SH_NO_CG6 */


#ifdef	i386
#define	LITTLEENDIAN	1
#endif	/* i386 */

typedef	unsigned int OBJ_KEY;
typedef	struct class_PATH	*PATH;
typedef	struct class_PAT	*PATTERN;
typedef	struct class_CMAP	*CMAP;
typedef	struct class_CURSER	*CURSER;
typedef	struct class_CTX	*CONTEXT;
typedef struct class_TRANS	*TRANSFORM;
typedef	struct class_RAS	*RASTER;
typedef	struct class_SHAPE	*SHAPE;
typedef	struct class_SCR	*SCREEN;
typedef struct class_HALFTN	*HALFTN; 
typedef struct class_ET		*ET;
typedef struct class_CT		*CT;
typedef struct class_WID	*WID;

typedef struct sh_mpg		*MPG;
typedef struct wid_table	*WID_TABLE;
typedef struct visual_info	*VISUAL_INFO;
/*
 * Shapes object classes
 */
#define	CLASS_SCR	1
#define	CLASS_RAS	2
#define	CLASS_CMAP	3
#define	CLASS_CURS	4
#define	CLASS_TRANS	5
#define	CLASS_CTX	6
#define	CLASS_PATH	7
#define	CLASS_RAS_DATA	8
#define	CLASS_CMAP_DATA	9
#define	CLASS_PATH_DATA	10
#define	CLASS_OBSOLETE	11		/* placeholder */
#define	CLASS_PAT	12
#define	CLASS_SHAPE	13
#define	CLASS_SHAPE_DATA 14
#define CLASS_ET	15
#define CLASS_ET_DATA	16
#define	CLASS_FPATH	17
#define	CLASS_PPATH	18
#define	CLASS_CT	19
#define	CLASS_HALFTN	20	
#define	CLASS_WID	21
/* Warning: Variable classes must come last. */
#define	CLASS_SRAS	22
#define	CLASS_LAST	23

/*
 * External error read macro
 */
extern	Unsgn8	sh_error_get();
extern	Unsgn8	sh_error_print();

#define	Get_Error()	sh_error_get()
#define	Print_Error()	sh_error_print()

#include "sh_class.h"
#include "sh_fract.h"
#include "sh_point.h"
#include "sh_color.h"

#define	sh_version	10

#define	_SH_MAIN
#endif	/* _SH_MAIN */
