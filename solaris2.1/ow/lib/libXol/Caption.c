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

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* XOL SHARELIB - start */
/* This header file must be included before anything else */
#ifdef SHARELIB
#include <Xol/libXoli.h>
#endif
/* XOL SHARELIB - end */

#ifndef	NOIDENT
#ident "@(#)Caption.c	3.9 91/12/06 lib/libXol SMI"
#ident	"@(#)caption:src/Caption.c	1.52"
#endif
/*
 *************************************************************************
 *
 * Description:	Open Look Caption Widget
 *		
 *******************************file*header*******************************
 */

#include	<stdio.h>
#include	<ctype.h>
#include	<X11/IntrinsicP.h>
#include	<X11/Xatom.h>
#include	<X11/StringDefs.h>
#include	<X11/Core.h>
#include	<X11/CompositeP.h>
#include	<Xol/OpenLookP.h>
#include 	<Xol/CaptionP.h>
#include	<Xol/OlDnDVCX.h>


/*
 *************************************************************************
 *
 * Forward Procedure definitions listed by category:
 *		1. Private Procedures
 *		2. Class   Procedures
 *		3. Action  Procedures
 *		4. Public  Procedures
 *
 **************************forward*declarations***************************
 */

					/* private procedures		*/

static void	PositionTextAndChild();
static void	SetTextWidthAndHeight();
static void	GetGCs();
static void	GetWidthAndHeight();
static void	DrawCaptionText();
static Boolean	CvtStringToChar();

					/* class procedures		*/

static void	Initialize();
static void	Redisplay();
static void	Destroy();
static Boolean	SetValues();
static void	ClassInitialize();
static XtGeometryResult	GeometryManager();
static void	InsertChild();
static Boolean	ChangeManaged();
static Boolean	ActivateWidget OL_ARGS((Widget, OlVirtualName, XtPointer));
					/* action procedures		*/
					/* public procedures		*/

/*
 *************************************************************************
 *
 * Define global/static variables and #defines, and
 * Declare externally referenced variables
 *
 *****************************file*variables******************************
 */

#define offset(field) XtOffset(CaptionWidget, field)

static Dimension	def_space = 4;

#define BYTE_OFFSET	XtOffsetOf(CaptionRec, caption.dyn_flags)
static _OlDynResource dyn_res[] = {
{ { XtNfontColor, XtCFontColor, XtRPixel, sizeof(Pixel), 0,
	 XtRString, XtDefaultForeground }, BYTE_OFFSET,
	 OL_B_CAPTION_FONTCOLOR, NULL },
};
#undef BYTE_OFFSET

/*
 *************************************************************************
 *
 * Define Resource list associated with the Widget Instance
 *
 ****************************widget*resources*****************************
 */

static XtResource resources[] = {

	{XtNfontColor, XtCFontColor, XtRPixel, sizeof(Pixel),
		offset(caption.fontcolor), XtRString, XtDefaultForeground},

	{XtNfont,  XtCFont, XtRFontStruct, sizeof(XFontStruct *),
		offset(caption.font),XtRString, (XtPointer)OlDefaultBoldFont},

	{XtNlabel, XtCLabel, XtRString, sizeof(String),
		offset(caption.label), XtRString, NULL},

	{XtNposition, XtCPosition, XtROlDefine, sizeof(OlDefine),
		offset(caption.position), XtRImmediate,
 		(XtPointer) ((OlDefine) OL_LEFT) },

	{XtNalignment, XtCAlignment, XtROlDefine, sizeof(OlDefine),
		offset(caption.alignment), XtRImmediate, 
 		(XtPointer) ((OlDefine) OL_CENTER) },

	{XtNspace, XtCSpace, XtRDimension, sizeof(Dimension),
		offset(caption.space), XtRDimension, (XtPointer) &def_space},

	{XtNcaptionWidth, XtCCaptionWidth, XtRDimension, sizeof(Dimension),
		offset(caption.caption_width), XtRDimension, NULL},

	{XtNmnemonic, XtCMnemonic, OlRChar, sizeof(char),
		offset(caption.mnemonic), XtRImmediate, (XtPointer) '\0'},

	{XtNrecomputeSize, XtCRecomputeSize, XtRBoolean, sizeof(Boolean),
		offset(caption.recompute_size), XtRString, "TRUE" },

};

/*
 *************************************************************************
 *
 * Define Class Record structure to be initialized at Compile time
 *
 ***************************widget*class*record***************************
 */

