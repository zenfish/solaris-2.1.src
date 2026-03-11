#ifndef	_XOL_OLG_H
#define	_XOL_OLG_H

#pragma	ident	"@(#)Olg.h	3.18 92/02/24 include/Xol SMI"	/* olg:Olg.h 1.6	*/

/*
 *        Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                    All rights reserved.
 *          Notice of copyright on this source code 
 *          product does not indicate publication. 
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
 * the U.S. Government is subject to restrictions as set forth 
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
 * and FAR 52.227-19 (c) (June 1987).
 *
 *    Sun Microsystems, Inc., 2550 Garcia Avenue,
 *    Mountain View, California 94043.
 *
 */


#include <Xol/OpenLook.h>
#include <Xol/Scrollbar.h>
#include <Xol/Slider.h>

#include <X11/Intrinsic.h>


#ifdef	__cplusplus
extern "C" {
#endif


typedef struct {
    unsigned char	width;	/* width of image */
    unsigned char	height;	/* height of image */
    unsigned char*	pData;	/* pointer to coordinate data */
} _OlgDesc;

typedef struct _OlgDevice {
    struct _OlgDevice*	next;	/* ptr to next device struct */
    unsigned int	refCnt;

    Screen*	scr;		/* display structure ptr */
    Boolean	threed;		/* current state  */

    GC		whiteGC;	/* white pixel of screen */
    GC		blackGC;	/* black pixel of screen */
    GC		grayGC;		/* gray pixel (solid) */
    GC		busyGC;		/* black with 15% stipple */
    GC		lightGrayGC;	/* white with 50% stipple */
    GC		dimGrayGC;	/* black with 50% stipple */
    GC		scratchGC;	/* a GC for others to play with */

    unsigned	horizontalStroke;	/* width of horizontal stroke */
    unsigned	verticalStroke;		/* width of vertical stroke */

    char*	descPath;		/* base name of description files */

    Pixmap	busyStipple;
    Pixmap	inactiveStipple;

    /* Push Pin pixmaps */
    Pixmap	pushpin2D;
    Dimension	widthPushpin2D;
    Dimension	heightPushpin2D;

    Pixmap	pushpin3D;
    Dimension	widthPushpin3D;
    Dimension	heightPushpin3D;

    /* check box pixmaps */
    Pixmap	checks;
    Dimension	widthChecks;
    Dimension	heightChecks;
    Dimension	widthCheckBox;
    Dimension	heightCheckBox;

    /* drop target pixmaps */
    Pixmap	dropTarget;
    Dimension	widthDropTarget;
    Dimension	heightDropTarget;
    Dimension	strokeDropTarget;

    /* miscellaneous arrows */
    _OlgDesc	arrowUp;
    _OlgDesc	arrowDown;
    _OlgDesc	arrowLeft;
    _OlgDesc	arrowRight;
    _OlgDesc	arrowText;

    /* Corner for oblong buttons */
    _OlgDesc	oblongB2UL;	/* 2-D corners */
    _OlgDesc	oblongB2UR;
    _OlgDesc	oblongB2LL;
    _OlgDesc	oblongB2LR;
    _OlgDesc	oblongB3UL;	/* 3-D corners */
    _OlgDesc	oblongB3UR;
    _OlgDesc	oblongB3LL;
    _OlgDesc	oblongB3LR;
    _OlgDesc	oblongDefUL;	/* default ring (2- and 3-D) */
    _OlgDesc	oblongDefUR;
    _OlgDesc	oblongDefLL;
    _OlgDesc	oblongDefLR;

    /* Small-radius rounded Corners for more rectangular things like
     * the abbreviated menu button
     */
    _OlgDesc	rect2UL;	/* 2-D */
    _OlgDesc	rect2UR;
    _OlgDesc	rect2LL;
    _OlgDesc	rect2LR;
    _OlgDesc	rect3UL;	/* 3-D */
    _OlgDesc	rect3UR;
    _OlgDesc	rect3LL;
    _OlgDesc	rect3LR;

    _OlgDesc	sliderVUL;	/* vertical slider */
    _OlgDesc	sliderVUR;
    _OlgDesc	sliderVLL;
    _OlgDesc	sliderVLR;
    _OlgDesc	sliderHUL;	/* horizontal slider */
    _OlgDesc	sliderHUR;
    _OlgDesc	sliderHLL;
    _OlgDesc	sliderHLR;

    /* 
     * Small-radius rounded Corners for abbrev menu buttons
     */
    _OlgDesc    abbrevB2UL;     /* 2-D */
    _OlgDesc    abbrevB2UR;
    _OlgDesc    abbrevB2LL;
    _OlgDesc    abbrevB2LR;
    _OlgDesc    abbrevB3UL;     /* 3-D */
    _OlgDesc    abbrevB3UR;
    _OlgDesc    abbrevB3LL;
    _OlgDesc    abbrevB3LR;

    /* metrics used to determine the sizes of various elements */
    char	lblOrigY;	/* amount from top of oblong default ring
				 * to offset label.
				 */
    char	lblCornerY;	/* amount from bottom of oblong default ring
				 * to offset label.
				 */

    char	rect2OrigX;	/* offsets of interior of small ring (2-D) */
    char	rect2OrigY;
    char	rect2CornerX;
    char	rect2CornerY;

    char	rect3OrigX;	/* offsets of interior of small ring (3-D) */
    char	rect3OrigY;
    char	rect3CornerX;
    char	rect3CornerY;

    /* point sizes of each object */
    Dimension	widthAbbrMenuB;		/* abbrev menu button dimensions */
    Dimension	heightAbbrMenuB;

    Dimension	downMenuMWidth;		/* down menu mark dimensions */
    Dimension	downMenuMHeight;
    Dimension	rightMenuMWidth;	/* right menu mark dimensions */
    Dimension	rightMenuMHeight;
    Dimension	menuMPad;		/* space between menu mark and lbl */

    Dimension	widthRectBut;		/* rectangular button dimensions */
    Dimension	heightRectBut;
    Dimension	vertPadRectBut;		/* space between font and the boarder */
    Dimension	horiPadRectBut;

    Dimension	widthSliderA;	/* Slider (anchor, elevator) dimensions */
    Dimension	heightSliderA;

    Dimension	widthSliderE;
    Dimension	heightSliderE;
    Dimension	sliderGap;	/* Gap between the anchor and the cable */

    Dimension	widthScrollBA;	/* Scrollbar (anchor, elevator) dimensions */
    Dimension	heightScrollBA;
    Dimension	heightScrollBE;
    Dimension	heightAbbrScrollBE; /* Abbrev Scrollbar (elevator) dimensions */
    Dimension	widthScrollCable; /* thickness of Scrollbar cable dimensions */

    char	scale;		/* rendering size */
    Colormap	cmap;		/* needed for caching */
    Cardinal	depth;
} _OlgDevice;

typedef union {
	Pixel			pixel;
	Pixmap			pixmap;
}			OlgBG;

typedef struct _OlgAttrs {
	int			refCnt;		/* reference count */
	Widget*			refWidgets;	/* list of referents */
	struct _OlgAttrs*	next;	/* pointer to next struct in list */

	Pixel			fg;		/* foreground pixel */
	OlgBG			bg;		/* background pixel or Pixmap */
	GC			bg0;		/* bg1, only lighter */
	GC			bg1;		/* User specified background */
	GC			bg2;		/* bg1, only a little darker */
	GC			bg3;		/* bg1, only much darker */
	_OlgDevice*		pDev;	/* pointer to device specific data */
	unsigned char		flags;
}			OlgAttrs;

typedef struct {
	char*			label;
	GC			normalGC;
	GC			inverseGC;
	XFontStruct*		font;
	char*			accelerator;
	char			mnemonic;
	unsigned char		justification;
	unsigned char		flags;
}			OlgTextLbl;

typedef union _OlgPixmapLabel {
	Pixmap			pixmap;
	XImage*			image;
}			_OlgPixmapLabel;

typedef struct {
	_OlgPixmapLabel		label;
	GC			normalGC;
	Pixel			stippleColor;
	unsigned char		justification;
	unsigned char		type;
	unsigned char		flags;
}			OlgPixmapLbl;

extern	unsigned int	_olgIs3d;

/* attributes defines */
#define OLG_BGPIXMAP	1
#define OLG_ALLOCBG0	2
#define OLG_ALLOCBG1	4
#define OLG_ALLOCBG2	8
#define OLG_ALLOCBG3	16

/* Scrollbar defines */
#define SB_POSITION	1
#define SB_BEGIN_ANCHOR	2
#define SB_END_ANCHOR	4
#define SB_PREV_ARROW	8
#define SB_NEXT_ARROW	16
#define SB_DRAG		32

/* Slider defines */
#define SL_POSITION	1
#define SL_DRAG		2
#define SL_BEGIN_ANCHOR	4
#define SL_END_ANCHOR	8

/* Oblong button defines */
#define OB_SELECTED	1
#define OB_DEFAULT	2
#define OB_BUSY		4
#define OB_INSENSITIVE	8
#define OB_MENUITEM	16
#define OB_MENUMARK	32
#define OB_MENU_R	OB_MENUMARK
#define OB_MENU_D	(OB_MENUMARK | 64)

/* Rectangular button defines */
#define RB_SELECTED	1
#define RB_DEFAULT	2
#define RB_DIM		4
#define RB_INSENSITIVE	8
#define RB_NOFRAME	16

/* Label defines */
#define TL_LEFT_JUSTIFY		0
#define TL_CENTER_JUSTIFY	1
#define TL_RIGHT_JUSTIFY 	2
#define TL_SELECTED		1
#define TL_POPUP		2

/* Image label defines */
#define PL_IMAGE	0
#define PL_PIXMAP	1
#define PL_BITMAP	2
#define PL_TILED	1
#define PL_INSENSITIVE	2

/* Abbreviated menu button defines */
#define AM_NORMAL	1
#define AM_SELECTED	2
#define AM_INSENSITIVE  4

/* Menu mark defines */
#define MM_DOWN		1
#define MM_CENTER	2
#define MM_INVERT	4

/* Pushpin defines */
#define PP_OUT		0
#define PP_IN		1
#define PP_DEFAULT	2

/* Checkbox defines */
#define	CB_CHECKED	1
#define CB_DIM		2
#define CB_PRESSED	4

/* Drop Target defines */
#define DT_INSENSITIVE	8

/* Rounded box defines */
#define RB_UP		1
#define RB_OMIT_LCAP	2
#define RB_OMIT_BCAP	4
#define RB_MONO		8

/* Filled Rounded box defines */
#define FB_UP		1
#define FB_BUSY		2
#define FB_OMIT_RCAP	4
#define FB_OMIT_TCAP	8
#define FB_OMIT_LCAP	16
#define FB_OMIT_BCAP	32

/* Bitmap type defines */
#define OLG_PUSHPIN_2D	0
#define OLG_PUSHPIN_3D	1
#define OLG_CHECKS	2
#define OLG_DROPTARGET	3

/* Miscellaneous Macros */
#define OlgGetBg1GC(p)	((p) ? (p)->bg1 : (GC) 0)
#define OlgGetBg2GC(p)	((p) ? (p)->bg2 : (GC) 0)
#define OlgGetBg3GC(p)	((p) ? (p)->bg3 : (GC) 0)
#define OlgGetFgGC(p)	((p) ? (p)->bg2 : (GC) 0)
#define OlgGetBrightGC(p)	((p) ? (p)->bg0 : (GC) 0)
#define OlgGetDarkGC(p)	((p) ? (p)->pDev->blackGC : (GC) 0)
#define OlgGetScratchGC(p)	((p) ? (p)->pDev->scratchGC : (GC) 0)
#define OlgGetHorizontalStroke(p)	((p) ? (p)->pDev->horizontalStroke:0)
#define OlgGetVerticalStroke(p)	((p) ? (p)->pDev->verticalStroke : 0)

#define OlgGetInactiveStipple(p)	\
		((p) ? (p)->pDev->inactiveStipple : (Pixmap) 0)

#define OlgGetScreen(p)	((p) ? (p)->pDev->scr : (Screen *) 0)


/*
 * External functions
 */

#if	defined(__STDC__) || defined(__cplusplus)

/* OlgAbbrev */

extern void		OlgDrawAbbrevMenuB(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, unsigned type);

extern void		OlgSizeAbbrevMenuB(Screen*  scr, OlgAttrs*  pInfo,
	Dimension* pWidth, Dimension* pHeight);


/* OlgAttr */

extern OlgAttrs*	OlgCreateAttrs(Widget w, Pixel fg, OlgBG*  bg,
	unsigned bgIsPixmap, unsigned scale);

extern void		OlgDestroyAttrs(Widget w, OlgAttrs*  pInfo);

extern void		OlgSetStyle3D(Screen*  scr, unsigned draw3d);


/* OlgCheck */

extern void		OlgDrawCheckBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, unsigned flags);

