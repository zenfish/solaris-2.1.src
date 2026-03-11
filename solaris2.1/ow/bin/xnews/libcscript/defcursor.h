#ident "@(#)defcursor.h	24.3 91/07/06 LIBCSCRIPT SMI"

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
 * This file defines the default cursor used by X11/NeWS.
 */

/* REMIND: we may want to change this ... */

/* Define the image */

#define DEFAULT_CURSOR_IMAGE_WIDTH 16
#define DEFAULT_CURSOR_IMAGE_HEIGHT 16
#define DEFAULT_CURSOR_IMAGE_X 8
#define DEFAULT_CURSOR_IMAGE_Y 7

static unsigned short defaultCursorImageData[] = {
/* Format_version=1, Width=16, Height=16, Depth=1, Valid_bits_per_item=16
 * XOrigin=8, YOrigin=7
 */
    0x0000, 0x0000, 0x600C, 0x701C,
    0x3838, 0x1C70, 0x0EE0, 0x07C0,
    0x0280, 0x07C0, 0x0EE0, 0x1C70,
    0x3838, 0x701C, 0x600C, 0x0000
};







/* Define the mask */

#define DEFAULT_CURSOR_MASK_WIDTH 16
#define DEFAULT_CURSOR_MASK_HEIGHT 16
#define DEFAULT_CURSOR_MASK_X 8
#define DEFAULT_CURSOR_MASK_Y 8

static unsigned short defaultCursorMaskData[] = {
/* Format_version=1, Width=16, Height=16, Depth=1, Valid_bits_per_item=16
 * XOrigin=8, YOrigin=8
 */
    0x0000, 0x600C, 0xF01E, 0xF83E,
    0x7C7C, 0x3EF8, 0x1FF0, 0x0FE0,
    0x07C0, 0x0FE0, 0x1FF0, 0x3EF8,
    0x7C7C, 0xF83E, 0xF01E, 0x600C
};
