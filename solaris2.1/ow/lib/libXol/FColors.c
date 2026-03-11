#pragma ident	"@(#)FColors.c	3.2	92/01/15 lib/libXol SMI"	/* flat:FColors.c 1.1	*/

/*
 *	Copyright (C) 1986,1991  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */
/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#include <stdio.h>

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>

#include <Xol/ColorChip.h>
#include <Xol/FColorsP.h>
#include <Xol/Olg.h>
#include <Xol/OpenLookP.h>


/*
 * Convenient macros:
 */
#define EXCLUSIVES_P(w)  ((FlatColorsWidget)(w))->exclusives
#define FLAT_P(w)        ((FlatColorsWidget)(w))->flat
#define EXCLUSIVES_IP(i) ((FlatColorsItem)(i))->exclusives
#define FLAT_IP(i)       ((FlatColorsItem)(i))->flat


/*
 * Resources:
 */
static XtResource	resources[] = {

#define offset(F)       XtOffsetOf(FlatColorsRec,F)

	/*
	 * Override some superclass resources:
	 */
    {
	XtNsameWidth, XtCSameWidth,
	XtROlDefine, sizeof(OlDefine), offset(flat.same_width),
	XtRImmediate, (XtPointer)OL_ALL
    },
    {
	XtNsameHeight, XtCSameHeight,
	XtROlDefine, sizeof(OlDefine), offset(flat.same_height),
	XtRImmediate, (XtPointer)OL_ALL
    },
    {
	XtNitemMinHeight, XtCItemMinHeight,
	XtRDimension, sizeof(Dimension), offset(flat.item_min_height),
	XtRString, (XtPointer)"23 vertical points"
    },
    {
	XtNitemMinWidth, XtCItemMinWidth,
	XtRDimension, sizeof(Dimension), offset(flat.item_min_width),
	XtRString, (XtPointer)"18 horizontal points"
    },

#undef	offset
};

/*
 * Translations and actions:
 */

/*
 * Note: since the 'augment' and 'override' directives don't work for
 * class translations, we have to copy the generic translations and then
 * append what we need.  See the ClassInitialize Procedure.
 */
#if	Xt_augment_works_right
static OLconst char	translations[] = "#augment\
	<Enter>:	OlAction() \n\
	<Leave>:	OlAction() \n\
	<BtnMotion>:	OlAction() \n\
";
#else
static OLconst char	translations[] = "\
	<Enter>:	OlAction() \n\
	<Leave>:	OlAction() \n\
	<BtnMotion>:	OlAction() \n\
";
#endif

/*
 * Local routines:
 */

static void		ClassInitialize OL_ARGS((
	void
));
static void		Initialize OL_ARGS((
	Widget			request,
	Widget			new,
	ArgList			args,
	Cardinal *		num_args
));
static void		Destroy OL_ARGS((
	Widget			w
));
static void		DrawItem OL_ARGS((
	Widget			w,
	FlatItem		item,
	OlFlatDrawInfo *	di
));
static void		ItemDimensions OL_ARGS((
	Widget			w,
	FlatItem		item,
	register Dimension *	p_width,
	register Dimension *	p_height
));

/*
 * Class record structure:
 */