extern void		OlgSizeCheckBox(Screen*  scr, OlgAttrs*  pInfo,
	Dimension* pWidth, Dimension* pHeight);


/* OlgDropTarget */

extern void		OlgDrawDropTargetBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned flags);

extern void		OlgGetDropTargetBitmap(Screen*  scr, OlgAttrs*  pInfo,
	Pixmap* pixmap);

extern void		OlgSizeDropTarget(Screen*  scr, OlgAttrs*  pInfo,
	Dimension* width, Dimension* height);


/* OlgInit */

extern int		_OlgUpdateSizes(void);

extern _OlgDevice*	_OlgGetDeviceData(Widget w, int scale);

extern void		_OlgFreeDeviceData(Screen*  screen);

extern void		_OlgFreeDeviceDataRef(_OlgDevice*  dev);

extern void		_OlgGetBitmaps(Screen*  scr, OlgAttrs*  pInfo,
	unsigned bitmapType);


/* OlgLabel */

extern void		OlgDrawTextLabel(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, OlgTextLbl*  labeldata);

extern void		OlgSizeTextLabel(Screen*  scr, OlgAttrs*  pInfo,
	OlgTextLbl*  labeldata, Dimension* pWidth, Dimension* pHeight);

extern void		OlgDrawPixmapLabel(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, OlgPixmapLbl*  labeldata);