CaptionClassRec captionClassRec = {
  {
/* core_class fields */	
	/* superclass	  	*/	(WidgetClass) &managerClassRec,
	/* class_name	  	*/	"Caption",
	/* widget_size	  	*/	sizeof(CaptionRec),
	/* class_initialize   	*/	ClassInitialize,
	/* class_part_init	*/	NULL,
	/* class_inited?	*/	FALSE,
	/* initialize	  	*/	Initialize,
	/* initialize_hook	*/	NULL,
	/* realize	  	*/	XtInheritRealize,
	/* actions		*/	NULL,
	/* num_actions		*/	0,
	/* resources	  	*/	resources,
	/* num_resources	*/	XtNumber(resources),
	/* xrm_class	  	*/	NULLQUARK,
	/* compress_motion 	*/	TRUE,
	/* compress_exposure  	*/	TRUE,
	/* compress_enterleave	*/	TRUE,
	/* visible_interest	*/	FALSE,
	/* destroy	  	*/	Destroy,
	/* resize	  	*/	XtInheritResize,
	/* expose	  	*/	Redisplay,
	/* set_values	  	*/	SetValues,
	/* set_values_hook	*/	NULL,
	/* set_values_almost	*/	XtInheritSetValuesAlmost,
	/* get_values_hook	*/	NULL,
	/* accept_focus	 	*/	XtInheritAcceptFocus,
	/* version		*/	XtVersion,
	/* callback_private   	*/	NULL,
	/* tm_table	   	*/	XtInheritTranslations,
	/* query_geometr	*/	NULL,
	/* display_accelerator	*/	NULL,
	/* extension		*/	NULL
  },
  { /* composite_class fields */
	/* geometry_manager   */	(XtGeometryHandler) GeometryManager,
	/* change_managed     */	(XtWidgetProc) ChangeManaged,
	/* insert_child       */	(XtWidgetProc) InsertChild,
	/* delete_child       */	XtInheritDeleteChild,
	/* extension	      */	NULL
  },{
/* constraint_class fields */
    /* resources	  */	(XtResourceList)NULL,
    /* num_resources	  */	0,
    /* constraint_size	  */	0,
    /* initialize	  */	(XtInitProc)NULL,
    /* destroy		  */	(XtWidgetProc)NULL,
    /* set_values	  */	(XtSetValuesFunc)NULL
  },{
/* manager_class fields   */
    /* highlight_handler  */	NULL,
    /* reserved		  */	NULL,
    /* reserved		  */	NULL,
    /* traversal_handler  */    NULL,
    /* activate		  */    ActivateWidget,
    /* event_procs	  */    NULL,
    /* num_event_procs	  */	0,
    /* register_focus	  */	NULL,
    /* reserved		  */	NULL,
    /* version		  */	OlVersion,
    /* extension	  */	NULL,
    /* dyn_data		  */	{ dyn_res, XtNumber(dyn_res) },
    /* transparent_proc	  */	_OlDefaultTransparentProc,
  }
};

/*
 *************************************************************************
 *
 * Public Widget Class Definition of the Widget Class Record
 *
 *************************public*class*definition*************************
 */

WidgetClass captionWidgetClass = (WidgetClass)&captionClassRec;

/*
 *************************************************************************
 *
 * Private Procedures
 *
 ***************************private*procedures****************************
 */


/*
 *************************************************************************
 *
 * SetTextWidthAndHeight - Calculate width and height of displayed text 
 * in pixels
 *
 ***************************private*procedures****************************
 */

static void 
SetTextWidthAndHeight(cw)
CaptionWidget cw;
{

	OlgTextLbl	labeltext;
	CaptionPart	*cwp = &(cw->caption);

	labeltext.label = cwp->label;
	labeltext.normalGC = cwp->normal_GC;
	labeltext.inverseGC = cwp->hilite_GC;
	labeltext.font = cwp->font;
	labeltext.accelerator = 0;
	labeltext.mnemonic = cwp->mnemonic;
	labeltext.justification = 0;
	labeltext.flags = 0;

	OlgSizeTextLabel (	XtScreen(cw),
				cwp->pAttrs,
				&labeltext,
				&(cwp->caption_width), &(cwp->caption_height));
}

/*
 *************************************************************************
 *
 * GetGCs
 *
 ***************************private*procedures****************************
 */