FlatColorsClassRec	flatColorsClassRec = {
    /*
     * Core class:
     */
    {
    /* superclass          */	(WidgetClass)&flatExclusivesClassRec,
    /* class_name          */	"FlatColors",
    /* widget_size         */	sizeof(FlatColorsRec),
    /* class_initialize    */	ClassInitialize,
    /* class_part_initialize*/	NULL,
    /* class_inited        */	FALSE,
    /* initialize          */	Initialize,
    /* initialize_hook     */	NULL,
    /* realize             */	XtInheritRealize,
    /* actions             */	NULL,
    /* num_actions         */	0,
    /* resources           */	resources,
    /* num_resources       */	XtNumber(resources),
    /* xrm_class           */	NULLQUARK,
    /* compress_motion     */	TRUE,
    /* compress_exposure   */	TRUE,
    /* compress_enterleave */	TRUE,
    /* visible_interest    */	FALSE,
    /* destroy             */	Destroy,
    /* resize              */	XtInheritResize,
    /* expose              */	XtInheritExpose,
    /* set_values          */	NULL,
    /* set_values_hook     */	NULL,
    /* set_values_almost   */	XtInheritSetValuesAlmost,
    /* get_values_hook     */	NULL,
    /* accept_focus        */	XtInheritAcceptFocus,
    /* version             */	XtVersion,
    /* callback_offsets    */	NULL,
#if	Xt_augment_works_right
    /* tm_table            */	translations,
#else
    /* tm_table            */	NULL,
#endif
    /* query_geometry      */	XtInheritQueryGeometry,
    /* display_accelerator */	XtInheritDisplayAccelerator,
    /* extension           */	NULL
    },
    /*
     * Primitive class:
     */
    {
    /* reserved1           */	NULL,
    /* highlight_handler   */	XtInheritHighlightHandler,
    /* traversal_handler   */	XtInheritTraversalHandler,
    /* register_focus      */	NULL,
    /* activate            */	XtInheritActivateFunc,
    /* event_procs         */	NULL,
    /* num_event_procs     */	0,
    /* version             */	OlVersion,
    /* extension           */	NULL
    },
    /*
     * Flat class:
     */
    {
    /* item_resources      */	NULL,
    /* num_item_resources  */	0,
    /* required_resources  */	NULL,
    /* num_required_resources*/	0,
    /* quarked_items       */	NULL,
    /* part_size           */	sizeof(FlatColorsItemPart),
    /* part_offset         */	XtOffset(FlatColorsWidget,colors.item_part),
    /* part_in_rec_offset  */	XtOffset(FlatColorsItem,colors),
    /* rec_size            */	sizeof(FlatColorsItemRec),
    /* transparent_bg      */	True,
    /* analyze_items       */	NULL,
    /* draw_item           */	DrawItem,
    /* expand_item         */	NULL,
    /* get_draw_info       */	XtInheritFlatGetDrawInfo,
    /* get_index           */	XtInheritFlatGetIndex,
    /* item_accept_focus   */	XtInheritFlatItemAcceptFocus,
    /* item_activate       */	XtInheritFlatItemActivate,
    /* item_dimensions     */	ItemDimensions,
    /* item_get_values     */	NULL,
    /* item_highlight      */	XtInheritFlatItemHighlight,
    /* item_initialize     */	NULL,
    /* item_set_values     */	NULL,
    /* items_touched       */	NULL,
    /* layout_class        */	XtInheritFlatLayoutClass,
    /* layout              */	XtInheritFlatLayout,
    /* traverse_items      */	XtInheritFlatTraverseItems,
    /* reserved2           */	(XtPointer)0,
    /* reserved1           */	(XtPointer)0,
    /* extension           */	(XtPointer)0
    },
    {
    /* unused              */	0
    }
};

WidgetClass	flatColorsWidgetClass = (WidgetClass)&flatColorsClassRec;

/**
 ** ClassInitialize()
 **/

static void
#if	OlNeedFunctionPrototypes
ClassInitialize (
	void
)
#else
ClassInitialize ()
#endif
{
#if	Xt_augment_works_right
	return;
#else
	char *			t;


	t = XtMalloc(
	    strlen(translations) + strlen(_OlGenericTranslationTable) + 1
	);

	sprintf (t, "%s%s", translations, _OlGenericTranslationTable);
	flatColorsWidgetClass->core_class.tm_table = t;

	return;
#endif
} /* ClassInitialize */

/**
 ** Initialize()
 **/

static void
#if	OlNeedFunctionPrototypes
Initialize (
	Widget			request,
	Widget			new,
	ArgList			args,
	Cardinal *		num_args
)
#else
Initialize (request, new, args, num_args)
	Widget			request;
	Widget			new;
	ArgList			args;
	Cardinal *		num_args;
