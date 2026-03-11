#pragma ident	"@(#)PopupWindo.c	3.4	92/01/29 lib/libXol SMI"	/* popupwindo:src/PopupWindo.c 1.36	*/

/*
 *	Copyright (C) 1986,1992  Sun Microsystems, Inc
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

/*
 *************************************************************************
 *
 * Description:	Open Look Popup Window widget.
 *		
 *******************************file*header*******************************
 */


#include <Xol/ButtonP.h>
#include <Xol/ControlArP.h>
#include <Xol/FooterPane.h>
#include <Xol/Menu.h>
#include <Xol/OblongButP.h>
#include <Xol/OpenLookP.h>
#include <Xol/PopupWindP.h>
#include <Xol/VendorI.h>

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>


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
static void 	BringDownPopup();
static void	CheckCallback(PopupWindowShellWidget parent,
	String callback_name, ArgList orig_args, Cardinal num_args,
	String label, char mnemonic);

					/* class procedures		*/
static Boolean	ActivateWidget OL_ARGS((Widget,OlVirtualName,XtPointer));
static void	WMMsgHandler OL_ARGS((Widget, OlDefine, OlWMProtocolVerify *));
static void	ClassInitialize();
static void	Initialize();
static void   	InitializeHook();
static void 	Realize();
static void 	Destroy();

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

/*
 *************************************************************************
 *
 * Define Translations and Actions
 *
 ***********************widget*translations*actions**********************
 */


/*
 *************************************************************************
 *
 * Define Resource list associated with the Widget Instance
 *
 ****************************widget*resources*****************************
 */


static XtResource resources[] =
{
	{ XtNupperControlArea, XtCUpperControlArea, XtRPointer, sizeof(Widget), 
		XtOffset(PopupWindowShellWidget, popupwindow.upperControlArea), 
		XtRPointer, NULL },

	{ XtNlowerControlArea, XtCLowerControlArea, XtRPointer, sizeof(Widget),
		XtOffset(PopupWindowShellWidget, popupwindow.lowerControlArea), 
		XtRPointer, NULL },

	{ XtNfooterPanel, XtCFooterPanel, XtRPointer, sizeof(Widget),
		XtOffset(PopupWindowShellWidget, popupwindow.footerPanel), 
		XtRPointer, NULL },

	{ XtNapply, XtCCallback, XtRCallback, sizeof(XtPointer),
		XtOffset(PopupWindowShellWidget, popupwindow.apply),
		XtRCallback, (XtPointer)NULL},

	{ XtNsetDefaults, XtCCallback, XtRCallback, sizeof(XtPointer),
		XtOffset(PopupWindowShellWidget, popupwindow.setDefaults),
		XtRCallback, (XtPointer)NULL},

	{ XtNreset, XtCCallback, XtRCallback, sizeof(XtPointer),
		XtOffset(PopupWindowShellWidget, popupwindow.reset),
		XtRCallback, (XtPointer)NULL},

	{ XtNresetFactory, XtCCallback, XtRCallback, sizeof(XtPointer),
		XtOffset(PopupWindowShellWidget, popupwindow.resetFactory),
		XtRCallback, (XtPointer)NULL},

	{ XtNverify, XtCCallback, XtRCallback, sizeof(XtPointer),
		XtOffset(PopupWindowShellWidget, popupwindow.verify), 
		XtRCallback, NULL },

	{ XtNpropertyChange, XtCPropertyChange, XtRBoolean, sizeof(Boolean),
		XtOffset(PopupWindowShellWidget, popupwindow.propchange), 
		XtRBoolean, False },

	{ XtNapplyLabel, XtCApplyLabel, XtRString, sizeof(String),
		XtOffset(PopupWindowShellWidget, popupwindow.applyLabel),
		XtRString, (XtPointer) "Apply" },

	{ XtNsetDefaultsLabel, XtCSetDefaultsLabel, XtRString, sizeof(String),
		XtOffset(PopupWindowShellWidget, popupwindow.setDefaultsLabel),
		XtRString, (XtPointer) "Set Defaults" },

	{ XtNresetLabel, XtCResetLabel, XtRString, sizeof(String),
		XtOffset(PopupWindowShellWidget, popupwindow.resetLabel),
		XtRString, (XtPointer) "Reset" },

	{ XtNresetFactoryLabel, XtCResetFactoryLabel, XtRString, sizeof(String),
		XtOffset(PopupWindowShellWidget, popupwindow.resetFactoryLabel),
		XtRString, (XtPointer) "Reset To Factory" },

	{ XtNapplyMnemonic, XtCApplyMnemonic, OlRChar, 
		sizeof(char), XtOffset(PopupWindowShellWidget, 
		popupwindow.applyMnemonic),
		OlRChar, (XtPointer) "A" },

	{ XtNsetDefaultsMnemonic, XtCSetDefaultsMnemonic, OlRChar, 
		sizeof(char), XtOffset(PopupWindowShellWidget, 
		popupwindow.setDefaultsMnemonic),
		OlRChar, (XtPointer) "S" },

	{ XtNresetMnemonic, XtCResetMnemonic, OlRChar, 
		sizeof(char), XtOffset(PopupWindowShellWidget, 
		popupwindow.resetMnemonic),
		OlRChar, (XtPointer) "R" },

	{ XtNresetFactoryMnemonic, XtCResetFactoryMnemonic, OlRChar, 
		sizeof(char), XtOffset(PopupWindowShellWidget, 
		popupwindow.resetFactoryMnemonic),
		OlRChar, (XtPointer) "F" },

	{ XtNmenuTitle, XtCMenuTitle, XtRString, 
		sizeof(char), XtOffset(PopupWindowShellWidget, 
		popupwindow.menuTitle),
		XtRString, (XtPointer) "Settings" },
};
#undef OFFSET