static void 
GetGCs(cw)
CaptionWidget cw;
{
	XGCValues	values;
	XtGCMask	valueMask = GCForeground | GCBackground | GCFont;

	values.foreground	= cw->caption.fontcolor;
	values.font		= cw->caption.font->fid;
	values.background	= cw->core.background_pixel;
	cw->caption.normal_GC = XtGetGC(
					(Widget)cw,
					valueMask,
					&values);

	values.foreground	= cw->core.background_pixel;
	values.background	= cw->caption.fontcolor;
	cw->caption.hilite_GC = XtGetGC(
					(Widget)cw,
					valueMask,
					&values);
}


/*
 *************************************************************************
 *
 * PositionTextAndChild - Figure positions for text and child and put
 * them there.
 *
 ***************************private*procedures****************************
 */

static void
PositionTextAndChild(w, isSensitive)
CaptionWidget w;
Boolean isSensitive;
{
	Widget	child = NULL;
	Position textx = 0, texty = 0;
	Position childx = 0, childy = 0;

	if (w -> composite.num_children == 0)
		goto DRAW;

      	child = w->composite.children[0];

	if (*(w->caption.label) == NULL)
		goto CONFIGURE;

/*
** Calculate X positions:
*/

	switch (w->caption.position) {

	case OL_TOP:
	case OL_BOTTOM:
		if (child->core.width > w->caption.caption_width) {
			childx = 0;
			switch (w->caption.alignment) {
			case OL_LEFT:
				textx = 0;
				break;
			case OL_RIGHT:
				textx = (int) (child->core.width - 
						w->caption.caption_width);
				break;
			case OL_CENTER:
				textx = (int) (child->core.width - 
						w->caption.caption_width) /2;
				break;
			}
		}
		else {
			textx = 0;
			switch (w->caption.alignment) {
			case OL_LEFT:
				childx = 0;
				break;
			case OL_RIGHT:
				childx = (int) (w->caption.caption_width -
						child->core.width);
				break;
			case OL_CENTER:
				childx = (int) (w->caption.caption_width -
						child->core.width) / 2;
				break;
			}
		}
		break;

	case OL_LEFT:
		textx = 0;
		childx =(int) (w->caption.caption_width + w->caption.space);
		break;

	case OL_RIGHT:
		textx = (int) (child->core.width + w->caption.space);
		childx = 0;
		break;

	default:
		OlWarning("caption:	illegal position\n");
		break;
	}

/*
** Calculate Y positions
*/

	switch (w->caption.position) {
	case OL_TOP:
		texty = 0;
		childy = (int) (w->caption.caption_height + w->caption.space);
		break;

	case OL_BOTTOM:
		texty = (int) (child->core.height + w->caption.space);
		childy = 0;
		break;

	case OL_LEFT:
	case OL_RIGHT:
		switch (w->caption.alignment) {
		case OL_TOP:
			texty = 0;
			childy = 0;
			break;
		case OL_CENTER:
			if (child->core.height > w->caption.caption_height) {
				texty = (int) (child->core.height -
						w->caption.caption_height) / 2;
				childy = 0;
			}
			else {
				texty = 0;
				childy = (int) (w->caption.caption_height -
						child->core.height) / 2;
			}
			break;
		case OL_BOTTOM:
			if (child->core.height > w->caption.caption_height) {
				texty = (int) (child->core.height - 
						w->caption.caption_height);
				childy = 0;
			}
			else {
				texty = 0;
				childy = (int) (w->caption.caption_height -
						child->core.height);
			}
			break;
		}
		break;
	}

DRAW:

	w->caption.caption_x = textx;
	w->caption.caption_y = texty;

	DrawCaptionText(w, isSensitive);

CONFIGURE:

	if (XtIsRealized((Widget)w) && child) {
		_OlDnDSetDisableDSClipping(child, True);
		XtConfigureWidget (child,
			childx, childy,
			child -> core.width, child -> core.height,
			child -> core.border_width);
		_OlDnDSetDisableDSClipping(child, False);
		OlDnDWidgetConfiguredInHier(child);
	}
}

/*
**  Draw caption's text
*/

