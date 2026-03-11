/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef	NOIDENT
#ident	"@(#)flat:FCheckBox.c	1.14.1.16"
#endif

/*
 *************************************************************************
 *
 * Description:
 *	This file contains the source code for the flat checkbox
 *	containers.
 *
 ******************************file*header********************************
 */

						/* #includes go here	*/

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>
#include <Xol/OpenLookP.h>
#include <Xol/FCheckBoxP.h>
#include <Xol/Font.h>
#include <Xol/Error.h>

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

					/* class procedures		*/

static void	DrawItem();		/* Draws a single item		*/
static Cardinal	GetIndex OL_ARGS((Widget, Position, Position, Boolean));
static void	Initialize();		/* Initializes instance		*/
static void	ItemDimensions();	/* determines sub-object's size	*/
static Boolean	ItemSetValues();	/* sub-object data monitoring	*/
static Boolean	SetValues();		/* instance data monitoring	*/

					/* action procedures		*/

/* There are no action procedures */

					/* public procedures		*/

/* There are no public procedures */

/*
 *************************************************************************
 *
 * Define global/static variables and #defines, and
 * Declare externally referenced variables
 *
 *****************************file*variables******************************
 */

#define	PADDING		4	/* point size padding for default font	*/

#define W_CNAME(w)	(XtClass(w)->core_class.class_name)

#define FPART(w) (&((FlatWidget)(w))->flat)
#define FCPART(w) (&((FlatWidgetClass)XtClass(w))->flat_class)
#define FEPART(w)  (&((FlatExclusivesWidget)(w))->exclusives)
#define FECPART(w) (&((FlatExclusivesWidgetClass)XtClass(w))->exclusives_class)
#define FCBPART(w)  (&((FlatCheckBoxWidget)(w))->checkbox)
#define FCBCPART(w) (&((FlatCheckBoxWidgetClass)XtClass(w))->checkbox_class)
#define FEIPART(i)  (&((FlatExclusivesItem)(i))->exclusives)

				/* Define the resources for a sub-object*/

#define OFFSET(base, field)	XtOffsetOf(base, checkbox.item_part.field)

#define ITEM_RESOURCES(base)\
\
	{ XtNposition, XtCPosition, XtROlDefine, sizeof(OlDefine),\
	  OFFSET(base,position), XtRImmediate,\
	  (XtPointer) ((OlDefine) OL_LEFT) }
/* End of ITEM_RESOURCES macro definition */

/*
 *************************************************************************
 *
 * Define Translations and Actions
 *
 ***********************widget*translations*actions***********************
 */

/*
 *************************************************************************
 *
 * Define Resource list associated with the Widget Instance
 *
 ****************************widget*resources*****************************
 */

static XtResource
resources[] = {
	{ XtNexclusives, XtCExclusives, XtRBoolean, sizeof(Boolean),
	  XtOffsetOf(FlatCheckBoxRec, exclusives.exclusive_settings),
	  XtRImmediate, (XtPointer) False },

	ITEM_RESOURCES(FlatCheckBoxRec)
};

				/* Define Resources for sub-objects	*/

#undef OFFSET
#define OFFSET(base,field) XtOffsetOf(base,checkbox.field)

static XtResource
item_resources[] = {
	ITEM_RESOURCES(FlatCheckBoxItemRec)
};

/*
 *************************************************************************
 *
 * Define Class Record structure to be initialized at Compile time
 *
 ***************************widget*class*record***************************
 */