/*
 *************************************************************************
 *
 * Define Class Extension Resource List
 *
 *************************************************************************
 */
#define OFFSET(field)	XtOffsetOf(OlVendorPartExtensionRec, field)

static XtResource
ext_resources[] = {
        { XtNmenuButton, XtCMenuButton, XtRBoolean, sizeof(Boolean),
          OFFSET(menu_button), XtRImmediate, (XtPointer)False },

        { XtNpushpin, XtCPushpin, XtROlDefine, sizeof(OlDefine),
          OFFSET(pushpin), XtRImmediate, (XtPointer)OL_OUT },

        { XtNresizeCorners, XtCResizeCorners, XtRBoolean, sizeof(Boolean),
          OFFSET(resize_corners), XtRImmediate, (XtPointer)False },

        { XtNmenuType, XtCMenuType, XtROlDefine, sizeof(OlDefine),
          OFFSET(menu_type), XtRImmediate, (XtPointer)OL_MENU_LIMITED },

        { XtNwinType, XtCWinType, XtROlDefine, sizeof(OlDefine),
          OFFSET(win_type), XtRImmediate, (XtPointer)OL_WT_CMD },
};

/*
 *************************************************************************
 *
 * Define Class Extension Records
 *
 *************************************************************************
 */
static OlVendorClassExtensionRec
vendor_extension_rec = {
    {
        NULL,                                   /* next_extension       */
        NULLQUARK,                              /* record_type          */
        OlVendorClassExtensionVersion,          /* version              */
        sizeof(OlVendorClassExtensionRec)       /* record_size          */
    },  /* End of OlClassExtension header       */
        ext_resources,                          /* resources            */
        XtNumber(ext_resources),                /* num_resources        */
        NULL,                                   /* private              */
        NULL,                                   /* set_default          */
	NULL,					/* get_default 		*/
	NULL,					/* destroy		*/
        NULL,                                   /* initialize           */
        NULL,                                   /* set_values           */
        NULL,                                   /* get_values           */
        XtInheritTraversalHandler,              /* traversal_handler    */
        XtInheritHighlightHandler,  		/* highlight_handler    */
        ActivateWidget, 			/* activate function    */
        NULL,              			/* event_procs          */
        0,              			/* num_event_procs      */
        NULL,					/* part_list            */
	{ NULL, 0 },				/* dyn_data		*/
	NULL,					/* transparent_proc	*/
	WMMsgHandler,				/* wm_proc		*/
	FALSE,					/* override_callback	*/
}, *vendor_extension = &vendor_extension_rec;