static void
DrawCaptionText(cw, isSensitive)
CaptionWidget cw;
Boolean isSensitive;
{
	OlgTextLbl	labeltext;
	CaptionPart	*cwp = &(cw->caption);

	if (!XtIsRealized((Widget)cw))
		return;

	labeltext.label = cwp->label;
	labeltext.normalGC = cwp->normal_GC;
	labeltext.inverseGC = cwp->hilite_GC;
	labeltext.font = cwp->font;
	labeltext.accelerator = 0;
	labeltext.mnemonic = cwp->mnemonic;
	labeltext.justification = 0;
	labeltext.flags = 0;

	if (!isSensitive) {
		GC  gc = OlgGetScratchGC (cwp->pAttrs);
		Display *dpy = DisplayOfScreen(OlgGetScreen (cwp->pAttrs));
		XCopyGC (dpy, labeltext.normalGC, ~0, gc);
		XSetStipple (dpy, gc, OlgGetInactiveStipple(cwp->pAttrs));
		XSetFillStyle (dpy, gc, FillStippled);
		labeltext.normalGC = gc;
	}

	OlgDrawTextLabel (	XtScreen(cw), XtWindow(cw),
				cwp->pAttrs,
				cwp->caption_x, cwp->caption_y,
				cwp->caption_width, cwp->caption_height,
				&labeltext);
}


/*
 *************************************************************************
 *
 * Class Procedures
 *
 ****************************class*procedures*****************************
 */

static void
ClassInitialize()
{
	XtSetTypeConverter(XtRString, OlRChar, CvtStringToChar,
			   (XtConvertArgList)NULL, (Cardinal)NULL,
			   XtCacheNone, (XtDestructor)NULL);

	_OlAddOlDefineType ("left",   OL_LEFT);
	_OlAddOlDefineType ("center", OL_CENTER);
	_OlAddOlDefineType ("right",  OL_RIGHT);
	_OlAddOlDefineType ("top",    OL_TOP);
	_OlAddOlDefineType ("bottom", OL_BOTTOM);
}


/*
 *************************************************************************
 *
 * Initialize
 *
 *************************************************************************
 */

/* ARGSUSED */
static void 
Initialize(request, new, args, num_args)
Widget request, new;
ArgList		args;
Cardinal *	num_args;
{
	CaptionWidget cw = (CaptionWidget) new;
	char	*temp;

	if (cw->caption.label != NULL) {
		temp = (char *) XtMalloc(_OlStrlen(cw->caption.label)+1),
		strcpy( temp, (char *) cw->caption.label );
		cw->caption.label = temp;
	}
	else
		cw->caption.label = cw->core.name;

	if (cw->caption.mnemonic) {
		if (_OlAddMnemonic(new, (XtPointer)0, cw->caption.mnemonic) != OL_SUCCESS) {
			cw->caption.mnemonic = 0;
		}
	}

	GetGCs(cw);

	cw->caption.pAttrs = 
		OlgCreateAttrs (	cw,
					cw->caption.fontcolor,
					&(cw->core.background_pixel),
					False,
					OL_DEFAULT_POINT_SIZE);

	SetTextWidthAndHeight(cw);

	if (cw->core.width == 0) {
		cw->core.width = cw->caption.caption_width;
	}
			
	if (cw->core.height == 0) {
		cw->core.height = cw->caption.caption_height;
	}

} /* Initialize */


static void
Destroy(widget)
CaptionWidget widget;
{
	if (widget->caption.label != widget->core.name) {
		XtFree( (char *)widget->caption.label );
	}
	OlgDestroyAttrs((Widget)widget, widget->caption.pAttrs);
}


/*
 *************************************************************************
 *
 * Redisplay (do we need this?)
 *
 *************************************************************************
 */

static void 
Redisplay(w, event, region)
Widget w;
XEvent *event;
Region region;
{
	PositionTextAndChild((CaptionWidget)w, XtIsSensitive(w));
}

/*
 *************************************************************************
 *
 * SetValues - look for changing caption text.
 *
 *************************************************************************
 */