extern void		OlgSizePixmapLabel(Screen*  scr, OlgAttrs*  pInfo,
	OlgPixmapLbl*  labeldata, Dimension* pWidth, Dimension* pHeight);


/* OlgLines */

extern void		OlgDrawLine(Screen*  scr, int win, OlgAttrs*  pInfo,
	Position x, Position y, Dimension length, unsigned strokes,
	unsigned isVertical);

extern void		OlgDrawChiseledBox(Screen*  scr, int win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height);

extern void		OlgDrawVariableBorderBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned hStroke, unsigned vStroke,
	unsigned isPressed);

extern void		OlgDrawBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned isPressed);

extern void		OlgStippleBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height);


/* OlgOblong */

extern void		OlgDrawOblongButton(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, caddr_t label,
	void (*labelProc)(Screen* scr, Drawable win, OlgAttrs* pInfo,
		Position x, Position y,  Dimension width, Dimension height,
		OlgTextLbl* labeldata),
	unsigned flags);
	

extern void		OlgSizeOblongButton(Screen*  scr, OlgAttrs*  pInfo,
	caddr_t label,
	void (*sizeProc)(Screen* scr, OlgAttrs* pInfo, caddr_t label,
		Dimension* pWidth, Dimension* pHeight),
	unsigned flags,
	Dimension* pWidth, Dimension* pHeight);