FlatCheckBoxClassRec
flatCheckBoxClassRec = {
    {
	(WidgetClass)&flatExclusivesClassRec,	/* superclass		*/
	"FlatCheckBox",				/* class_name		*/
	sizeof(FlatCheckBoxRec),		/* widget_size		*/
	NULL,					/* class_initialize	*/
	NULL,					/* class_part_initialize*/
	FALSE,					/* class_inited		*/
	Initialize,				/* initialize		*/
	NULL,					/* initialize_hook	*/
	XtInheritRealize,			/* realize		*/
	NULL,					/* actions		*/
	(Cardinal)0,				/* num_actions		*/
	resources,				/* resources		*/
	XtNumber(resources),			/* num_resources	*/
	NULLQUARK,				/* xrm_class		*/
	TRUE,					/* compress_motion	*/
	TRUE,					/* compress_exposure	*/
	TRUE,					/* compress_enterleave	*/
	FALSE,					/* visible_interest	*/
	NULL,					/* destroy		*/
	XtInheritResize,			/* resize		*/
	XtInheritExpose,			/* expose		*/
	SetValues,				/* set_values		*/
	NULL,					/* set_values_hook	*/
	XtInheritSetValuesAlmost,		/* set_values_almost	*/
	NULL,					/* get_values_hook	*/
	XtInheritAcceptFocus,			/* accept_focus		*/
	XtVersion,				/* version		*/
	NULL,					/* callback_offsets	*/
	XtInheritTranslations,			/* tm_table		*/
	NULL,					/* query_geometry	*/
	NULL,					/* display_accelerator	*/
	NULL					/* extension		*/
    }, /* End of Core Class Part Initialization */
    {
	NULL,					/* reserved1		*/
	XtInheritHighlightHandler,		/* highlight_handler	*/
	XtInheritTraversalHandler,		/* traversl_handler	*/
	NULL,					/* register_focus	*/
	XtInheritActivateFunc,			/* activate		*/
	NULL,					/* event_procs		*/
	0,					/* num_event_procs	*/
	OlVersion,				/* version		*/
	(XtPointer)NULL,			/* extension		*/
	{
		(_OlDynResourceList)NULL,	/* resources		*/
		(Cardinal)0			/* num_resources	*/
	},					/* dyn_data		*/
	XtInheritTransparentProc		/* transparent_proc	*/
    },	/* End of Primitive Class Part Initialization */
    {
	item_resources,				/* item_resources	*/
	XtNumber(item_resources),		/* num_item_resources	*/
	NULL,					/* required_resources	*/
	(Cardinal)0,				/* num_required_resources*/
	NULL,					/* quarked_items	*/
	(Cardinal)sizeof(FlatCheckBoxItemPart),	/* part_size		*/
	XtOffset(FlatCheckBoxWidget, checkbox.item_part),/* part_offset	*/
	XtOffset(FlatCheckBoxItem,checkbox),	/* part_in_rec_offset	*/
	sizeof(FlatCheckBoxItemRec),		/* rec_size		*/
	True,					/* transparent_bg	*/
	(OlFlatAnalyzeItemsProc)NULL,		/* analyze_items	*/
	DrawItem,				/* draw_item		*/
	(OlFlatExpandItemProc)NULL,		/* expand_item		*/
	XtInheritFlatGetDrawInfo,		/* get_draw_info	*/
	GetIndex,				/* get_index		*/
	XtInheritFlatItemAcceptFocus,		/* item_accept_focus	*/
	XtInheritFlatItemActivate,		/* item_activate	*/
	ItemDimensions,				/* item_dimensions	*/
	(OlFlatItemGetValuesProc)NULL,		/* item_get_values	*/
	XtInheritFlatItemHighlight,		/* item_highlight	*/
	(OlFlatItemInitializeProc)NULL,		/* item_initialize	*/
	ItemSetValues,				/* item_set_values	*/
	(OlFlatItemsTouchedProc)NULL,		/* items_touched	*/
	OlThisFlatClass,			/* layout_class		*/
	XtInheritFlatLayout,			/* layout		*/
	XtInheritFlatTraverseItems,		/* traverse_items	*/
	(XtPointer)NULL,			/* reserved2		*/
	(XtPointer)NULL,			/* reserved1		*/
	(XtPointer)NULL				/* extension		*/
    }, /* End of Flat Class Part Initialization */
    {
	False					/* allow_class_default	*/
    }, /* End of FlatExclusives Class Part Initialization */
    {
	NULL					/* no_class_fields	*/
    } /* End of FlatCheckBox Class Part Initialization */
};

/*
 *************************************************************************
 *
 * Public Widget Class Definition of the Widget Class Record
 *
 *************************public*class*definition*************************
 */

WidgetClass flatCheckBoxWidgetClass =
			(WidgetClass) &flatCheckBoxClassRec;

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
 * Class Procedures
 *
 ****************************class*procedures*****************************
 */

/*
 *************************************************************************
 * DrawItem - this routine draws a single instance of a checkbox
 * sub-object
 ****************************procedure*header*****************************
 */