/* ARGSUSED */
static Boolean 
SetValues(current, request, new, args, num_args)
Widget current, request, new;
ArgList		args;
Cardinal *	num_args;
{
	CaptionWidget curcw = (CaptionWidget) current;
	CaptionWidget reqcw = (CaptionWidget) request;
	CaptionWidget newcw = (CaptionWidget) new;
	Boolean needs_redisplay = False;
	Dimension	requestHeight, requestWidth;


	if (newcw->caption.mnemonic != curcw->caption.mnemonic) {
		if (curcw->caption.mnemonic)
			_OlRemoveMnemonic(new, (XtPointer)0, False,
					  curcw->caption.mnemonic);
		if (newcw->caption.mnemonic)
			if (_OlAddMnemonic(new, (XtPointer)0,
					newcw->caption.mnemonic) != OL_SUCCESS)
				newcw->caption.mnemonic = 0;
		needs_redisplay = True;
	}

	if (curcw->caption.label != newcw->caption.label) {
		if (curcw->caption.label != curcw->core.name)
			XtFree( (char *)curcw->caption.label );

		if (newcw->caption.label == NULL) {
			newcw->caption.label = newcw->core.name;
		}
		else {
			newcw->caption.label = XtNewString(newcw->caption.label);
		}

		needs_redisplay = True;
	}

	if (needs_redisplay || (curcw->caption.font != newcw->caption.font) ) {
		SetTextWidthAndHeight(newcw);
		needs_redisplay = True;
	}

	if (XtIsSensitive((Widget)curcw) != XtIsSensitive((Widget)newcw))
		needs_redisplay = True;

	if (curcw->caption.recompute_size != newcw->caption.recompute_size)
		needs_redisplay = True;

	if (needs_redisplay && newcw->caption.recompute_size) {
		Dimension new_width, new_height;
		GetWidthAndHeight(newcw, &new_width, &new_height);
		newcw->core.width = new_width;
		newcw->core.height = new_height;
	}

	/*
	 * Refuse a size of 0.
	 */
	if (newcw->core.width == 0)
		newcw->core.width = 1;
	if (newcw->core.height == 0)
		newcw->core.height = 1;

	if (curcw->caption.fontcolor != newcw->caption.fontcolor
	|| curcw->core.background_pixel != newcw->core.background_pixel
	|| curcw->caption.font->fid != newcw->caption.font->fid) {

		XtDestroyGC(curcw->caption.normal_GC);
		XtDestroyGC(curcw->caption.hilite_GC);
		GetGCs(newcw);
		needs_redisplay = True;
	}

	return( needs_redisplay );
}

/*
 *************************************************************************
 *
 * InsertChild - Make certain we don't get more than one child.
 *
 *************************************************************************
 */

static void
InsertChild (w)
Widget w;
{
	int	i;
	CaptionWidget	cw = (CaptionWidget)XtParent(w);
	XtWidgetProc	insert_child = ((CompositeWidgetClass)
	(captionClassRec.core_class.superclass))->composite_class.insert_child;

	for (i = 0; i < cw->composite.num_children; i++) {
		if ((cw->composite.children[i])->core.being_destroyed != False)
			OlError("The Caption widget takes only one child\n");
	}

	if (insert_child)
		(*insert_child)(w);
}



static void
GetWidthAndHeight(w,pwidth,pheight)
CaptionWidget	w;
Dimension		*pwidth, *pheight;
{

	if (w->composite.num_children == 0) {
		*pwidth =  w->caption.caption_width;
		*pheight =  w->caption.caption_height;
	}

	else if (*(w->caption.label) == NULL) {
		*pwidth = (w->composite.children[0])->core.width;
		*pheight = (w->composite.children[0])->core.height;
	}

	else if (	w->caption.position == OL_TOP || 
		w->caption.position == OL_BOTTOM) {

#ifdef oldcode /* the code below causes ANSI C warning */
		*pwidth = _OlMax(  w->caption.caption_width, 
				    ((w->composite.children[0])->core.width +
				     2 * (w->composite.children[0])->core.border_width));
#endif
		int	v1, v2;

		v1 = w->caption.caption_width;
		v2 = (w->composite.children[0])->core.width +
			2 * (w->composite.children[0])->core.border_width;

		*pwidth = _OlMax(v1, v2);

		*pheight = w->caption.caption_height + 
				(w->composite.children[0])->core.height + 
				2 * (w->composite.children[0])->core.border_width + 
				w->caption.space;
	}
	else {
		int	v1, v2;

		*pwidth = w->caption.caption_width + 
				(w->composite.children[0])->core.width + 
				2 * (w->composite.children[0])->core.border_width + 
				w->caption.space;

		v1 = w->caption.caption_height;
		v2 = (w->composite.children[0])->core.height +
			(w->composite.children[0])->core.border_width;
		*pheight = _OlMax(v1, v2) + 1;	

#ifdef oldcode /* the code below causes ANSI C warning */
		*pheight = _OlMax(  w->caption.caption_height, 
				     ((w->composite.children[0])->core.height +
				     (w->composite.children[0])->core.border_width)) + 1;
#endif
	}
}

/*
 *************************************************************************
 *
 * Resize myself as the child changes.
 *
 *************************************************************************
 */

static Boolean
ChangeManaged (w)
CaptionWidget w;