#endif
{
	_OlCreateColorChip (new);
	return;
} /* Initialize */

/**
 ** Destroy()
 **/

static void
#if	defined(OlNeedFunctionPrototypes)
Destroy (
	Widget			w
)
#else
Destroy (w)
	Widget			w;
#endif
{
	_OlDestroyColorChip (w);
	return;
} /* Destroy */

/**
 ** DrawItem()
 **/

static void
#if	OlNeedFunctionPrototypes
DrawItem (
	Widget			w,
	FlatItem		item,
	OlFlatDrawInfo *	di
)
#else
DrawItem (w, item, di)
	Widget			w;
	FlatItem		item;
	OlFlatDrawInfo *	di;
#endif
{
	Cardinal		item_index = item->flat.item_index;

	Boolean			draw_selected;

	unsigned int		flags      = 0;

	OlgAttrs *		item_attrs;

	void			(*ignore_draw_proc)();

	union {
		OlgTextLbl		text;
		OlgPixmapLbl		pixmap;
	}			ignore_label;

	_OlColorChipLabel	color;

	Dimension		margin = (EXCLUSIVES_P(w).menu_descendant? 1:0);


	if (!item->flat.mapped_when_managed)
		return;

	if (EXCLUSIVES_P(w).exclusive_settings) {
		draw_selected = (Boolean)
			((item_index == EXCLUSIVES_P(w).current_item &&
			!(EXCLUSIVES_P(w).none_set == True &&
			EXCLUSIVES_P(w).current_item == EXCLUSIVES_P(w).set_item))
					||
			(EXCLUSIVES_P(w).current_item == (Cardinal) OL_NO_ITEM &&
		     	EXCLUSIVES_IP(item).set == True) ? True : False);

	} else {
		draw_selected = (Boolean)
			((item_index == EXCLUSIVES_P(w).current_item &&
			  EXCLUSIVES_IP(item).set == False)
					||
	     		(EXCLUSIVES_P(w).current_item != item_index &&
			EXCLUSIVES_IP(item).set == True) ? True : False);
	}

	if (EXCLUSIVES_P(w).preview)
		draw_selected = (draw_selected == True ? False : True);

	if (draw_selected)
	        flags |= RB_SELECTED;

	if (
		EXCLUSIVES_P(w).default_item == item_index
	     || EXCLUSIVES_IP(item).is_default
	)
	        flags |= RB_DEFAULT;

	if (EXCLUSIVES_P(w).dim == True)
	        flags |= RB_DIM;

	if (!item->flat.sensitive || !XtIsSensitive(w)) {
	        flags |= RB_INSENSITIVE;
		color.insensitive = True;
	} else
		color.insensitive = False;

	_OlFlatSetupAttributes (
		w, item, di, &item_attrs,
		(XtPointer *)&ignore_label, &ignore_draw_proc
	);
	color.pixel = FLAT_IP(item).foreground;
	_OlgDrawRectButton (
		di->screen,
		di->drawable,
		item_attrs,
		di->x,     di->y,
		di->width, di->height,
		&color,
		_OlDrawColorChip,
		flags,
		margin, margin
	);

	return;
} /* DrawItem */

/**
 ** ItemDimensions()
 **/

static void
#if	OlNeedFunctionPrototypes
ItemDimensions (
	Widget			w,
	FlatItem		item,
	register Dimension *	p_width,
	register Dimension *	p_height
)
#else
ItemDimensions (w, item, p_width, p_height)
	Widget			w;
	FlatItem		item;
	register Dimension *	p_width;
	register Dimension *	p_height;
#endif
{
	if (p_width)
		*p_width = FLAT_P(w).item_min_width;
	if (p_height)
		*p_height = FLAT_P(w).item_min_height;
	return;
} /* ItemDimensions */