/*
 *************************************************************************
 *
 * Define Class Record structure to be initialized at Compile time
 *
 ***************************widget*class*record***************************
 */

PopupWindowShellClassRec popupWindowShellClassRec = {
  {
/* core_class fields      */
    /* superclass         */    (WidgetClass) &transientShellClassRec,
    /* class_name         */    "PopupWindowShell",
    /* size               */    sizeof(PopupWindowShellRec),
    /* Class Initializer  */    ClassInitialize,
    /* class_part_initialize*/	NULL,
    /* Class init'ed ?    */	FALSE,
    /* initialize         */    (XtInitProc) Initialize,
    /* initialize_hook    */	InitializeHook,
    /* realize            */    Realize,
    /* actions            */    NULL,
    /* num_actions        */    0,
    /* resources          */    resources,
    /* resource_count     */	XtNumber(resources),
    /* xrm_class          */    NULLQUARK,
    /* compress_motion    */    FALSE,
    /* compress_exposure  */    TRUE,
    /* compress_enterleave*/	FALSE,
    /* visible_interest   */    FALSE,
    /* destroy            */    Destroy,
    /* resize             */    XtInheritResize,
    /* expose             */    NULL,
    /* set_values         */    NULL,
    /* set_values_hook    */	NULL,			
    /* set_values_almost  */	XtInheritSetValuesAlmost,  
    /* get_values_hook    */	NULL,			
    /* accept_focus       */    XtInheritAcceptFocus,
    /* intrinsics version */	XtVersion,
    /* callback offsets   */    NULL,
    /* tm_table           */    XtInheritTranslations,
    /* query_geometry     */    NULL,
  },{
/* composite_class fields */
    /* geometry_manager   */    XtInheritGeometryManager,
    /* change_managed     */    XtInheritChangeManaged,
    /* insert_child	  */	XtInheritInsertChild,
    /* delete_child	  */	XtInheritDeleteChild,
    /* extension	  */    NULL
  },{
/* shell_class fields 	*/
    /* grumble		*/	0
  },{
/* wm_shell_class fields*/
    /* mumble		*/	0
  },{
/* vendor_shell_class fields*/
    /* tumble           */	(XtPointer)&vendor_extension_rec
  },{
/* tranisent_shell_class fields*/
    /* stumble		*/	0
  },{
/* popup_shell_class fields*/
    /* fumble		*/	0
  }
};


/*
 *************************************************************************
 *
 * Public Widget Class Definition of the Widget Class Record
 *
 *************************public*class*definition*************************
 */

WidgetClass popupWindowShellWidgetClass = (WidgetClass)&popupWindowShellClassRec;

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
 * BringDownPopup(w, blastpushpin)
 *
 * Given a widget, find its shell and try the shell's verify callbacks.
 * If the verify succeeds, call the dismiss callbacks.  Then check the 
 * shell's pushpin state, and pop down the shell if pin is out.  
 *
 * If blastpushpin is true, pull the pin out, call dismiss callbacks,
 * and pop down the shell without verifying.
 *
 ****************************procedure*header*****************************
 */

static void
BringDownPopup(w,blastpushpin)
Widget	w;
Boolean	blastpushpin;
{
	Widget 			shellw;
	Boolean			verifyok = True;
	OlVendorPartExtension	part;

	for(shellw = w; shellw; shellw = shellw->core.parent) {
		if (XtIsSubclass(shellw, popupWindowShellWidgetClass))
			break;
	}

	if (!shellw) {
		OlWarning ("Popup window can't pop down!");
		return;
	}

	if (blastpushpin == True) {
		Arg args[1];
		XtSetArg(args[0], XtNpushpin, OL_OUT);
		XtSetValues(shellw, args, 1);
		XtPopdown(shellw);
		return;
	}

	if (((PopupWindowShellWidget) shellw)->popupwindow.verify) {
		XtCallCallbacks(shellw, XtNverify, &verifyok);
		if (verifyok == False)
			return;
	}

 	part = _OlGetVendorPartExtension(shellw);

	switch (part->pushpin) {
		case OL_IN:
			break;
		case OL_OUT:
		default:
			XtPopdown(shellw);
			break;
	}
}