{
	Dimension	requestwidth, replywidth;
	Dimension	requestheight, replyheight;

	GetWidthAndHeight(w,&requestwidth,&requestheight);

	PositionTextAndChild(w, XtIsSensitive((Widget)w));

	_OlDnDSetDisableDSClipping((Widget)w, True);
	switch (XtMakeResizeRequest ((Widget) w, requestwidth, requestheight,
				                &replywidth, &replyheight)) {
		case XtGeometryDone:
		case XtGeometryYes:
				_OlDnDSetDisableDSClipping((Widget)w, False);
				OlDnDWidgetConfiguredInHier((Widget)w);
			return (True);

		case XtGeometryNo:
/*
** This picks up the case where parent answers "No" but sets replyHeight and 
** replyWidth to what I asked for.  Don't ask why; I don't understand either.
*/
			if ((replywidth <= w->core.width) &&
	    			(replyheight <= w->core.height)) {
				_OlDnDSetDisableDSClipping((Widget)w, False);
				OlDnDWidgetConfiguredInHier((Widget)w);
	    			return (True);
			}
			else 
				_OlDnDSetDisableDSClipping((Widget)w, False);
				return (False);
	}

}

/*
 *************************************************************************
 *
 * GeometryManager - About as simple as they come.
 *
 *************************************************************************
 */

static XtGeometryResult 
GeometryManager(w, request, reply)
Widget		w;
XtWidgetGeometry	*request;
XtWidgetGeometry	*reply;
{
	Dimension	width, height, borderWidth;
	CaptionWidget cw;

/*
** Ensure all three fields in the request are valid
*/
	if (request->request_mode & (CWWidth | CWHeight | CWBorderWidth)) {
		if ((request->request_mode & CWWidth) == 0)
			request->width = w->core.width;
		if ((request->request_mode & CWHeight) == 0)
			request->height = w->core.height;
		if ((request->request_mode & CWBorderWidth) == 0)
			request->border_width = w->core.border_width;
	}

/*
** Save current size of child.
*/
	width = w->core.width;
	w->core.width = request->width;
	height = w->core.height;
	w->core.height = request->height;
	borderWidth = w->core.border_width;
	w->core.border_width = request->border_width;

/*
** See if we can accept the new size for the child.  If yes, configure
** the child to new size.  If no, put it back to the way it was.
*/
	cw = (CaptionWidget) w->core.parent;

	_OlDnDSetDisableDSClipping((Widget)cw, True);
	if (ChangeManaged(cw) == True) {
		XtResizeWidget (	w,
					request->width, 
					request->height,
					w->core.border_width);
		_OlDnDSetDisableDSClipping((Widget)cw, False);
		OlDnDWidgetConfiguredInHier((Widget)cw);
		return (XtGeometryYes);
	}
	else {
		w->core.width = width;
		w->core.height = height;
		w->core.border_width = borderWidth;
		_OlDnDSetDisableDSClipping((Widget)cw, False);
		return (XtGeometryNo);
	}
}

/*
 *************************************************************************
 * ActivateWidget - this procedure allows external forces to activate this
 * widget indirectly.
 ****************************procedure*header*****************************
*/
/* ARGSUSED */
static Boolean
ActivateWidget OLARGLIST((w, type, data))
	OLARG(Widget,		w)
	OLARG(OlVirtualName,	type)
	OLGRA(XtPointer,	data)
{
	CaptionWidget cw = (CaptionWidget) w;

	if (cw -> composite.num_children == 0) {
		return(True);
	}

	if (OlCallAcceptFocus(cw->composite.children[0], CurrentTime)) {
		OlMoveFocus (cw->composite.children[0], OL_IMMEDIATE, CurrentTime);
	}

	OlActivateWidget(cw->composite.children[0], OL_SELECTKEY, NULL);

	return(True);
} /* END OF ActivateWidget() */

/*
 *************************************************************************
 * CvtStringToChar - this routine converts a string to a mnemonic
 ****************************procedure*header*****************************
 */
static Boolean
CvtStringToChar(dpy, args, num_args, from_val, to_val, converter_data)
	Display		*dpy;
	XrmValue	*args;
	Cardinal	*num_args;
	XrmValue *	from_val;
	XrmValue *	to_val;
	XtPointer	*converter_data;
{
	static char	mnemonic;


	mnemonic = *((char *) from_val->addr);
	
	if ((char *)(to_val->addr) == (char *)NULL ||
	    to_val->size != sizeof(mnemonic)) {
		to_val->addr = (caddr_t) &mnemonic;
		to_val->size = sizeof(mnemonic);
	} else
		*((char *)(to_val->addr)) = mnemonic;

	return (True);
} /* END OF CvtStringToChar() */