static void
DrawItem(w, item, di)
	Widget			w;		/* container widget id	*/
	FlatItem		item;		/* expanded item	*/
	OlFlatDrawInfo *	di;		/* Drawing information	*/
{
	FlatPart *			fp = FPART(w);
	FlatExclusivesPart *		fexcp = FEPART(w);
	Dimension			padding;
	Dimension			label_width;
	int				int_x;
	Position			check_y;
	FlatCheckBoxItem		cb_item = (FlatCheckBoxItem)item;
	FlatExclusivesItemPart *	item_part = &cb_item->exclusives;
	OlgAttrs *			item_attrs;
	union {
		OlgTextLbl	text;
		OlgPixmapLbl	pixmap;
	} *lbl;
	void				(*drawProc)();
	unsigned			flags;
	OlFlatScreenCache *	sc = _OlFlatScreenManager(w,
#ifdef sun
					fp->scale,
#else
					OL_DEFAULT_POINT_SIZE, 
#endif
					OL_JUST_LOOKING);

	if (item->flat.mapped_when_managed == False)
	{
		return;
	}

	/* Get GCs and label information */
	_OlFlatSetupAttributes (w, item, di, &item_attrs,
					(XtPointer *)&lbl, &drawProc);

			/* Now Tweak the GCs in the returned label
			 * structure since the label never reflects the
			 * background or input focus color of the
			 * checkbox.					*/

	if (item->flat.label != (String)NULL)
	{
		lbl->text.normalGC = fp->label_gc;
		lbl->text.inverseGC = fp->inverse_gc;
	}
	else if (item->flat.label_image != (XImage *) NULL ||
	     (item->flat.background_pixmap != (Pixmap)None &&
	      item->flat.background_pixmap != (Pixmap)ParentRelative &&
	      item->flat.background_pixmap != XtUnspecifiedPixmap))
	{
		lbl->pixmap.normalGC = fp->label_gc;
	}

				/* Now put in the label or the image if
				 * it's to the left of the check box.	*/

	padding		= sc->check_width +
				OlgGetHorizontalStroke (item_attrs) * PADDING;
	label_width	= di->width - padding;
	int_x		= (int) di->x;

	if (cb_item->checkbox.position == (OlDefine)OL_LEFT)
	{
		(*drawProc) (di->screen, di->drawable, fp->pAttrs,
			      int_x, di->y, label_width, di->height, lbl);
		int_x = (int)di->x + (int) (di->width - sc->check_width);
	}

	flags = 0;
	if ((item->flat.item_index == fexcp->current_item &&
					item_part->set == False) ||
	    (fexcp->current_item != item->flat.item_index &&
					item_part->set == True))
	{
	    flags = CB_CHECKED;
	}


	if (item->flat.sensitive == (Boolean)False ||
	    XtIsSensitive(w) == (Boolean)False || fexcp->dim == (Boolean)True)
	{
	    flags |= CB_DIM;
	}

	check_y = di->y + (int) (di->height - sc->check_height) / 2;

	OlgDrawCheckBox (di->screen, di->drawable, item_attrs, int_x, check_y,
			 flags);

				/* Now put in the label or the image if
				 * it's to the right of the check box.	*/

	if (cb_item->checkbox.position != (OlDefine)OL_LEFT)
	{
		int_x += (int)padding;
		(*drawProc) (di->screen, di->drawable, fp->pAttrs,
			      int_x, di->y, label_width, di->height, lbl);
	}

} /* END OF DrawItem() */

/*
 *************************************************************************
 * GetIndex - this routine returns the index of an item when given an
 * X and Y coordinate pair. 
 ****************************procedure*header*****************************
 */
static Cardinal
GetIndex OLARGLIST((w, x, y, ignore_sensitivity))
	OLARG( Widget,			w)	/* Flat widget type	*/
	OLARG( register Position,	x)	/* X source location	*/
	OLARG( register Position,	y)	/* Y source location	*/
	OLGRA( Boolean,			ignore_sensitivity)
{
	FlatPart	  *	fp = FPART(w);
	OlFlatScreenCache *	sc = _OlFlatScreenManager(w,
#ifdef sun
					fp->scale,
#else
					OL_DEFAULT_POINT_SIZE, 
#endif
					OL_JUST_LOOKING);
	Cardinal	item_index;

			/* Use the Flat Class procedure from the to
			 * tell us which item the x,y pair is over.	*/

	item_index = (* flatClassRec.flat_class.get_index)(w, x, y,
					ignore_sensitivity);

	if (item_index != (Cardinal) OL_NO_ITEM)
	{
		OlFlatDrawInfo	di;
		Dimension	margin;
		OlDefine	position;
		Arg		args[1];

		_OlFlatGetDrawInfo(w, item_index, &di);

		margin = (Dimension)(di.height - sc->check_height) /
						(Dimension)2;

		XtSetArg(args[0], XtNposition, &position);
		OlFlatGetValues(w, item_index, args, 1);

		if (y <= (di.y + (Position) margin) ||
		    y > (di.y + (Position)(margin + sc->check_height)))
		{
			item_index = (Cardinal)OL_NO_ITEM;
		}
		else if (position == (OlDefine)OL_LEFT &&
			 x <= (di.x + (Position)
				((Position) di.width - sc->check_width)))
		{
			item_index = (Cardinal) OL_NO_ITEM;
		}
		else if (position == (OlDefine)OL_RIGHT &&
			 x > (di.x + (Position) sc->check_width))
		{
			item_index = (Cardinal) OL_NO_ITEM;
		}
	}
	return(item_index);
} /* END OF GetIndex() */