/*
 *************************************************************************
 *
 * Class Procedures
 *
 ****************************class*procedures*****************************
 */

/*
 *************************************************************************
 *
 *  Initialize
 *
 *	Add an event handler to intercept client messages.
 * 
 ****************************procedure*header*****************************
 */

/* ARGSUSED */
static void 
Initialize (request, new, args, num_args)
PopupWindowShellWidget request, new;
ArgList		args;
Cardinal *	num_args;
{
	new->popupwindow.menu = NULL;
} /* Initialize */

/*
 *************************************************************************
 *
 * InitializeHook:
 *
 *	Create upper and lower control areas.
 *	Set up "post-select" routine to check pushpin.
 * 
 ****************************procedure*header*****************************
 */

static void
InitializeHook(new, args, pnum_args)
PopupWindowShellWidget    new;
ArgList		args;
Cardinal	*pnum_args;
{
	Widget		mastercontrol, panel;
	Widget		uppercontrol, lowercontrol;
	MaskArg		maskargs[20];
	Arg		localargs[20];
	ArgList		mergedargs;
	Cardinal	i,j,mergedcnt;
	static XtCallbackRec cb[] = {
		{ (XtCallbackProc) BringDownPopup, (XtPointer) False },
		{ NULL, NULL}
	};
	PopupWindowShellPart *pw = &(new->popupwindow);


/*
**  Make footer panel
*/

	panel = XtCreateManagedWidget(	"panel",
					footerPanelWidgetClass, 
					(Widget) new, NULL, 0);
/*
**  Make main control area
*/

	i = 0;
	XtSetArg(localargs[i], XtNlayoutType, OL_FIXEDCOLS);	i++;
	XtSetArg(localargs[i], XtNcenter, True);		i++;
	XtSetArg(localargs[i], XtNsameSize, OL_NONE);		i++;
	XtSetArg(localargs[i], XtNmeasure, 1);			i++;
	XtSetArg(localargs[i], XtNhPad, 0);			i++;
	XtSetArg(localargs[i], XtNvPad, 0);			i++;
	XtSetArg(localargs[i], XtNhSpace, 0);			i++;
	XtSetArg(localargs[i], XtNvSpace, 0);			i++;
	XtSetArg(localargs[i], XtNborderWidth, 0);		i++;

	mastercontrol = XtCreateManagedWidget(	"control",
						controlAreaWidgetClass, 
						panel,
						localargs,
						i);
/*
**  Make child control areas.  Inherit application resources from parent's
**  arg list, if specified.  Note that some default values are different
**  for the two control areas.
*/
	i = 0;
	_OlSetMaskArg(	maskargs[i], XtNalignCaptions, 
			True, OL_DEFAULT_PAIR);				i++;
	_OlSetMaskArg(maskargs[i], XtNcenter, FALSE, OL_DEFAULT_PAIR);	i++;
	_OlSetMaskArg(maskargs[i], XtNhPad, 0, OL_SOURCE_PAIR);		i++;
	_OlSetMaskArg(maskargs[i], XtNhSpace, 0, OL_SOURCE_PAIR);	i++;
	_OlSetMaskArg(	maskargs[i], XtNlayoutType, 
			OL_FIXEDCOLS, OL_DEFAULT_PAIR);			i++;
	_OlSetMaskArg(maskargs[i], XtNmeasure, 1, OL_DEFAULT_PAIR);	i++;
	_OlSetMaskArg(maskargs[i], XtNsameSize, 0, OL_SOURCE_PAIR);	i++;
	_OlSetMaskArg(maskargs[i], XtNvPad, 0, OL_SOURCE_PAIR);		i++;
	_OlSetMaskArg(maskargs[i], XtNvSpace, 0, OL_SOURCE_PAIR);	i++;
	_OlSetMaskArg(	maskargs[i], XtNborderWidth, 
			0, OL_OVERRIDE_PAIR);				i++;

	_OlComposeArgList(	args, *pnum_args, maskargs, 
				i, &mergedargs, &mergedcnt);

	uppercontrol = XtCreateManagedWidget(	"upper",
						controlAreaWidgetClass, 
						mastercontrol,
						mergedargs,
						mergedcnt);

	XtFree( (char *) mergedargs);

	i = 0;
	_OlSetMaskArg(	maskargs[i], XtNalignCaptions, 
			0, OL_SOURCE_PAIR);				i++;
	_OlSetMaskArg(maskargs[i], XtNcenter, 0, OL_SOURCE_PAIR);	i++;
	_OlSetMaskArg(maskargs[i], XtNhPad, 0, OL_SOURCE_PAIR);		i++;
	_OlSetMaskArg(maskargs[i], XtNhSpace, 0, OL_SOURCE_PAIR);	i++;
	_OlSetMaskArg(	maskargs[i], XtNlayoutType, 
			OL_FIXEDROWS, OL_DEFAULT_PAIR);			i++;
	_OlSetMaskArg(maskargs[i], XtNmeasure, 1, OL_DEFAULT_PAIR);	i++;
	_OlSetMaskArg(maskargs[i], XtNsameSize, 0, OL_SOURCE_PAIR);	i++;
	_OlSetMaskArg(maskargs[i], XtNvPad, 0, OL_SOURCE_PAIR);		i++;
	_OlSetMaskArg(maskargs[i], XtNvSpace, 0, OL_SOURCE_PAIR);	i++;
	_OlSetMaskArg(maskargs[i], XtNborderWidth, 0, OL_OVERRIDE_PAIR);i++;
	_OlSetMaskArg(maskargs[i], XtNpostSelect, cb, OL_OVERRIDE_PAIR);i++;

	_OlComposeArgList(args, *pnum_args, maskargs, 
				i, &mergedargs, &mergedcnt);

	lowercontrol = XtCreateManagedWidget(	"lower",
						controlAreaWidgetClass, 
						mastercontrol,
						mergedargs,
						mergedcnt);

	XtFree( (char *) mergedargs);

	pw->upperControlArea = uppercontrol;
	pw->lowerControlArea = lowercontrol;
	pw->footerPanel = panel;

/*
** check for callbacks which need automatic buttons, and add the
** buttons if necessary.
*/

	CheckCallback(new, XtNapply, args, *pnum_args, 
		pw->applyLabel, pw->applyMnemonic);
	CheckCallback(new, XtNsetDefaults, args, *pnum_args, 
		pw->setDefaultsLabel, pw->setDefaultsMnemonic);
	CheckCallback(new, XtNreset, args, *pnum_args, 
		pw->resetLabel, pw->resetMnemonic);
	CheckCallback(new, XtNresetFactory, args, *pnum_args, 
		pw->resetFactoryLabel, pw->resetFactoryMnemonic);
}