extern unsigned		OlgDrawMenuMark(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned flags);


/* OlgPushpin */

extern void	OlgDrawPushPin(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned type);

extern void	OlgSizePushPin(Screen*  scr, OlgAttrs*  pInfo,
	Dimension* pWidth, Dimension* pHeight);

/* OlgRBox */

extern void	OlgDrawRBox(Screen*  scr, Drawable win, OlgAttrs*  pInfo,
	int x, int y, unsigned width, unsigned height, _OlgDesc*  ul,
	_OlgDesc*  ur, _OlgDesc*  ll, _OlgDesc*  lr, unsigned flags);

extern void	OlgDrawFilledRBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, int x, int y, unsigned width, unsigned height,
	_OlgDesc*  ul, _OlgDesc*  ur, _OlgDesc*  ll, _OlgDesc*  lr,
	unsigned flags);

extern void	OlgDrawObject(Screen*  scr, Drawable win, GC gc,
	_OlgDesc*  desc, Position x, Position y);


/* OlgRect */

extern void	_OlgDrawRectButton(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, caddr_t label,
	void (*labelProc)(Screen*  scr, Drawable win, OlgAttrs*  pInfo,
		Position x, Position y, Dimension width, Dimension height,
		OlgTextLbl*  labeldata),
	unsigned flags, unsigned hMargin, unsigned vMargin);

