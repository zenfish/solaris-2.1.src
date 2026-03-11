/* @(#)cg5cmds.h	1.12 6/29/89 SMI */

/*
 *  Copyright 1988 by Sun Microsystems, Inc.
 */

#ifndef	cg5cmds_DEFINED
#define	cg5cmds_DEFINED

/*	Current ucode rev.	*/
#define	CG5_UCODE_MAJREL	1

/*	cg5 accelerator command set	*/

/*	Control			*/
#define CG5_EOCL			(0 << 8)
#define CG5_FREEBLKS			(1 << 8)

/*	Pixrect commands	*/
#define CG5_PR_VEC			(2 << 8)
#define CG5_PR_ROP_NF			(3 << 8)
#define CG5_PR_ROP_FF			(4 << 8)
#define CG5_PR_PGON_SOL			(5 << 8)
#define	CG5_PR_PGON_CVX			(60 << 8)
#define CG5_PR_BATCH			(6 << 8)
#define CG5_PR_POLYLINE			(7 << 8)
#define CG5_PR_PGON_TEX			(8 << 8)
#define CG5_PR_ROP_TEX			(9 << 8)
#define	CG5_PF_TEXT			(10 << 8)
#define	CG5_PF_TTEXT			(11 << 8)
#define	CG5_PF_DOS_TEXT			(19 << 8)

/*	2D and 3D commands	*/
#define	CG5_SET_CLIP_LIST		(12 << 8)
#define	CG5_SET_COLOR			(13 << 8)
#define	CG5_SET_BIT_PLANES		(14 << 8)
#define	CG5_SET_HIDDEN_SURF		(15 << 8)
#define	CG5_SET_LINE_PATTERN		(16 << 8)
#define	CG5_SET_LINE_SIZE		(17 << 8)
#define	CG5_SET_TEXTURE			(18 << 8)
/*	used				(19 << 8) */
#define	CG5_SET_TEXTURE_ORIGIN		(20 << 8)
#define	CG5_SET_ROP			(21 << 8)
/*	used				(22 << 8) */
#define	CG5_USE_CONTEX			(23 << 8)
#define	CG5_LINE_I2D			(24 << 8)
#define	CG5_LINE_I3D			(25 << 8)
#define	CG5_PGON_I2D			(26 << 8)
#define	CG5_PGON_I3D			(27 << 8)
#define	CG5_PGON_I3D_I			(28 << 8)
#define CG5_SET_VP_OFFSET		(29 << 8)
#define	CG5_MARKER_I2D			(30 << 8)
#define	CG5_MARKER_I3D			(31 << 8)
#define	CG5_FILL			(32 << 8)
#define	CG5_FILL_SHAPE			(33 << 8)
#define	CG5_FILL_Z			(34 << 8)
#define	CG5_FILL_Z_SHAPE		(35 << 8)
#define	CG5_GLYPH			(36 << 8)
#define	CG5_RASTER			(37 << 8)
#define	CG5_SHAPE			(38 << 8)
#define	CG5_SET_AREA_STYLE		(39 << 8)
#define	CG5_SET_BACKGROUND_COLOR	(40 << 8)
#define	CG5_SET_FILL_STYLE		(42 << 8)
#define	CG5_SET_LINE_STYLE		(43 << 8)
#define	CG5_SET_SHADE			(46 << 8)

/*	Cursors	*/
#define	CG5_SET_CURSOR_ENABLE		(22 << 8)
#define	CG5_SET_CURSOR_COLOR		(47 << 8)
#define	CG5_SET_CURSOR_POSITION		(48 << 8)
#define	CG5_SET_CURSOR_IMAGE		(49 << 8)

/*	Picking	*/
#define	CG5_CLEAR_PICK			(50 << 8)
#define	CG5_GET_PICK			(51 << 8)
#define	CG5_SET_PICK			(52 << 8)
#define	CG5_SET_PICK_ID			(53 << 8)
#define	CG5_SET_PICK_WINDOW		(54 << 8)

/*	used				(60 << 8) */

/*	max commands defined so far	*/
#define	CG5_MAX_CMDS	60

