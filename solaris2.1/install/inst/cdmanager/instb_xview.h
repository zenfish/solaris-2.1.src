
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

/*
 * instb_xview.h
 *
 * Xview related definitions
 */

/* Color map information */

#define INSTB_COLORMAP  "instb_colormap"
#define COLORMAP_SIZE   8
#define WHITE		0
#define BLACK		1
#define RED		2
#define GREEN		3
#define BLUE		4
#define MID_BLUE	5
#define PURPLE		6
#define FG		7
#define APP_FOREGROUND	BLACK
#define APP_BACKGROUND	MID_BLUE

#define GLYPH_HEIGHT	64
#define GLYPH_WIDTH	64

#define COLUMN_OFFSET	32	/* Offset from start of col for glyph */
#define ROW_OFFSET	16	/* Offset from start of row for glyph */

#define COLUMN_SEGOFFSET 26	 /* Offset from start of col for glyph */
#define ROW_SEGOFFSET	 10	/* Offset from start of row for glyph */

#define COLUMN_RANGE	8	/* Boundary for select */
#define ROW_RANGE	8	/* Boundary for select */

#define TOP_MARGIN	0	/* Margin on Top */
#define LEFT_MARGIN	16	/* Margin on Left */

#define INSTB_NAME_SPACE	4	/*
					 * Space required in pixels before
					 * and after a product name
					 */