/*
 *************************************************************************
 * Initialize - this procedure initializes the instance part of the widget
 ****************************procedure*header*****************************
 */
static void
Initialize(request, new, args, num_args)
	Widget	request;	/* What the application requested	*/
	Widget	new;		/* What the application gets, so far...	*/
	ArgList		args;
	Cardinal *	num_args;
{
	(void) _OlFlatCheckItems(flatCheckBoxWidgetClass, (Widget)NULL,
			request, new, args, num_args);
} /* END OF Initialize() */

/*
 *************************************************************************
 * ItemDimensions - this routine determines the size of a single sub-object
 ****************************procedure*header*****************************
 */
static void
ItemDimensions(w, item, width, height)
	Widget			w;	/* Widget making request	*/
	FlatItem		item;	/* expanded item		*/
	register Dimension *	width;	/* returned width		*/
	register Dimension *	height;	/* returned height		*/
{
	FlatPart *		fp = FPART(w);
	void			(*sizeProc)();
	XtPointer		lbl;
	OlFlatScreenCache *	sc = _OlFlatScreenManager(w,
#ifdef sun
					fp->scale,
#else
					OL_DEFAULT_POINT_SIZE, 
#endif
					OL_JUST_LOOKING);

	/* Get label size */
	_OlFlatSetupLabelSize (w, item, &lbl, &sizeProc);

	(*sizeProc) (XtScreen (w), fp->pAttrs, lbl, width, height);

					/* Add the horizontal padding.	*/

	*width	+= OlgGetHorizontalStroke(fp->pAttrs) * PADDING +
					sc->check_width;
		
			/* If the checkbox is taller, use its height	*/

	if (*height < sc->check_height)
	{
		*height = sc->check_height;
	}

} /* END OF ItemDimensions() */

/*
 *************************************************************************
 * ItemSetValues - this routine is called whenever the application does
 * an XtSetValues on the container, requesting that an item be updated.
 * If the item is to be refreshed, the routine returns True.
 ****************************procedure*header*****************************
 */
/* ARGSUSED */
static Boolean
ItemSetValues OLARGLIST((w, current, request, new, args, num_args))
	OLARG( Widget,	   w)		/* Flat widget container id	*/
	OLARG( FlatItem,   current)	/* expanded current item	*/
	OLARG( FlatItem,   request)	/* expanded requested item	*/
	OLARG( FlatItem,   new)		/* expanded new item		*/
	OLARG( ArgList,	   args)
	OLGRA( Cardinal *, num_args)
{
	FlatCheckBoxItem	ncb = (FlatCheckBoxItem)new;
	FlatCheckBoxItem	ccb = (FlatCheckBoxItem)current;

	return((Boolean)(ncb->checkbox.position != ccb->checkbox.position ?
				True : False));
} /* END OF ItemSetValues() */

/*
 *************************************************************************
 * SetValues - this procedure monitors the changing of instance data
 ****************************procedure*header*****************************
 */
/* ARGSUSED */
static Boolean
SetValues(current, request, new, args, num_args)
	Widget	current;		/* What we had			*/
	Widget	request;		/* What we want			*/
	Widget	new;			/* What we get, so far		*/
	ArgList		args;
	Cardinal *	num_args;
{
	Boolean				redisplay = False;
	FlatCheckBoxPart *		fchbp = FCBPART(new);
	FlatCheckBoxPart *		cfchbp = FCBPART(current);

	if (fchbp->item_part.position != cfchbp->item_part.position)
	{
		redisplay = True;
	}

	if (_OlFlatCheckItems(flatCheckBoxWidgetClass, current, request, new,
				args, num_args) == True)
	{
		redisplay = True;
	}

	return(redisplay);
} /* END OF SetValues() */

/*
 *************************************************************************
 *
 * Action Procedures
 *
 ****************************action*procedures****************************
 */

/* There are no action procedures */

/*
 *************************************************************************
 *
 * Public Procedures
 *
 ****************************public*procedures****************************
 */

/* There are no public procedures */