/*
 *************************************************************************
 * ActivateWidget - this procedure allows external forces to activate this
 * widget indirectly.
 ****************************procedure*header*****************************
*/
/* ARGSUSED */
static Boolean
ActivateWidget OLARGLIST((w, type, call_data))
	OLARG( Widget,		w)
	OLARG( OlVirtualName,	type)
	OLGRA( XtPointer,	call_data)
{
	Boolean			consumed = False;
	OlVendorPartExtension	part;

	part = _OlGetVendorPartExtension(w);
	switch (type)
	{
		case OL_DEFAULTACTION:
			consumed = TRUE;
			if ((w = _OlGetDefault(w)) != (Widget)NULL)
				(void) OlActivateWidget(w, OL_SELECTKEY,
						(XtPointer)NULL);
			break;
		case OL_CANCEL:
			consumed = TRUE;
			if (part->pushpin == OL_IN)
				_OlSetPinState(w, OL_OUT);
			XtPopdown(w);
			break;
		case OL_TOGGLEPUSHPIN:
			consumed = TRUE;
			if (part->pushpin == OL_OUT)
				_OlSetPinState(w, OL_IN);
			else
			{
				_OlSetPinState(w, OL_OUT);
				XtPopdown(w);
			}
			break;
		default:
			break;
	}
	return(consumed);
} /* END OF ActivateWidget() */