/*	Line command	*/
#define	CG5_LINE_DRAW	0
#define	CG5_LINE_MOVE	1
#define	CG5_TERMINATE	0x8000

/*	Marker command	*/
#define	CG5_MARKER_ELLIPSE_FILL	0
#define	CG5_MARKER_LINE		1
#define	CG5_MARKER_PGON		2
#define	CG5_MARKER_ELLIPSE	3

/*	Polygon command	*/
#define	CG5_PGON_DRAW		0
#define	CG5_PGON_CONTINUE	-1
#define	CG5_PGON_ABORT		-2

/*	SET_CLIP_SHAPE command	*/
#define	CG5_MAX_CLIP_RECTS	100

/*	SET_AREA_STYLE command	*/
#define	CG5_FILL_EVENODD	0
#define	CG5_FILL_NONZERO	1

/*	SET_FILL_STYLE command	*/
#define	CG5_FILL_SOLID		0
#define	CG5_FILL_TEXTURED	1
#define	CG5_FILL_OPAQUE_STIPPLED 2
#define	CG5_FILL_STIPPLED	3

/*	SET_HIDDEN_SURF command	*/
#define	CG5_HIDDEN_SURF_OFF	0x0
#define	CG5_HIDDEN_SURF_GT	0x2
#define	CG5_HIDDEN_SURF_LT	0x1
#define	CG5_HIDDEN_SURF_EQ	0x4
#define	CG5_HIDDEN_SURF_GE	0x6
#define	CG5_HIDDEN_SURF_LE	0x5
#define	CG5_HIDDEN_SURF_NE	0x3
#define	CG5_HIDDEN_SURF_REPLACE	0x7

#define	CG5_MAX_Z	0x7fff
 
/*	SET_LINE_CAP command	*/
#define	CG5_CAP_BUTT	0
#define	CG5_CAP_NOTLAST	1

/*	SET_LINE_PATTERN command	*/
#define	CG5_PAT_STARTPOINT	0x01
#define	CG5_PAT_ENDPOINT	0x02
#define	CG5_PAT_BALANCED	0x04
#define	CG5_PAT_GIVENPATTERN	0x08

#define	CG5_PAT_MAX_SIZE	16

/*	SET_LINE_STYLE command	*/
#define	CG5_LINE_SOLID		0
#define	CG5_LINE_DASHED		1
#define	CG5_LINE_DOUBLE_DASHED	2

/*	SET_ROP command	*/
#define	CG5_ROP_CLEAR		0x00
#define	CG5_ROP_NOR		0x02
#define	CG5_ROP_ERASE		0x04
#define	CG5_ROP_DRAW_INVERTED	0x06
#define	CG5_ROP_ERASE_REVERSED	0x08
#define	CG5_ROP_INVERT		0x0a
#define	CG5_ROP_XOR		0x0c
#define	CG5_ROP_NAND		0x0e
#define	CG5_ROP_AND		0x10
#define	CG5_ROP_EQUIVALENT	0x12
#define	CG5_ROP_NO_OP		0x14
#define	CG5_ROP_PAINT_INVERTED	0x16
#define	CG5_ROP_DRAW		0x18
#define	CG5_ROP_PAINT		0x1c
#define	CG5_ROP_PAINT_REVERSED	0x1a
#define	CG5_ROP_SET		0x1e

/*	SET_SHADE command	*/
#define CG5_SHADE_FLAT		0
#define	CG5_SHADE_GOURAUD	1

/*	SET_TEXTURE command	*/
#define	CG5_MAX_TEXTURE_SHORTS	1024

/*	GET_PICK command	*/
typedef struct
{
	short	pick_hit;
	unsigned int	pick_count;
	int	pick_id_0;
	int	pick_id_1;
} CG5_PICK_INFO;

/*	Constants for size limits on commands	*/

/*	Pixrect commands	*/
/* maximum # of 16 bit texture words for PR_PGON_TEX, PR_ROP_TEX* */
#define	CG5_MAX_PR_TEXTURE	2048


/* limits for PR_POLYLINE */
#define	CG5_MAX_BRUSH_WIDTH	181
#define	CG5_MAX_PAT_SEGS	16

#endif	cg5cmds_DEFINED