extern void	OlgDrawRectButton(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
				Dimension height, caddr_t label,
	void (*labelProc)(Screen*  scr, Drawable win, OlgAttrs*  pInfo,
		Position x, Position y, Dimension width, Dimension height,
		OlgTextLbl*  labeldata),
	unsigned flags);

extern void	OlgSizeRectButton(Screen*  scr, OlgAttrs*  pInfo, caddr_t label,
	void (*sizeProc)(Screen*  scr, OlgAttrs*  pInfo, caddr_t label,
		Dimension* pWidth, Dimension* pHeight),
	unsigned flags, Dimension* pWidth, Dimension* pHeight);


/* OlgScrollb */

extern void		 OlgDrawAnchor(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned isPressed);

extern void		 OlgDrawScrollbar(ScrollbarWidget sbw,
	OlgAttrs*  pInfo);

extern void		 OlgUpdateScrollbar(ScrollbarWidget sbw,
	OlgAttrs*  pInfo, unsigned flags);

extern void		 OlgSizeScrollbarAnchor(ScrollbarWidget sbw,
	OlgAttrs*  pInfo, Dimension* pWidth, Dimension* pHeight);

extern void		 OlgSizeScrollbarElevator(ScrollbarWidget sbw, 
	OlgAttrs*  pInfo, unsigned type, Dimension* pWidth,
	Dimension* pHeight);


/* OlgSlider */

extern void		 OlgDrawSlider(SliderWidget sw, OlgAttrs*  pInfo);

extern void		 OlgUpdateSlider(SliderWidget sw, OlgAttrs*  pInfo,
	unsigned flags);
	
extern void		 OlgSizeSliderAnchor(SliderWidget sw, OlgAttrs*  pInfo,
	Dimension* pWidth, Dimension* pHeight);

extern void		 OlgSizeSliderElevator(SliderWidget sw,
	OlgAttrs*  pInfo, Dimension* pWidth, Dimension* pHeight);

extern void		 OlgSizeSlider(SliderWidget sw, OlgAttrs*  pInfo,
	Dimension* pWidth, Dimension* pHeight);


/* RootShell */

extern Boolean		OlgIs3d(Screen* screen);

#else	/* __STDC__ || __cplusplus */

extern void		OlgDrawAbbrevMenuB();
extern void		OlgSizeAbbrevMenuB();

extern OlgAttrs* OlgCreateAttrs();
extern void		OlgDestroyAttrs();
extern void		OlgSetStyle3D();

extern void		OlgDrawCheckBox();
extern void		OlgSizeCheckBox();

extern void		OlgDrawDropTargetBox();
extern void		OlgGetDropTargetBitmap();
extern void		OlgSizeDropTarget();
extern int		_OlgUpdateSizes();
extern _OlgDevice*	_OlgGetDeviceData();
extern void		_OlgFreeDeviceData();
extern void		_OlgFreeDeviceDataRef();
extern void		_OlgGetBitmaps();
extern void		OlgDrawTextLabel();
extern void		OlgSizeTextLabel();
extern void		OlgDrawPixmapLabel();
extern void		OlgSizePixmapLabel();

extern void		OlgDrawLine();
extern void		OlgDrawChiseledBox();
extern void		OlgDrawVariableBorderBox();
extern void		OlgDrawBox();
extern void		OlgStippleBox();

extern void		OlgDrawOblongButton();
extern void		OlgSizeOblongButton();
extern unsigned		OlgDrawMenuMark();

extern void		OlgDrawPushPin();
extern void		OlgSizePushPin();

extern void		OlgDrawRBox();
extern void		OlgDrawFilledRBox();
extern void		OlgDrawObject();

extern void		_OlgDrawRectButton();
extern void		OlgDrawRectButton();
extern void		OlgSizeRectButton();

extern void		OlgDrawAnchor();
extern void		OlgDrawScrollbar();
extern void		OlgUpdateScrollbar();
extern void		OlgSizeScrollbarAnchor();
extern void		OlgSizeScrollbarElevator();
extern void		OlgDrawSlider();
extern void		OlgUpdateSlider();
extern void		OlgSizeSliderAnchor();
extern void		OlgSizeSliderElevator();
extern void		OlgSizeSlider();

extern Boolean		OlgIs3d();

#endif	/* __STDC__ || __cplusplus */


#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_OLG_H */