static void
WMMsgHandler OLARGLIST((w, action, wmpv))
OLARG(Widget, w)
OLARG(OlDefine, action)
OLGRA(OlWMProtocolVerify *, wmpv)
{
	if (wmpv->msgtype == OL_WM_DELETE_WINDOW) {
		switch(action) {
		case OL_DEFAULTACTION:
		case OL_DISMISS:
			BringDownPopup(w,True);
			break;
		case OL_QUIT:
			XtUnmapWidget(w);
			exit(EXIT_SUCCESS);
			break;
		case OL_DESTROY:
			XtDestroyWidget(w);
			break;
		}
	}
}

static void
ClassInitialize()
{
	vendor_extension->header.record_type = OlXrmVendorClassExtension;
}

static void 
Realize(w, valueMask, attributes)
PopupWindowShellWidget w;
Mask *valueMask;
XSetWindowAttributes *attributes;
{
	Window		win;
	Display *	dpy;
	XWMHints *	hintp = &w->wm.wm_hints;

	w->core.border_width = 0;

	(*popupWindowShellClassRec.core_class.superclass->core_class.realize)
		((Widget) w, valueMask, attributes);

	if(w->core.parent) {
		Widget	ptr;

		win = XtWindow(w);
		dpy = XtDisplay(w);
		for (	ptr = w->core.parent; 
			ptr->core.parent;
			ptr = ptr->core.parent) {
			}
		hintp->window_group = XtWindow(ptr);
		hintp->flags |=  WindowGroupHint;
		XSetWMHints(dpy, win, hintp);
	}
}

static void
Destroy(widget)
Widget widget;
{
	XtRemoveAllCallbacks(widget,XtNverify);
	XtRemoveAllCallbacks(widget,XtNapply);
	XtRemoveAllCallbacks(widget,XtNsetDefaults);
	XtRemoveAllCallbacks(widget,XtNreset);
	XtRemoveAllCallbacks(widget,XtNresetFactory);
}

static void
CheckCallback(PopupWindowShellWidget parent,
	String callback_name, ArgList orig_args, Cardinal num_args,
	String label, char mnemonic)
{
	Arg args[10];
	int i, j;
	static Widget menupane;
	static Arg queryMenuPane[] = {
		{ XtNmenuPane,	(XtArgVal) &menupane}
	};
	Widget	child;
	OblongButtonGadget yabba;
	ControlAreaWidget lca;
	static XtCallbackRec cb[] = {
		{ (XtCallbackProc) BringDownPopup, (XtPointer) False },
		{ NULL, NULL}
	};

	lca = (ControlAreaWidget) parent->popupwindow.lowerControlArea;

/*
**  Does the named callback exist in the arg list?
*/

	for (i = 0; i < num_args; i++) {
		if (!strcmp (orig_args[i].name, callback_name))
			break;
	}

	if (i == num_args)
		return;

/*
** Add the appropriate button to the lower control area
*/
	j = 0;
	XtSetArg(args[j], XtNmnemonic, mnemonic);		j++;
	yabba = (OblongButtonGadget) 
		XtCreateManagedWidget(	label, oblongButtonGadgetClass, 
					(Widget) lca, args, j);

	XtAddCallbacks( (Widget) yabba, XtNselect, orig_args[i].value);

/*
** Add an entry to the popup menu, first creating the menu if it
** doesn't already exist.
*/

	if (!parent->popupwindow.menu) {
		j = 0;
		XtSetArg(args[j], XtNpushpin, OL_NONE);		j++;
		XtSetArg(args[j], XtNtitle, parent->popupwindow.menuTitle); j++;
		XtSetArg(args[j], XtNpostSelect, cb);		j++;

		parent->popupwindow.menu = 
			XtCreatePopupShell(	"First Menu", 
						menuShellWidgetClass,
						(Widget) parent, args, j);

	}

	XtGetValues(	parent->popupwindow.menu, queryMenuPane, 
			XtNumber(queryMenuPane));

	j = 0;
	XtSetArg(args[j], XtNmnemonic, mnemonic);		j++;
	yabba = (OblongButtonGadget) 
		XtCreateManagedWidget(	label, oblongButtonGadgetClass,
					menupane, args, j);

	XtAddCallbacks( (Widget) yabba, XtNselect, 
		(XtCallbackList) orig_args[i].value);
}

/*
**  SetValues() -- Should look for changes to the callback lists and add
**  buttons as necessary.
*/

