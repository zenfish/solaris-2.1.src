#pragma ident	"@(#)RootShell.c	1.26	92/09/28 lib/libXol SMI"	/* OLIT	*/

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

#include <stdlib.h>

#include <Xol/Converters.h>
#include <Xol/DynamicP.h>
#include <Xol/Olg.h>
#include <Xol/OlCursorsP.h>
#include <Xol/OpenLook.h>
#include <Xol/OpenLookI.h>
#include <Xol/RootShellP.h>
#include <Xol/Util.h>

#include <X11/IntrinsicI.h>
#include <X11/Shell.h>
#include <X11/ShellP.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>

#include <X11/Xlibos.h>

#include <stdio.h>
#include <string.h>

#if	defined(SUNOS41) && defined(DYNAMICLIB)
/*
 * If used as a shared library, generate code under a different name so that
 * the stub routines in sharedlib.c get loaded into the application binary.
 */
#define	OlToolkitInitialize _OlToolkitInitialize
#endif	/* SUNOS41 && DYNAMICLIB */

static void RootClassInitialize OL_NO_ARGS();

static void RootClassPartInitialize OL_ARGS (( WidgetClass ));

static void RootInitialize   OL_ARGS(( Widget, Widget, ArgList, Cardinal* ));

static Boolean RootSetValues OL_ARGS(( Widget, Widget, Widget, ArgList, 
				       Cardinal* ));

static void RootGetValuesHook OL_ARGS (( Widget, ArgList, Cardinal * ));

static XtGeometryResult GeometryManager     OL_ARGS(( Widget,
						      XtWidgetGeometry *,
						      XtWidgetGeometry * )),
			RootGeometryManager OL_ARGS(( Widget,
						      XtWidgetGeometry *,
						      XtWidgetGeometry * ));
static void RootDestroy    OL_ARGS(( Widget ));

static void AddShell    OL_ARGS(( RootShellWidget, Widget )),
	    DeleteShell OL_ARGS(( RootShellWidget, Widget ));

static void AddRoot    OL_ARGS(( RootShellWidget, RootShellWidgetClass )),
	    DeleteRoot OL_ARGS(( RootShellWidget, RootShellWidgetClass ));

static Widget   RootShellOfScreen OL_ARGS((WidgetClass, Screen *));

static void _rootPropChanged OL_ARGS(( Widget, XtPointer, XEvent *, 
				       Boolean * ));

static void _Depth    OL_ARGS(( Widget, int, XrmValue * )),
	    _Colormap OL_ARGS(( Widget, int, XrmValue * )),
	    _Visual   OL_ARGS(( Widget, int, XrmValue * )),
	    _Width    OL_ARGS(( Widget, int, XrmValue * )),
	    _Height   OL_ARGS(( Widget, int, XrmValue * ));

static void _LoadAppAttributes OL_ARGS(( _OlAppAttributes *,
					 DisplayShellWidget,
					 ScreenShellWidget ));

static Bool _EnumerateResourceDB(XrmDatabase	db,
				 XrmQuark	base,
				 XrmQuarkList	res_names,
				 Cardinal	num_resources,
				 Boolean	(*DBEnum)(),
				 XtPointer	closure);

static ShellClassExtensionRec rootShellClassExtRec = {
    NULL,
    NULLQUARK,
    XtShellExtensionVersion,
    sizeof(ShellClassExtensionRec),
    RootGeometryManager
};


/***************************************************************************
 *
 * RootShell class record
 *
 ***************************************************************************/

#define Offset(x) (XtOffsetOf(RootShellRec, x))

static XtResource rootShellResources[]= {
        { XtNx, XtCPosition, XtRPosition, sizeof(Position),
            Offset(core.x), XtRImmediate, (XtPointer)0 },
            
        { XtNy, XtCPosition, XtRPosition, sizeof(Position),
            Offset(core.y), XtRImmediate, (XtPointer)0 },
            
        { XtNwidth, XtCWidth, XtRDimension, sizeof(Dimension),
            Offset(core.width), XtRCallProc, (XtPointer)_Width },
            
        { XtNheight, XtCHeight, XtRDimension, sizeof(Dimension),
            Offset(core.height), XtRCallProc, (XtPointer)_Height },
            
        { XtNborderWidth, XtCBorderWidth, XtRDimension, sizeof(Dimension),
            Offset(core.border_width), XtRImmediate, (XtPointer)NULL },
            
        { XtNdepth, XtCDepth, XtRInt, sizeof(int),
            Offset(core.depth), XtRCallProc, (XtPointer)_Depth },

        { XtNcolormap, XtCColormap, XtRColormap, sizeof(Colormap),
            Offset(core.colormap), XtRCallProc, (XtPointer)_Colormap },

        { XtNallowShellResize, XtCAllowShellResize, XtRBoolean,
            sizeof(Boolean), Offset(shell.allow_shell_resize),
            XtRImmediate, (XtPointer)False },
            
        { XtNsaveUnder, XtCSaveUnder, XtRBoolean, sizeof(Boolean),
            Offset(shell.save_under), XtRImmediate, (XtPointer)False },
            
        { XtNoverrideRedirect, XtCOverrideRedirect,
            XtRBoolean, sizeof(Boolean), Offset(shell.override_redirect),
            XtRImmediate, (XtPointer)True },
            
        { XtNvisual, XtCVisual, XtRVisual, sizeof(Visual*),
            Offset(shell.visual), XtRCallProc, (XtPointer)_Visual},

        { XtNshells, XtCReadOnly, XtRInt, sizeof(Widget*),
            Offset(root.shells), XtRImmediate, (XtPointer)NULL },
            
        { XtNnumShells, XtCReadOnly, XtRInt, sizeof(Cardinal),
            Offset(root.num_shells), XtRImmediate, (XtPointer)NULL },

	{ XtNrootProperty, XtCReadOnly, XtRAtom, sizeof(Atom),
	    Offset(root.root_property), XtRString, (XtPointer)NULL },
	    
	{ XtNpropertyString, XtCReadOnly, XtRString, sizeof(String),
	    Offset(root.property_string), XtRString, (XtPointer)NULL },
	    
	{ XtNlastUpdate, XtCReadOnly, XtRInt, sizeof(int),
	    Offset(root.last_update), XtRImmediate, (XtPointer)NULL },

	{ XtNuserData, XtCUserData, XtRPointer, sizeof(XtPointer),
	    Offset(root.user_data), XtRPointer, (XtPointer)NULL },

	{ XtNpropNotifyCallback, XtCCallback, XtRCallback, sizeof(XtPointer),
	  Offset(root.prop_notify_callback), XtRCallback, (XtPointer)NULL },

	{ XtNapplShell, XtCApplShell, XtRPointer, sizeof(Widget),
	  Offset(root.appl_shell), XtRImmediate, (XtPointer)NULL },
	
	{XtNvendorInstance, XtCVendorInstance, XtRPointer, sizeof(Widget),
	  Offset(root.vendor_instance), XtRImmediate, (XtPointer)NULL },
	
};

externaldef(rootshellclassrec) RootShellClassRec rootShellClassRec = {
  {
    /* superclass           */  (WidgetClass) &overrideShellClassRec,
    /* class_name           */  "RootShell",
    /* size                 */  sizeof(RootShellRec),
    /* Class Initialize     */	RootClassInitialize,
    /* class_part_initialize*/	RootClassPartInitialize,
    /* Class init'ed ?      */	FALSE,
    /* initialize           */  RootInitialize,
    /* initialize_notify    */	NULL,		
    /* realize              */  NULL,
    /* actions              */  NULL,
    /* num_actions          */  0,
    /* resources            */  rootShellResources,
    /* resource_count       */	XtNumber(rootShellResources),
    /* xrm_class            */  NULLQUARK,
    /* compress_motion      */  FALSE,
    /* compress_exposure    */  FALSE,
    /* compress_enterleave  */ 	FALSE,
    /* visible_interest     */  FALSE,
    /* destroy              */  RootDestroy,
    /* resize               */  NULL,
    /* expose               */  NULL,
    /* set_values           */  RootSetValues,
    /* set_values_hook      */	NULL,			
    /* set_values_almost    */	NULL,  
    /* get_values_hook      */	RootGetValuesHook,			
    /* accept_focus         */  NULL,
    /* intrinsics version   */	XtVersion,
    /* callback offsets     */  NULL,
    /* tm_table		    */  NULL,
    /* query_geometry	    */  NULL,
    /* display_accelerator  */  NULL,
    /* extension	    */  NULL
  },
  { /* composite            */
    /* geometry_manager     */  GeometryManager,
    /* change_managed       */  XtInheritChangeManaged,
    /* insert_child	    */	XtInheritInsertChild,
    /* delete_child	    */	XtInheritDeleteChild,
    /* extension	    */  NULL
  },
  { /* shell                */
    /* extension	    */  (XtPointer)&rootShellClassExtRec,
  },
  { /* override shell       */
    /* extension	    */  NULL
  },
  { /* root shell           */
    /* appl_res		   */  NULL,
    /* num_appl_res	   */  0,
    /* add_shell           */  AddShell,
    /* delete_shell        */  DeleteShell,
    /* shell_registered    */  (RSShellRegisteredProc)NULL,

    /* add_root             */  AddRoot,
    /* delete_root          */  DeleteRoot,
    /* root_registered      */  RootShellOfScreen,

    /* prop_notify	    */  _rootPropChanged,
    /* prop_changed	    */  (RSPropChangedProc)NULL,

    /* root_shells          */  (Widget *)NULL,
    /* num_roots            */  (Cardinal)NULL,

    /* extension            */  (XtPointer)NULL
  }
};

externaldef(rootshellwidgetclass) WidgetClass rootShellWidgetClass = 
	                                (WidgetClass) (&rootShellClassRec);

/***************************************************************************
 *
 * DisplayShell class record
 *
 ***************************************************************************/

static void DisplayShellClassInitialize OL_NO_ARGS();

static void DisplayShellDestroy    OL_ARGS(( Widget ));

static Widget   DisplayShellOfScreen OL_ARGS((WidgetClass, Screen *));

static void
DisplayShellInitialize   OL_ARGS(( Widget, Widget, ArgList, Cardinal* ));

static void
ResourceManagerPropUpdated OL_ARGS(( Widget ));

#define Offset(x) (XtOffsetOf(RootShellRec, x))

static XtResource displayShellResources[]=
{
	{ XtNrootProperty, XtCReadOnly, XtRAtom, sizeof(Atom),
	    Offset(root.root_property), XtRString,
	    (XtPointer)"RESOURCE_MANAGER" },
};

/* 
 * WARNING THESE RESOURCES ARE NOT INHERITED IN THE SAME FASHION AS
 * *NORMAL* WIDGET INSTANCE RESOURCES.
 */

static XtResource displayShellAppResources[] = {
#undef	Offset
#define Offset(x) (XtOffsetOf(DisplayShellRec, x))

	{ XtNbeep, XtCBeep,
	  XtROlDefine, sizeof(OlDefine), Offset(display.beep),
	  XtRImmediate, (XtPointer)OL_BEEP_ALWAYS },

	{ XtNbeepVolume, XtCBeepVolume,
	  XtRInt, sizeof(int), Offset(display.beep_volume),
	  XtRImmediate, (XtPointer)0 },

	{ XtNmultiClickTimeout, XtCMultiClickTimeout,
	  XtRCardinal, sizeof(Cardinal),
	  Offset(display.multi_click_timeout), XtRImmediate,
	  (XtPointer)OL_MULTI_CLICK_TIMEOUT },

	{ XtNmultiObjectCount, XtCMultiObjectCount,
	  XtRCardinal, sizeof(Cardinal),
	  Offset(display.multi_object_count), XtRImmediate,
	  (XtPointer)3 },

	{ XtNselectDoesPreview, XtCSelectDoesPreview,
	  XtRBoolean, sizeof(Boolean),
	  Offset(display.select_does_preview), XtRImmediate,
	  (XtPointer)True },

	{ XtNgrabPointer, XtCGrabPointer,
	  XtRBoolean, sizeof(Boolean), Offset(display.grab_pointer),
	  XtRImmediate, (XtPointer)True },

	{ XtNgrabServer, XtCGrabServer,
	  XtRBoolean, sizeof(Boolean), Offset(display.grab_server),
	  XtRImmediate, (XtPointer)False },

	{ XtNmouseless, XtCMouseless,
	  XtRBoolean, sizeof(Boolean), Offset(display.mouseless),
	  XtRImmediate, (XtPointer)False },

	{ XtNmnemonicPrefix, XtCMnemonicPrefix,
	  XtRModifiers, sizeof(Modifiers),
	  Offset(display.mnemonic_modifiers), XtRString,
	  (XtPointer)"Meta" },

	{ XtNshowMnemonics, XtCShowAccelerators,
	  XtROlDefine, sizeof(OlDefine),
	  Offset(display.show_mnemonics), XtRString,
	  (XtPointer)"underline" },

	{ XtNshowAccelerators, XtCShowAccelerators,
	  XtROlDefine, sizeof(OlDefine),
	  Offset(display.show_accelerators), XtRString,
	  (XtPointer)"display" },

	{ XtNshiftName, XtCShiftName,
	  XtRString, sizeof(String), Offset(display.shift_name),
	  XtRString, (XtPointer)"Shift" },

	{ XtNlockName, XtCLockName,
	  XtRString, sizeof(String), Offset(display.lock_name),
	  XtRString, (XtPointer)"Lock" },

	{ XtNcontrolName, XtCControlName,
	  XtRString, sizeof(String), Offset(display.control_name),
	  XtRString, (XtPointer)"Ctrl" },

	{ XtNmod1Name, XtCMod1Name,
	  XtRString, sizeof(String), Offset(display.mod1_name),
	  XtRCallProc, (XtPointer) _OlGetModifierNames },

	{ XtNmod2Name, XtCMod2Name,
	  XtRString, sizeof(String), Offset(display.mod2_name),
	  XtRCallProc, (XtPointer) _OlGetModifierNames },

	{ XtNmod3Name, XtCMod3Name,
	  XtRString, sizeof(String), Offset(display.mod3_name),
	  XtRCallProc, (XtPointer) _OlGetModifierNames },

	{ XtNmod4Name, XtCMod4Name,
	  XtRString, sizeof(String), Offset(display.mod4_name),
	  XtRCallProc, (XtPointer) _OlGetModifierNames },

	{ XtNmod5Name, XtCMod5Name,
	  XtRString, sizeof(String), Offset(display.mod5_name),
	  XtRCallProc, (XtPointer) _OlGetModifierNames },

	{ XtNhelpModel, XtCHelpModel,
	  XtROlDefine, sizeof(OlDefine), Offset(display.help_model),
	  XtRImmediate, (XtPointer) OL_POINTER },

	{ XtNmouseStatus, XtCMouseStatus,
	  XtRBoolean, sizeof(Boolean), Offset(display.mouse_status),
	  XtRImmediate, (XtPointer) True },

	{ XtNkeyRemapTimeOut, XtCKeyRemapTimeOut, XtRCardinal,
	  sizeof(Cardinal), Offset(display.key_remap_timeout),
	  XtRImmediate, (XtPointer) 2 },

	{ XtNolDefaultFont, XtCOlDefaultFont,
	  XtRString, sizeof(String), Offset(display.ol_default_font),
	  XtRImmediate, (XtPointer) OL_DEFAULT_FONT_NAME },

	{ XtNuseShortOLWinAttr, XtCUseShortOLWinAttr, XtRBoolean,
	  sizeof(Boolean), Offset(display.use_short_OlWinAttr),
	  XtRImmediate, (XtPointer) False },
};

externaldef(displayshellclassrec) DisplayShellClassRec displayShellClassRec = {
  {
    /* superclass           */  (WidgetClass) &rootShellClassRec,
    /* class_name           */  "DisplayShell",
    /* size                 */  sizeof(DisplayShellRec),
    /* Class Initialize     */	DisplayShellClassInitialize,
    /* class_part_initialize*/	NULL,
    /* Class init'ed ?      */	FALSE,
    /* initialize           */  DisplayShellInitialize,
    /* initialize_notify    */	NULL,		
    /* realize              */  NULL,
    /* actions              */  NULL,
    /* num_actions          */  0,
    /* resources            */  displayShellResources,
    /* resource_count       */	XtNumber(displayShellResources),
    /* xrm_class            */  NULLQUARK,
    /* compress_motion      */  FALSE,
    /* compress_exposure    */  FALSE,
    /* compress_enterleave  */ 	FALSE,
    /* visible_interest     */  FALSE,
    /* destroy              */  DisplayShellDestroy,
    /* resize               */  NULL,
    /* expose               */  NULL,
    /* set_values           */  NULL,
    /* set_values_hook      */	NULL,			
    /* set_values_almost    */	NULL,  
    /* get_values_hook      */	NULL,			
    /* accept_focus         */  NULL,
    /* intrinsics version   */	XtVersion,
    /* callback offsets     */  NULL,
    /* tm_table		    */  NULL,
    /* query_geometry	    */  NULL,
    /* display_accelerator  */  NULL,
    /* extension	    */  NULL
  },
  { /* composite            */
    /* geometry_manager     */  XtInheritGeometryManager,
    /* change_managed       */  XtInheritChangeManaged,
    /* insert_child	    */	XtInheritInsertChild,
    /* delete_child	    */	XtInheritDeleteChild,
    /* extension	    */  NULL
  },
  { /* shell                */
    /* extension	    */  (XtPointer)&rootShellClassExtRec,
  },
  { /* override shell       */
    /* extension	    */  NULL
  },
  { /* root shell          */
    /* appl res		   */  displayShellAppResources,
    /* num appl res	   */  XtNumber(displayShellAppResources),
    /* add_shell           */  XtInheritRSAddShell,
    /* delete_shell        */  XtInheritRSDeleteShell,
    /* shell_registered    */  (RSShellRegisteredProc)NULL,

    /* add_root            */  XtInheritRSAddRoot,
    /* delete_root         */  XtInheritRSDeleteRoot,
    /* root_registered     */  DisplayShellOfScreen,

    /* prop_notify	   */  XtInheritRSPropertyNotify,
    /* prop_changed        */  (RSPropChangedProc)ResourceManagerPropUpdated,

    /* root_shells         */  (Widget *)NULL,
    /* num_roots           */  (Cardinal)NULL,

    /* extension           */  (XtPointer)NULL
  },
  { /* display shell	   */
    /* extension	   */  (XtPointer)NULL
  }
};

externaldef(displayshellwidgetclass) WidgetClass displayShellWidgetClass = 
	                                (WidgetClass) (&displayShellClassRec);

/***************************************************************************
 *
 * ScreenShell class record
 *
 ***************************************************************************/

static void
ScreenShellClassPartInitialize OL_ARGS (( WidgetClass ));

static void
ScreenResourcesPropUpdated OL_ARGS (( Widget ));

static void
NotifyScreenOfRMUpdate OL_ARGS (( Widget ));

static void ScreenShellInitialize   OL_ARGS(( Widget, Widget,
					       ArgList, Cardinal* ));

static Boolean ScreenShellSetValues OL_ARGS(( Widget, Widget, Widget, ArgList, 
				       	      Cardinal* ));

static void
ScreenShellDestroy OL_ARGS (( Widget ));

#undef	Offset
#define Offset(x) (XtOffsetOf(RootShellRec, x))

static XtResource screenShellResources[]=
{
	{ XtNrootProperty, XtCReadOnly, XtRAtom, sizeof(Atom),
	    Offset(root.root_property), XtRImmediate, (XtPointer)NULL },

#undef	Offset
#define Offset(x) (XtOffsetOf(ScreenShellRec, x))

	{ XtNolCursorFontName, XtCOlCursorFontName,
	  XtRString, sizeof(String), Offset(screen.ol_cursor_font_name),
	  XtRImmediate,
	  (XtPointer) "*-%-*-sunolcursor-1" },

	/* in the initialize we substitute the % for the current scale */

	{ XtNolCursorFontID, XtCReadOnly,
	  XtRFont, sizeof(Font), Offset(screen.ol_cursor_font_id),
	  XtRImmediate, (XtPointer)((Font)NULL) },

	{ XtNolCursorFontData, XtCReadOnly,
	  XtRFontStruct, sizeof(XFontStruct *),
	  Offset(screen.ol_cursor_font_data),
	  XtRImmediate, (XtPointer) ((XFontStruct *)NULL) },

	{ XtNdoingDynamicResProcessing, XtCDoingDynamicResProcessing,
	  XtRBoolean, sizeof(Boolean),
	  Offset(screen.doing_dynamic_res_processing),
	  XtRImmediate, (XtPointer) False},
};

/* WARNING THESE RESOURCES ARE NOT INHERITED */

static XtResource screenShellAppResources[] = {
	{ XtNmouseDampingFactor, "MouseDampingFactor",
	  XtRCardinal, sizeof(Cardinal),
	  Offset(screen.mouse_damping_factor), XtRImmediate,
	  (XtPointer)8 },

	{ XtNthreeD, XtCThreeD,
	  XtRBoolean, sizeof(Boolean), Offset(screen.three_d),
	  XtRImmediate, (XtPointer)True },

	{ XtNscale, XtCScale,
	  XtRInt, sizeof(int), Offset(screen.scale),
	  XtRImmediate, (XtPointer)OL_DEFAULT_POINT_SIZE },

	{ XtNscaleMap, XtCScaleMap,
	  XtRString, sizeof(String), Offset(screen.scale_map_file),
	  XtRString, (XtPointer)NULL },

	{ XtNbackground, XtCBackground,
	  XtRPixel, sizeof(Pixel), Offset(screen.generic_background),
	  XtRString, (XtPointer)XtDefaultBackground },

	{ "textBackground", XtCTextBackground,
	  XtRPixel, sizeof(Pixel), Offset(screen.text_background),
	  XtRString, (XtPointer)XtDefaultBackground },

	{ "textFontColor", XtCTextFontColor,
	  XtRPixel, sizeof(Pixel), Offset(screen.text_font_color),
	  XtRString, (XtPointer)XtDefaultForeground },

	{ "controlBackground", "ControlBackground",
	  XtRPixel, sizeof(Pixel), Offset(screen.control_background),
	  XtRString, (XtPointer)XtDefaultBackground },

	{ "controlForeground", "ControlBackground",
	  XtRPixel, sizeof(Pixel), Offset(screen.control_foreground),
	  XtRString, (XtPointer)XtDefaultBackground },

	{ "controlFontColor", "ControlFontColor",
	  XtRPixel, sizeof(Pixel), Offset(screen.control_font_color),
	  XtRString, (XtPointer)XtDefaultForeground },

	{ XtNinputFocusColor, XtCInputFocusColor,
	  XtRPixel, sizeof(Pixel), Offset(screen.input_focus_color),
	  XtRString, (XtPointer)XtDefaultForeground },

	{ XtNdragRightDistance, XtCDragRightDistance, XtRDimension,
	  sizeof(Dimension), Offset(screen.drag_right_distance),
	  XtRImmediate, (XtPointer)OL_DRAG_RIGHT_DISTANCE },

	{ XtNmenuMarkRegion, XtCMenuMarkRegion, XtRDimension,
	  sizeof(Dimension), Offset(screen.menu_mark_region),
	  XtRImmediate, (XtPointer)10 },
};

externaldef(screenshellclassrec) ScreenShellClassRec screenShellClassRec = {
  {
    /* superclass           */  (WidgetClass) &rootShellClassRec,
    /* class_name           */  "ScreenShell",
    /* size                 */  sizeof(ScreenShellRec),
    /* Class Initialize     */	NULL,
    /* class_part_initialize*/	ScreenShellClassPartInitialize,
    /* Class init'ed ?      */	FALSE,
    /* initialize           */  ScreenShellInitialize,
    /* initialize_notify    */	NULL,		
    /* realize              */  NULL,
    /* actions              */  NULL,
    /* num_actions          */  0,
    /* resources            */  screenShellResources,
    /* resource_count       */	XtNumber(screenShellResources),
    /* xrm_class            */  NULLQUARK,
    /* compress_motion      */  FALSE,
    /* compress_exposure    */  FALSE,
    /* compress_enterleave  */ 	FALSE,
    /* visible_interest     */  FALSE,
    /* destroy              */  ScreenShellDestroy,
    /* resize               */  NULL,
    /* expose               */  NULL,
    /* set_values           */  ScreenShellSetValues,
    /* set_values_hook      */	NULL,			
    /* set_values_almost    */	NULL,  
    /* get_values_hook      */	NULL,			
    /* accept_focus         */  NULL,
    /* intrinsics version   */	XtVersion,
    /* callback offsets     */  NULL,
    /* tm_table		    */  NULL,
    /* query_geometry	    */  NULL,
    /* display_accelerator  */  NULL,
    /* extension	    */  NULL
  },
  { /* composite            */
    /* geometry_manager     */  XtInheritGeometryManager,
    /* change_managed       */  XtInheritChangeManaged,
    /* insert_child	    */	XtInheritInsertChild,
    /* delete_child	    */	XtInheritDeleteChild,
    /* extension	    */  NULL
  },
  { /* shell                */
    /* extension	    */  (XtPointer)&rootShellClassExtRec,
  },
  { /* override shell       */
    /* extension	    */  NULL
  },
  { /* root shell           */
    /* appl res		   */  screenShellAppResources,
    /* appl num res 	   */  XtNumber(screenShellAppResources),
    /* add_shell           */  XtInheritRSAddShell,
    /* delete_shell        */  XtInheritRSDeleteShell,
    /* shell_registered    */  (RSShellRegisteredProc)NULL,

    /* add_root             */  XtInheritRSAddRoot,
    /* delete_root          */  XtInheritRSDeleteRoot,
    /* root_registered      */  XtInheritRSRootRegistered,

    /* prop_notify	    */  XtInheritRSPropertyNotify,
    /* prop_changed	    */  ScreenResourcesPropUpdated,

    /* root_shells          */  (Widget *)NULL,
    /* num_roots            */  (Cardinal)NULL,

    /* extension            */  (XtPointer)NULL
  },
  { /* screen shell	   */
    /* rm_prop_changed	   */  NotifyScreenOfRMUpdate,
    /* extension	   */  (XtPointer)NULL
  }
};

externaldef(screenshellwidgetclass) WidgetClass screenShellWidgetClass = 
	                                (WidgetClass) (&screenShellClassRec);

/************* private resource initialisation ftns ************/

/***************************************************************
 *
 * _Depth
 *
 ***************************************************************/

/*FTNPROTOB*/
static
void _Depth OLARGLIST((widget,closure,value))
    OLARG(Widget, widget)
    OLARG(int, closure)
    OLGRA(XrmValue, *value)
/*FTNPROTOE*/
{
	static unsigned int	depth; /* uugh */

	depth = DefaultDepthOfScreen(widget->core.screen);
	value->addr = (XtPointer)&depth;
}

/***************************************************************
 *
 * _Colormap
 *
 ***************************************************************/

/*FTNPROTOB*/
static
void _Colormap OLARGLIST((widget,closure,value))
    OLARG(Widget,	widget)
    OLARG(int,		closure)
    OLGRA(XrmValue *,	value)
/*FTNPROTOE*/
{
	static Colormap	colormap;

	colormap = DefaultColormapOfScreen(widget->core.screen);
	value->addr = (XtPointer)&colormap;
}

/***************************************************************
 *
 * _Visual
 *
 ***************************************************************/

/*FTNPROTOB*/
static
void _Visual OLARGLIST((widget,closure,value))
    OLARG(Widget,	widget)
    OLARG(int,		closure)
    OLGRA(XrmValue *,	value)
/*FTNPROTOE*/
{
	ShellWidget	sh = (ShellWidget)widget;
	static Visual	*visual;

	visual = DefaultVisualOfScreen(sh->core.screen);
	value->addr = (XtPointer)&visual;
}

/***************************************************************
 *
 * _Width
 *
 ***************************************************************/

/*FTNPROTOB*/
static
void _Width OLARGLIST((widget,closure,value))
    OLARG(Widget,	widget)
    OLARG(int,		closure)
    OLGRA(XrmValue *,	value)
/*FTNPROTOE*/
{
	static Dimension width;

	width = WidthOfScreen(widget->core.screen);
	value->addr = (XtPointer)&width;
}

/***************************************************************
 *
 * _Height
 *
 ***************************************************************/

/*FTNPROTOB*/
static
void _Height OLARGLIST((widget,closure,value))
    OLARG(Widget,	widget)
    OLARG(int,		closure)
    OLGRA(XrmValue *,	value)
/*FTNPROTOE*/
{
	static Dimension height;

	height = HeightOfScreen(widget->core.screen);
	value->addr = (XtPointer)&height;
}

/************ private functions *********/

/***************************************************************
 *
 * GetRootShellPropString
 *
 ***************************************************************/

/*FTNPROTOB*/
static Boolean
_GetRootShellPropString OLARGLIST (( rsw ))
	OLGRA(RootShellWidget,	rsw)
/*FTNPROTOE*/
{
	Widget			w = (Widget)rsw;
	Atom			actual_type;
	int			actual_format;
	unsigned long		nitems;
	unsigned long		leftover;
	char 			*string_db;
	Boolean			fail;

	if (fail = XGetWindowProperty(XtDisplay(w), XtWindow(w),
	           rsw->root.root_property, 0L, 100000000L, False, XA_STRING,
	           &actual_type, &actual_format, &nitems, &leftover,
	           (unsigned char **) &string_db) != Success)
	{
                        string_db = (char *) NULL;
	}
	else if ((actual_type != XA_STRING) || (actual_format != 8))
	{
		if (string_db != NULL) {
			XFree ( string_db );
                        string_db = (char *) NULL;
                }
		fail = True;
	} 
	
	if (rsw->root.property_string != (String)NULL)
		XFree((char *)rsw->root.property_string);

	rsw->root.property_string = string_db;

	return (!fail);
}

/***************************************************************
 *
 * _rootPropChanged
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
_rootPropChanged OLARGLIST((w, clientd, xevent, continue_to_dispatch))
	OLARG(Widget,		w)
	OLARG(XtPointer,	clientd)
	OLARG(XEvent *,		xevent)
	OLGRA(Boolean *,	continue_to_dispatch)
/*FTNPROTOE*/
{
	RootShellWidget		rsw;
	Widget			*roots;
	RootShellWidgetClass	rswc;
	int			i;
	Cardinal		num;

	if (xevent->xany.type != PropertyNotify	||
	    xevent->xproperty.state != PropertyNewValue)
		return;
	
	roots = rootShellClassRec.root_shell.root_shells;
	num   = rootShellClassRec.root_shell.num_roots;

	for (i = 0; i < num; i++) {
		rsw = (RootShellWidget)roots[i];

		if (rsw->core.window != w->core.window ||
		    /* !XtIsSubclass(rsw, rootShellWidgetClass) || */
		    rsw->root.root_property != xevent->xproperty.atom) continue;

		rsw->root.last_update = xevent->xproperty.time;

		rswc = (RootShellWidgetClass)rsw->core.widget_class;

		if (rswc->root_shell.prop_changed != (RSPropChangedProc)NULL) {
			(*rswc->root_shell.prop_changed)((Widget)rsw);
		}
	}
}

/***************************************************************
 *
 * loadCursorFont
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
loadCursorFont OLARGLIST(( ssw ))
	OLGRA(ScreenShellWidget,	ssw)
/*FTNPROTOE*/
{
	char			*fn, *savefn, *p;
	int			n,
				l = 0,		/* only valid if p != NULL */
				tryagain = 2;


	if (ssw->screen.ol_cursor_font_name == (char *)NULL)
		return;

	n = strlen(ssw->screen.ol_cursor_font_name);

	p = strchr(ssw->screen.ol_cursor_font_name, '%');

	if (p != (char *)NULL) { /* we substitute scale into font name */
		int	scale = ssw->screen.scale,
			field = 2;
		char	b[5];

		while (scale >= 10) {
			scale /= 10;
			field++;
		}

		savefn = fn = XtCalloc(n + field + 1, sizeof(char));

		(void) sprintf(b, "%*d", field, ssw->screen.scale * 10);

		l = p - ssw->screen.ol_cursor_font_name;
		strncpy(fn, ssw->screen.ol_cursor_font_name, l);
		strcat(fn, b);
		strcat(fn, p + 1);
	} else {
		fn = ssw->screen.ol_cursor_font_name;
	}

	while (tryagain--) {
		ssw->screen.ol_cursor_font_data =
			XLoadQueryFont(XtDisplay(ssw), fn);
		if (ssw->screen.ol_cursor_font_data != (XFontStruct *)NULL) {
			ssw->screen.ol_cursor_font_id =
				ssw->screen.ol_cursor_font_data->fid;
			tryagain = 0;
		} else if (p != (char *)NULL) { /* tried at particular scale */
			*(fn = savefn) = '\0';
			strncat(fn,  ssw->screen.ol_cursor_font_name, l);
			fn[l] = '*'; fn[l + 1] ='\0';
			strcat(fn, p + 1);
		} else
			tryagain = 0;
	}

	if (fn != ssw->screen.ol_cursor_font_name) XtFree(fn);
}

/***************************************************************
 *
 * DisplayShellClassInitialize
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
Check3D OLARGLIST(( ssw ))
	OLGRA(ScreenShellWidget, ssw)
{
	XVisualInfo	vinfo,
			*vi;
	int		nitems,
			i;
	VisualID	vid = XVisualIDFromVisual(ssw->shell.visual);

	vinfo.screen = XScreenNumberOfScreen(XtScreen((Widget)ssw));

	vi = XGetVisualInfo(XtDisplay((Widget)ssw), 
				      (long)VisualScreenMask,
				      &vinfo, &nitems);

	if (vi == (XVisualInfo *)NULL || nitems == 0) return;

	for (i = 0; i < nitems; i++) {
		if (vi[i].visualid == vid && vi[i].depth == 1) {
			ssw->screen.three_d = False;
			break;
		}
	}

	XFree((char *)vi);
}

/************ class methods ***********/

/***************************************************************
 *
 * DisplayShellClassInitialize
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
DisplayShellClassInitialize()
/*FTNPROTOE*/
{
	extern Boolean _OlStringToOlBtnDef OL_ARGS((Display *,
						    XrmValue *,
						    Cardinal *,
					            XrmValue *,
						    XrmValue *,
						    XtPointer *));

	extern Boolean _OlStringToOlKeyDef OL_ARGS((Display *,
						    XrmValue *,
						    Cardinal *,
					            XrmValue *,
						    XrmValue *,
						    XtPointer *));

	OlRegisterConverters();

	XtSetTypeConverter(XtRString, XtROlKeyDef, _OlStringToOlKeyDef,
			(XtConvertArgList)NULL, (Cardinal)0,
			XtCacheNone, (XtDestructor)0);

	XtSetTypeConverter(XtRString, XtROlBtnDef, _OlStringToOlBtnDef,
			(XtConvertArgList)NULL, (Cardinal)0,
			XtCacheNone, (XtDestructor)0);
 

	_OlAddOlDefineType("never",           OL_BEEP_NEVER);
	_OlAddOlDefineType("always",          OL_BEEP_ALWAYS);
	_OlAddOlDefineType("notices",         OL_BEEP_NOTICES);

	_OlAddOlDefineType("underline",       OL_UNDERLINE);
	_OlAddOlDefineType("highlight",       OL_HIGHLIGHT);
	_OlAddOlDefineType("none",            OL_NONE);
	_OlAddOlDefineType("inactive",        OL_INACTIVE);
	_OlAddOlDefineType("display",         OL_DISPLAY);

	_OlAddOlDefineType("pointer",         OL_POINTER);
	_OlAddOlDefineType("inputfocus",      OL_INPUTFOCUS);
}

/***************************************************************
 *
 * RootClassInitialize
 *
 ***************************************************************/

static	void InitializeWPSRewritingRules(void);

static	Boolean	RewriteRDBForWPS(RootShellWidget, XrmDatabase*,
				 XrmDatabase*, XtPointer);

/*FTNPROTOB*/
static void
RootClassInitialize(void)
/*FTNPROTOE*/
{
	InitializeWPSRewritingRules();
}

/***************************************************************
 *
 * RootClassPartInitialize
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
RootClassPartInitialize OLARGLIST(( wc ))
	OLGRA(WidgetClass,	wc)
/*FTNPROTOE*/
{
	RootShellWidgetClass	rswc = (RootShellWidgetClass)wc,
			        super = (RootShellWidgetClass)wc->core_class.superclass;

#ifndef	__STDC__
#define	_INHERIT(field, Proc)					\
	if (rswc->root_shell.field == XtInherit/**/Proc)	\
		rswc->root_shell.field = super->root_shell.field
#else
#define	_INHERIT(field, Proc)					\
	if (rswc->root_shell.field == XtInherit##Proc)		\
		rswc->root_shell.field = super->root_shell.field
#endif

	_INHERIT(add_shell,RSAddShell);
	_INHERIT(delete_shell,RSDeleteShell);
	_INHERIT(shell_registered,RSShellRegistered);
	_INHERIT(add_root,RSAddRoot);
	_INHERIT(delete_root,RSDeleteRoot);
	_INHERIT(root_registered,RSRootRegistered);
	_INHERIT(prop_notify,RSPropertyNotify);

#undef	_INHERIT
}
/***************************************************************
 *
 * ScreenShellClassPartInitialize
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
ScreenShellClassPartInitialize OLARGLIST(( wc ))
	OLGRA(WidgetClass,	wc)
/*FTNPROTOE*/
{
	ScreenShellWidgetClass	sswc = (ScreenShellWidgetClass)wc,
			        super = (ScreenShellWidgetClass)wc->core_class.superclass;

#ifndef	__STDC__
#define	_INHERIT(field, Proc)					\
	if (sswc->screen_shell.field == XtInherit/**/Proc)	\
		sswc->screen_shell.field = super->screen_shell.field
#else
#define	_INHERIT(field, Proc)					\
	if (sswc->screen_shell.field == XtInherit##Proc)	\
		sswc->screen_shell.field = super->screen_shell.field
#endif

	_INHERIT(rm_prop_changed,RSPropChangedProc);
#undef	_INHERIT
}

/***************************************************************
 *
 * RootInitialize
 *
 ***************************************************************/

/*FTNPROTOB*/
static void 
RootInitialize OLARGLIST((req, new, args, num_args))
	OLARG(Widget, req)
	OLARG(Widget, new)
	OLARG(ArgList, args)
	OLGRA(Cardinal, *num_args)
/*FTNPROTOE*/
{
	RootShellWidget		rsw = (RootShellWidget) new;
	Screen			*scr = rsw->core.screen;
	RootShellWidgetClass	rswc = (RootShellWidgetClass)rsw->core.widget_class;

	if (rsw->core.parent != (Widget)NULL) {
		rsw->core.being_destroyed = True; /* we aint no popup dude! */
		return;
	}

	rsw->core.depth    = DefaultDepthOfScreen(scr);
	rsw->shell.visual  = DefaultVisualOfScreen(scr);
	rsw->core.colormap = DefaultColormapOfScreen(scr);

	rsw->core.x        = 0;
        rsw->core.y        = 0;
	rsw->core.width    = WidthOfScreen(scr);
	rsw->core.height   = HeightOfScreen(scr);

	rsw->core.border_width = 0;
	rsw->core.mapped_when_managed = False;

	rsw->shell.save_under = False;
	rsw->shell.override_redirect = False;
	rsw->shell.visual = DefaultVisualOfScreen(rsw->core.screen);

	rsw->core.window = RootWindowOfScreen(rsw->core.screen);

	rsw->shell.client_specified =
		( _XtShellPositionValid |
		  _XtShellNotReparented |
		  _XtShellPPositionOK   |
		  _XtShellGeometryParsed );

	/* only one root shell per screen gets an event handler! */

	_OlGetRootShellApplRes(rsw, args, *num_args);

	if (rswc->root_shell.prop_notify != (RSPropertyNotifyProc)NULL) {
		Widget	w;

		w = _OlRootShellOfScreen(new->core.screen,
					 new->core.widget_class);

		if (w == (Widget)NULL) {
			w = _OlRootShellOfScreen(new->core.screen,
						 rootShellWidgetClass);
		}

		if (w == (Widget)NULL || w->core.window != rsw->core.window) {
			_XtRegisterWindow(rsw->core.window, new);
			XtInsertEventHandler(new, PropertyChangeMask, False,
					     rswc->root_shell.prop_notify,
					     NULL, XtListHead);
		}
	}


	if (rootShellClassRec.root_shell.add_root != (RSAddRootProc)NULL)
		(*rootShellClassRec.root_shell.add_root)
				(rsw, &rootShellClassRec);

	if (rswc->root_shell.add_root != (RSAddRootProc)NULL)
		(*rswc->root_shell.add_root)(rsw, rswc);


	rsw->root.last_update = CurrentTime;
	rsw->root.property_string = (String)NULL;
	
	if (rswc->root_shell.appl_res != (XtResourceList)NULL &&
	    rswc->root_shell.num_appl_res > 0) {
		XtSetSubvalues((XtPointer)rsw,
			       rswc->root_shell.appl_res,
			       rswc->root_shell.num_appl_res,
			       args, *num_args);
	}
}

/***************************************************************
 *
 * DisplayShellInitialize
 *
 ***************************************************************/

/*FTNPROTOB*/
static void 
DisplayShellInitialize OLARGLIST((req, new, args, num_args))
	OLARG(Widget, req)
	OLARG(Widget, new)
	OLARG(ArgList, args)
	OLGRA(Cardinal, *num_args)
{
	DisplayShellWidget	dsw = (DisplayShellWidget)new;
	RootShellWidget		rsw = (RootShellWidget)new;
	RootShellWidgetClass	rswc = (RootShellWidgetClass)rsw->core.widget_class;
        Boolean			db_rewritten = (Boolean) False;

	_OlGetModifierMapping(XtDisplay(dsw));

		/* Get the application's attributes */

	if (toplevelDisplay == (Display *)NULL) {
		toplevelDisplay = XtDisplay(new);
		InitializeOpenLook(toplevelDisplay);
	}


	_OlInitDynamicHandler((Widget)dsw);
	/*
	 * check the resource database on this display and perhaps rewrite
	 * workspace properties.
	 */
	if (_GetRootShellPropString(rsw)) {
	    XrmDatabase		rdb,
	                	trdb    = (XrmDatabase)NULL;

	    rdb = XrmGetStringDatabase(rsw->root.property_string);

	    db_rewritten = RewriteRDBForWPS(rsw, &rdb, &trdb,
					    (XtPointer)NULL);

	    if (db_rewritten) {
		XrmMergeDatabases(trdb, &(dsw->core.screen->display->db));

		_OlVendorRereadSomeResources(rsw->root.vendor_instance,
					     args, num_args);
			
		/*
		 * reload 'toolkit' resources 
		 */
		if (rswc->root_shell.appl_res != (XtResourceList)NULL &&
		    rswc->root_shell.num_appl_res > 0) {
		    XtGetSubresources(new, (XtPointer)new,
				      (String)NULL, (String)NULL,
				      rswc->root_shell.appl_res,
				      rswc->root_shell.num_appl_res,
				      args, *num_args
				      );
		}
	    }
	}

}

/***************************************************************
 *
 * ScreenShellInitialize
 *
 ***************************************************************/

/*FTNPROTOB*/
static void 
ScreenShellInitialize OLARGLIST((req, new, args, num_args))
	OLARG(Widget, req)
	OLARG(Widget, new)
	OLARG(ArgList, args)
	OLGRA(Cardinal, *num_args)
/*FTNPROTOE*/
{
	extern	void 		_OlInitAttributes OL_ARGS (( Widget ));

	ScreenShellWidget	ssw = (ScreenShellWidget)new;

	ssw->screen.prev_app_attrs = (_OlAppAttributes *)NULL;
	ssw->screen.app_attrs      = (_OlAppAttributes *)NULL;
	ssw->screen.dyn_cbs        = (OlDynamicScreenCallbacks)NULL;
	ssw->screen.num_dyn_cbs    = (Cardinal)0;

	ssw->screen.app_attrs_need_update = (Boolean)False;

	loadCursorFont(ssw);


	_OlAddShellToDisplayList(new);

	Check3D(ssw);

	_OlInitAttributes(new);
}

/***************************************************************
 *
 * RootDestroy
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
RootDestroy OLARGLIST((wid))
	OLGRA(Widget, wid)
/*FTNPROTOE*/
{
	RootShellWidget		rsw = (RootShellWidget)wid;
	RootShellWidgetClass	rswc = (RootShellWidgetClass)rsw->core.widget_class;
	Widget			*wp = rsw->root.shells;
	Window			root_window;


	root_window = RootWindowOfScreen(wid->core.screen);

	if (wp != (Widget *)NULL) {
		int			i;
		RSDeleteShellProc	rootp;

		rootp = rswc->root_shell.delete_shell;

		if (rootp != (RSDeleteShellProc)NULL) {
			for (i = 0; i < rsw->root.num_shells; i++)
				(*rootp)(rsw, *wp++);
		}

		XtFree((char *)rsw->root.shells);
	}

	if (rootShellClassRec.root_shell.delete_root != (RSDeleteRootProc)NULL)
		(*rootShellClassRec.root_shell.delete_root)
				(rsw, &rootShellClassRec);

	if (rswc->root_shell.delete_root !=
	    (RSDeleteRootProc)NULL)
		(*rswc->root_shell.delete_root)(rsw, rswc);

	if (rsw->root.property_string != (String)NULL)
		XFree((char *)rsw->root.property_string);

	if (XtWindowToWidget(XtDisplay(rsw), root_window) == wid) {
		Widget		w;
		XtEventHandler	evh;

		_XtUnregisterWindow(root_window, wid);

		evh = rswc->root_shell.prop_notify;

		XtRemoveEventHandler(wid, PropertyChangeMask, False,
				     evh, NULL);

		w = _OlRootShellOfScreen(rsw->core.screen,
					 wid->core.widget_class);

		if (w == (Widget)NULL) {
			w = _OlRootShellOfScreen(rsw->core.screen,
						 rootShellWidgetClass);
		}

		if (w != (Widget)NULL) {
			_XtRegisterWindow(root_window, w);

			rswc = (RootShellWidgetClass)w->core.widget_class;

			if (rswc->root_shell.prop_notify != 
			    (RSPropertyNotifyProc)NULL) 
				evh = rswc->root_shell.prop_notify;

			XtInsertEventHandler(w, PropertyChangeMask, False,
					     evh, NULL, XtListHead);
		}

	} 

	if (wid->core.window == root_window)
		wid->core.window = (Window)NULL;
}

/***************************************************************
 *
 * ScreenShellDestroy
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
ScreenShellDestroy OLARGLIST((w))
	OLGRA(Widget, w)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw = (ScreenShellWidget)w;

	if (ssw->screen.prev_app_attrs != (_OlAppAttributes *)NULL) {
		XtFree((char *)ssw->screen.prev_app_attrs);
	}

	if (ssw->screen.app_attrs != (_OlAppAttributes *)NULL) {
		XtFree((char *)ssw->screen.app_attrs);
	}

	if (ssw->screen.dyn_cbs != (OlDynamicScreenCallbacks)NULL) {
		XtFree((char *)ssw->screen.dyn_cbs);
	}

	if (ssw->screen.ol_cursor_font_data != (XFontStruct *)NULL) {
		XFreeFont(XtDisplay(w), ssw->screen.ol_cursor_font_data);
	}

	_OlgFreeDeviceData(ssw->core.screen);
	_OlDeleteShellFromDisplayList(w);
}

/***************************************************************
 *
 * DisplayShellDestroy
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
DisplayShellDestroy OLARGLIST((w))
	OLGRA(Widget, w)
/*FTNPROTOE*/
{
	extern	void	_OlFlush50PercentGreyCache(void);
	extern	void	_OlFlush75PercentGreyCache(void);

	_OlCleanupPDVEDB(XtDisplay(w));

	_OlFlush50PercentGreyCache();
	_OlFlush75PercentGreyCache();

	if (XtDisplay(w) == toplevelDisplay) 
		toplevelDisplay = (Display *)NULL;
}

/***************************************************************
 *
 * GeometryManager
 *
 ***************************************************************/

/*FTNPROTOB*/
static XtGeometryResult
GeometryManager OLARGLIST ((gw, request, reply))
			    OLARG(Widget, 	      gw)
			    OLARG(XtWidgetGeometry*,  request)
			    OLGRA(XtWidgetGeometry*,  reply)
/*FTNPROTOB*/
{
    return XtGeometryYes;	/* let them be free! */
}

/***************************************************************
 *
 * RootGeometryManager
 *
 ***************************************************************/

/*FTNPROTOB*/
static XtGeometryResult
RootGeometryManager OLARGLIST ((gw, request, reply))
			    OLARG(Widget, 	      gw)
			    OLARG(XtWidgetGeometry*,  request)
			    OLGRA(XtWidgetGeometry*,  reply)
/*FTNPROTOE*/
{
    return XtGeometryNo;	/* we cant - so dont! */
}

/***************************************************************
 *
 * RootSetValues
 *
 ***************************************************************/

/* ARGSUSED */
/*FTNPROTOB*/
static Boolean
RootSetValues OLARGLIST((old, ref, new, args, num_args))
		OLARG(Widget,	 old)
		OLARG(Widget,	 ref)
		OLARG(Widget,    new)
		OLARG(ArgList,   args)
		OLGRA(Cardinal*, num_args)
/*FTNPROTOE*/
{
	RootShellWidget		nw = (RootShellWidget) new;
	RootShellWidget		ow = (RootShellWidget) old;
	RootShellWidgetClass	rswc;

	rswc = (RootShellWidgetClass)(nw->core.widget_class);

#define _READONLY(field)	nw->field = ow->field

	_READONLY(core.x);
	_READONLY(core.y);
	_READONLY(core.width);
	_READONLY(core.height);
	_READONLY(core.border_width);
	_READONLY(core.background_pixel);
	_READONLY(core.depth);
	_READONLY(core.colormap);
	_READONLY(core.screen);
	_READONLY(core.window);
	_READONLY(shell.visual);
	_READONLY(shell.allow_shell_resize);
	_READONLY(shell.client_specified);
	_READONLY(shell.override_redirect);
	_READONLY(root.root_property);
	_READONLY(root.property_string);
#undef	_READONLY

	if (ow->root.appl_shell == (Widget)NULL &&
	    nw->root.appl_shell != (Widget)NULL &&
	    XtIsSubclass(nw->root.appl_shell,
			 applicationShellWidgetClass))
		_OlGetRootShellApplRes(nw, args, *num_args);
	else
		nw->root.appl_shell = ow->root.appl_shell;

	if (rswc->root_shell.appl_res != (XtResourceList)NULL &&
	    rswc->root_shell.num_appl_res > 0) {
		XtSetSubvalues((XtPointer)nw,
			       rswc->root_shell.appl_res,
			       rswc->root_shell.num_appl_res,
			       args, *num_args);
	}
			
	return (FALSE);
}

/***************************************************************
 *
 * RootGetValuesHook
 *
 ***************************************************************/

/* ARGSUSED */
/*FTNPROTOB*/
static void
RootGetValuesHook OLARGLIST((w, args, num_args))
		OLARG(Widget,		w)
		OLARG(ArgList,		args)
		OLGRA(Cardinal *,	num_args)
/*FTNPROTOE*/
{
	RootShellWidgetClass	rswc = (RootShellWidgetClass)(w->core.widget_class);

	if (rswc->root_shell.appl_res != (XtResourceList)NULL &&
	    rswc->root_shell.num_appl_res > 0) {
		XtGetSubvalues((XtPointer)w, 
			       rswc->root_shell.appl_res,
			       rswc->root_shell.num_appl_res,
			       args, *num_args);
	}
}
/***************************************************************
 *
 * ScreenShellSetValues
 *
 ***************************************************************/

/* ARGSUSED */
/*FTNPROTOB*/
static Boolean
ScreenShellSetValues OLARGLIST((old, ref, new, args, num_args))
		OLARG(Widget,	 old)
		OLARG(Widget,	 ref)
		OLARG(Widget,    new)
		OLARG(ArgList,   args)
		OLGRA(Cardinal*, num_args)
/*FTNPROTOE*/
{
	ScreenShellWidget nw = (ScreenShellWidget) new;
	ScreenShellWidget ow = (ScreenShellWidget) old;

#define _READONLY(field)	nw->field = ow->field

	_READONLY(screen.ol_cursor_font_id);
	_READONLY(screen.ol_cursor_font_data);

	if (nw->screen.ol_cursor_font_name != ow->screen.ol_cursor_font_name)
		loadCursorFont(nw);
	if (nw->screen.three_d != ow->screen.three_d)
		Check3D(nw);

	nw->screen.app_attrs_need_update = (Boolean)False;
#undef	_READONLY
	return (Boolean)False;
}

/***************************************************************
 *
 * RootShellOfScreen
 *
 ***************************************************************/

/*FTNPROTOB*/
static Widget
RootShellOfScreen OLARGLIST (( wc, screen ))
		     	OLARG(WidgetClass,	wc)
		    	OLGRA(Screen *,		screen)
/*FTNPROTOE*/
{
	RootShellWidgetClass	rswc = (RootShellWidgetClass)wc;
	Widget			*roots = rswc->root_shell.root_shells;
	Cardinal		num    = rswc->root_shell.num_roots;
	Cardinal		i;

	if (roots != (Widget *)NULL) {
		for (i = 0; i < num; i++) {
			if (roots[i]->core.screen == screen /* ||
			    roots[i]->core.window == RootWindowOfScreen(screen) */) {
				return roots[i];
			}
		}
	
		return ((Widget) NULL);
	}

	return ((Widget) NULL);
}


/***************************************************************
 *
 * DisplayShellOfScreen
 *
 ***************************************************************/

/*FTNPROTOB*/
static Widget
DisplayShellOfScreen OLARGLIST (( wc, screen ))
		     	OLARG(WidgetClass,	wc)
		    	OLGRA(Screen *,		screen)
/*FTNPROTOE*/
{
	return RootShellOfScreen(wc, ScreenOfDisplay(DisplayOfScreen(screen), 0));
}

/***************************************************************
 *
 * _shelldied
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
_shelldied OLARGLIST((shell, client_d, call_d))
		OLARG(Widget,		shell)
		OLARG(caddr_t,		client_d)
		OLGRA(caddr_t,		call_d)
/*FTNPROTOE*/
{
	RootShellWidget 	root = (RootShellWidget)client_d;
	RSDeleteShellProc	rootp;

	rootp = 
	   ((RootShellWidgetClass)root->core.widget_class)->root_shell.delete_shell;

	if (rootp != (RSDeleteShellProc)NULL)
		(*rootp)(root, shell);
}

/***************************************************************
 *
 * AddShell
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
AddShell OLARGLIST(( root, shell ))
		OLARG(RootShellWidget,	root)
		OLGRA(Widget,		shell)
/*FTNPROTOE*/
{
	register int	i;

	if (VECTORFULL(root->root.num_shells, VECTOR_INCR) ||
	    root->root.num_shells == 0) {
		root->root.shells = (Widget *)XtRealloc(
						(char *)root->root.shells,
						sizeof(Widget) * 
							(root->root.num_shells +
							VECTOR_INCR));
	}

	for (i = 0; i < root->root.num_shells; i++) {
		if (root->root.shells[i] == shell) {
			return; /* duplicates not allowed */
		}
	}

	root->root.shells[root->root.num_shells++] = shell;

	XtAddCallback(shell, XtNdestroyCallback,
		      (XtCallbackProc)_shelldied, (caddr_t)root);
}

/***************************************************************
 *
 * DeleteShell
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
DeleteShell OLARGLIST(( root, shell ))
		OLARG(RootShellWidget,	root)
		OLGRA(Widget,		shell)
/*FTNPROTOE*/
{
	register int	i;

	if (root->root.num_shells == 0 || root->root.shells == (Widget *)NULL)
		return;

	for (i = 0; i < root->root.num_shells; i++) {
		if (root->root.shells[i] == shell) {
			break;
		}
	}

	if (i == root->root.num_shells) return; /* not found */

	XtRemoveCallback(shell, XtNdestroyCallback,
			 (XtCallbackProc)_shelldied, (caddr_t)root);

	root->root.num_shells--;

	if (i < root->root.num_shells) { /* not at end */
		memcpy((char *)(root->root.shells + i),
		       (char *)(root->root.shells + i + 1),
		       (root->root.num_shells - i) * sizeof(Widget));
	}

	root->root.shells[root->root.num_shells] = (Widget)NULL;

	if (root->root.num_shells == 0 && 
	    root->root.shells != (Widget *)NULL) {
		XtFree((char *)root->root.shells);
		root->root.shells = (Widget *)NULL;

		XtDestroyWidget((Widget)root);
	}
}

/***************************************************************
 *
 * AddRoot
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
AddRoot OLARGLIST(( root, wc ))
		OLARG(RootShellWidget,		root)
		OLGRA(RootShellWidgetClass,	wc)
/*FTNPROTOE*/
{
	register int		i;

	if (VECTORFULL(wc->root_shell.num_roots, VECTOR_INCR) ||
	    wc->root_shell.num_roots == 0) {
		wc->root_shell.root_shells =
				(Widget *)XtRealloc(
					(char *)wc->root_shell.root_shells,
					sizeof(Widget) *
					(wc->root_shell.num_roots + 
					 VECTOR_INCR));
	}

	for (i = 0; i < wc->root_shell.num_roots; i++) {
		if (wc->root_shell.root_shells[i] == (Widget)root)
			return;
	}

	wc->root_shell.root_shells[wc->root_shell.num_roots++] = (Widget)root;
}

/***************************************************************
 *
 * DeleteRoot
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
DeleteRoot OLARGLIST(( root, wc ))
		OLARG(RootShellWidget,		root)
		OLGRA(RootShellWidgetClass,	wc)
/*FTNPROTOE*/
{
	register int		i;

	if (wc->root_shell.num_roots == 0 ||
	    wc->root_shell.root_shells == (Widget *)NULL)
		return;

	for (i = 0; i < wc->root_shell.num_roots; i++) {
		if (wc->root_shell.root_shells[i] == (Widget)root)
			break;
	}

	if (i == wc->root_shell.num_roots) return; /* not found */

	wc->root_shell.num_roots--;

	if (i < wc->root_shell.num_roots) { /* not at end */
		memcpy((char *)(wc->root_shell.root_shells + i),
		       (char *)(wc->root_shell.root_shells + i + 1),
		       (wc->root_shell.num_roots - i) * sizeof(Widget));
	}

	wc->root_shell.root_shells[wc->root_shell.num_roots] = (Widget)NULL;

	if (wc->root_shell.num_roots == 0 &&
	    wc->root_shell.root_shells != (Widget *)NULL){
		XtFree((char *)wc->root_shell.root_shells);
		wc->root_shell.root_shells = (Widget *)NULL;
	}
}

/***************************************************************
 *
 * ResourceManagerPropUpdated
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
ResourceManagerPropUpdated OLARGLIST(( w ))
	OLGRA(Widget,	w)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw = (DisplayShellWidget)w;
	XrmDatabase		rdb,
	                        trdb = NULL;
	int			i;
	char			*xdefs;
	Display			*dpy = XtDisplay(w);
	Boolean			db_rewritten = FALSE;

	if (!_GetRootShellPropString((RootShellWidget)dsw)) return; /* oops */

	rdb = XrmGetStringDatabase(dsw->root.property_string);

	if (rdb != (XrmDatabase)NULL) {
	    db_rewritten = RewriteRDBForWPS((RootShellWidget)dsw, &rdb, &trdb, (XtPointer)NULL);
	    if (db_rewritten)
		XrmMergeDatabases(trdb, &(dsw->core.screen->display->db));
	    else
		XrmMergeDatabases(rdb, &(dsw->core.screen->display->db));
	}

	if (dpy->xdefaults != (char *)NULL)
		XFree(dpy->xdefaults);

	dpy->xdefaults = Xcalloc(strlen(dsw->root.property_string) + 1,
				 sizeof(char));

	strcpy(dpy->xdefaults, dsw->root.property_string);

	_OlGetRootShellApplRes((RootShellWidget)w, (ArgList)NULL, (Cardinal)0);

	if (XtHasCallbacks(w, XtNpropNotifyCallback) == XtCallbackHasSome)
		XtCallCallbacks(w,XtNpropNotifyCallback, (XtPointer)NULL);

	for (i = 0; i < dsw->root.num_shells; i++) {
		ScreenShellWidget	ssw;
		RSPropChangedProc	prop_changed;
		ScreenShellWidgetClass	sswc;

		w = dsw->root.shells[i];

		if (!XtIsSubclass(w, screenShellWidgetClass)) continue;

		ssw = (ScreenShellWidget)w;

		sswc         = (ScreenShellWidgetClass)ssw->core.widget_class;
		prop_changed = sswc->screen_shell.rm_prop_changed;

		ssw->screen.doing_dynamic_res_processing = True;


		if (prop_changed != (RSPropChangedProc)NULL) {
			(*prop_changed)((Widget)ssw);
		}
		ssw->screen.doing_dynamic_res_processing = False;
	}
}

/***************************************************************
 *
 * NotifyScreenOfRMUpdate
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
NotifyScreenOfRMUpdate OLARGLIST(( w ))
	OLGRA(Widget,	w)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw = (ScreenShellWidget)w;

	_OlGetRootShellApplRes((RootShellWidget)w, (ArgList)NULL, (Cardinal)0);

	ssw->screen.app_attrs_need_update = (Boolean)True;

	Check3D(ssw);

	if (toplevelDisplay != (Display *)NULL &&
	    XtScreen(w) == DefaultScreenOfDisplay(toplevelDisplay))
		OlCallDynamicCallbacks(); /* backwards compatibility */

	DynamicHandler((Widget) ssw);
	OlCallDynamicScreenCBs(XtScreen(w));

	if (XtHasCallbacks(w, XtNpropNotifyCallback) == XtCallbackHasSome)
		XtCallCallbacks(w, XtNpropNotifyCallback, (XtPointer)NULL);
}

/***************************************************************
 *
 * ScreenResourcesPropUpdated
 *
 ***************************************************************/

/*FTNPROTOB*/
static void
ScreenResourcesPropUpdated OLARGLIST(( w ))
	OLGRA(Widget,	w)
/*FTNPROTOE*/
{
}

/********************** user functions **********************/


/***************************************************************
 *
 * The following mechanism is used to take Workspace properties
 * and rewrite them for use in an Xt environment.
 *
 ***************************************************************/

static Boolean	rewriting_rules_inited = FALSE;

static XrmQuark
OpenWindows OL_NO_ARGS()
{
    /* quark WPS prefix ... */

    return(XrmStringToQuark("OpenWindows"));
}

/* function proto for rewriting rule function */

typedef	Boolean	(*WPSRewritingRuleProc)(XrmDatabase		*database,
					RootShellWidget		rsw,
				        XrmQuark		target,
				        XrmBindingList		bindings,
				        XrmQuarkList		quarks,
				        Cardinal		num_quarks,
				        XrmRepresentation*	type,
				        XrmValue*		value,
				        XtPointer		closure);

/* the rewriting rules themselves ... */
 
static Boolean
_GenericRule(XrmDatabase*       rdb,
          RootShellWidget       rsw,
          XrmQuark              target,
          XrmBindingList        bindings,
          XrmQuarkList          quarks,
          Cardinal              num_quarks,
          XrmRepresentation*    type,
          XrmValue*             value,
          XtPointer             closure)
{
        if (num_quarks != 2 ||
            !(quarks[0] == OpenWindows() && quarks[1] == target))
                return ((Boolean)False);
 
        /*
         * store as *target:    <value>
         */
 
        bindings[0] = XrmBindLoosely;
        quarks[0]   = quarks[1];
        quarks[1]   = NULLQUARK;
 
        XrmQPutResource(rdb, bindings, quarks, *type, value);
 
        return ((Boolean)True);
}
 
static Boolean   
_KeyboardCommandsRule(XrmDatabase*      rdb,
                 RootShellWidget        rsw,
                 XrmQuark               target,
                 XrmBindingList         bindings,
                 XrmQuarkList           quarks,
                 Cardinal               num_quarks,
                 XrmRepresentation*     type,
                 XrmValue*              value,
                 XtPointer              closure)
{
        if (num_quarks != 2 ||
            !(quarks[0] == OpenWindows() && quarks[1] == target))
                return ((Boolean)False);
 
        /*
         * store as *Mouseless: True/False
         *
         * KeyboardCommands             Mouseless
         * ----------------             ---------
         * Full                 ->      True
         * Basic                ->      False
         * SunView1             ->      False
         */
 
        if (value->addr != NULL) {
            if (!strcmp(value->addr, "Full")) {
                bindings[0] = XrmBindLoosely;
                quarks[0]   = XrmStringToQuark("Mouseless");
                quarks[1]   = NULLQUARK;
                value->addr = (XtPointer) "True";
                value->size = strlen("True") + 1;
                XrmQPutResource(rdb, bindings, quarks, *type, value);
                return ((Boolean)True);
            } else if (!strcmp(value->addr, "SunView1") ||
                       !strcmp(value->addr, "Basic")) {
                bindings[0] = XrmBindLoosely;
                quarks[0]   = XrmStringToQuark("Mouseless");
                quarks[1]   = NULLQUARK;
                value->addr = (XtPointer) "False";
                value->size = strlen("False") + 1;
                XrmQPutResource(rdb, bindings, quarks, *type, value);
                return ((Boolean)True);
            }
        }
 
        return ((Boolean)False);
}
 
static Boolean
_MultiClickTimeoutRule(XrmDatabase*             rdb,
                       RootShellWidget          rsw,
                       XrmQuark                 target,
                       XrmBindingList           bindings,
                       XrmQuarkList             quarks,
                       Cardinal                 num_quarks,
                       XrmRepresentation*       type,
                       XrmValue*                value,
                       XtPointer                closure)
{                       
        if (num_quarks != 2 ||
            !(quarks[0] == OpenWindows() && quarks[1] == target))
                return ((Boolean)False);
 
        /*
         * store as *MultiClickTimeout: <value>*100
         */
        
        num_quarks--;
        bindings[0] = XrmBindLoosely;
        quarks[0]   = XrmStringToQuark("MultiClickTimeout");
        quarks[1]   = NULLQUARK;
 
        if (value->addr != NULL) {
            int i = atoi((String) value->addr);
 
            if (i > 0) {
                static char val_str[80];
                
                i *= 100;
                sprintf(val_str, "%d", i);
                value->addr = (XtPointer) val_str;
                value->size = strlen(val_str) + 1;
                XrmQPutResource(rdb, bindings, quarks, *type, value);
                return ((Boolean) True);
            }
        }
        return ((Boolean) False);
}
 
static Boolean   
_ScrollbarPlacementRule(XrmDatabase*            rdb,
                 RootShellWidget                rsw,
                 XrmQuark                       target,
                 XrmBindingList                 bindings,
                 XrmQuarkList                   quarks,
                 Cardinal                       num_quarks,
                 XrmRepresentation*             type,
                 XrmValue*                      value,
                 XtPointer                      closure)
{
        if (num_quarks != 2 ||
            !(quarks[0] == OpenWindows() && quarks[1] == target))
                return ((Boolean)False);
 
        /*
         * store as *AlignVertical:     <value>
         */
 
        bindings[0] = XrmBindLoosely;
        quarks[0]   = XrmStringToQuark("AlignVertical");
        quarks[1]   = NULLQUARK;
        XrmQPutResource(rdb, bindings, quarks, *type, value);
 
        return ((Boolean)True);
}
 
static Boolean
_SelectDisplaysMenuRule(XrmDatabase*    rdb,
                 RootShellWidget        rsw,
                 XrmQuark               target,
                 XrmBindingList         bindings,
                 XrmQuarkList           quarks,
                 Cardinal               num_quarks,
                 XrmRepresentation*     type,
                 XrmValue*              value,
                 XtPointer              closure)
{
        if (num_quarks != 2 ||
            !(quarks[0] == OpenWindows() && quarks[1] == target))
                return ((Boolean)False);
 
        /*
         * store as *SelectDoesPreview: True/False
         *
         * SelectDisplaysMenu           SelectDoesPreview
         * ------------------           -----------------
         * True                 ->      False
         * False                ->      True
         */
 
        if (value->addr != NULL) {
            if (!strcmp(value->addr, "True")) {
                bindings[0] = XrmBindLoosely;
                quarks[0]   = XrmStringToQuark("SelectDoesPreview");
                quarks[1]   = NULLQUARK;
                value->addr = (XtPointer) "False";
                value->size = strlen("False") + 1;
                XrmQPutResource(rdb, bindings, quarks, *type, value);
                return ((Boolean)True);
            } else if (!strcmp(value->addr, "False")) {
                bindings[0] = XrmBindLoosely;
                quarks[0]   = XrmStringToQuark("SelectDoesPreview");
                quarks[1]   = NULLQUARK;
                value->addr = (XtPointer) "True";
                value->size = strlen("True") + 1;
                XrmQPutResource(rdb, bindings, quarks, *type, value);
                return ((Boolean)True);
            }
        }
 
        return ((Boolean)False);
}
 
static Boolean
_WindowColorRule(XrmDatabase*           rdb,
                 RootShellWidget        rsw,
                 XrmQuark               target,
                 XrmBindingList         bindings,
                 XrmQuarkList           quarks,
                 Cardinal               num_quarks,
                 XrmRepresentation*     type,
                 XrmValue*              value,
                 XtPointer              closure)
{
        if (num_quarks != 2 ||
            !(quarks[0] == OpenWindows() && quarks[1] == target))
                return ((Boolean)False);
 
        /*
         * store as *Background:        <value>
         */
        
        num_quarks--;
        bindings[0] = XrmBindLoosely;
        quarks[0]   = XrmStringToQuark("Background");
        quarks[1]   = NULLQUARK;
        XrmQPutResource(rdb, bindings, quarks, *type, value);
 
        return ((Boolean)True);
}

typedef	struct	_wps_rewriting_rule {
		union {
			String		resource_string;
			XrmQuark	resource_quark;
		} res;
		WPSRewritingRuleProc	rewriting_rule;
} WPSRewritingRule, *WPSRewritingRulePtr;

/*
 * this table defines the resources of the form
 * OpenWindows{.|*}<resource> that are to be rewritten
 * for re-inclusion into the resource database in a form
 * that can be applied to widget instance heirarchies.
 *
 * the rewriting rule is a function of type WPSRewritingRuleProc
 * which will be invoked to actually effect the rewriting of
 * the current WPS resource entry into the more appropriate
 * form, this will usually just take the form of a call to
 * XrmQPutResource.
 */

static WPSRewritingRule	rewriting_rule_table[] = {
	/* resource name		rewriting rule */
        { "Beep",                       _GenericRule            },
        { "DragRightDistance",          _GenericRule            },
        { "KeyboardCommands",           _KeyboardCommandsRule   },
        { "MultiClickTimeout",          _MultiClickTimeoutRule  },
        { "ScrollbarPlacement",         _ScrollbarPlacementRule },
        { "SelectDisplaysMenu",         _SelectDisplaysMenuRule },
        { "WindowColor",                _WindowColorRule        },
};

/*
 * since rewriting the contents of a resource database is prohibited
 * during an enumeration of that database, entries found during the
 * enumeration as candidates for rewriting must be recorded for
 * rewriting after the database has been enumerated. This data
 * structure following provides a function closure for entries
 * requiring the application of a rewriting rule.
 */

typedef	struct _wps_rr_proc_closure *WPSRRProcClosurePtr;

typedef	struct	_wps_rr_proc_closure {
	WPSRRProcClosurePtr	next;
	unsigned int		rr_table_index;
	XrmBindingList		bindings;
	XrmQuarkList		quarks;
	Cardinal		num_quarks;
	XrmRepresentation	type;
	XrmValue		value;
} WPSRRProcClosure;

static WPSRRProcClosurePtr	wps_rr_closure_list = (WPSRRProcClosurePtr)NULL;

#define	SizeOfWPSRRProcClosure(nq)	(sizeof(WPSRRProcClosure) +	 \
					 ((nq + 1) * sizeof(XrmQuark)) + \
					 ((nq) * sizeof(XrmBinding)))

#define	QuarksOfWPSRRProcClosurePtr(wpsrrpcp)				 \
	((XrmQuarkList)(((unsigned char *)(wpsrrpcp)) +			 \
			  sizeof(WPSRRProcClosure)))

#define	BindingsOfWPSRRProcClosurePtr(wpsrrpcp)				\
	((XrmBindingList)(((unsigned char *)(wpsrrpcp)) + 		\
					   sizeof(WPSRRProcClosure) +	\
			(((wpsrrpcp)->num_quarks + 1) * sizeof(XrmQuark))))

/*
 * rewriting rule table comparator .. used by qsort/bsearch
 */

static int
_ComparWPSRR(const void * i, const void * j)
{
	WPSRewritingRulePtr	ip = (WPSRewritingRulePtr)i,
				jp = (WPSRewritingRulePtr)j;

	return ((int)(ip->res.resource_quark) - (int)(jp->res.resource_quark));
}

/*
 * the initialiser for the rewriting rule mechanism.
 */

/*FTNPROTOB*/
static void
InitializeWPSRewritingRules(void)
/*FTNPROTOE*/
{
	unsigned int		i;
	WPSRewritingRulePtr	wpsrrp = rewriting_rule_table;

	if (rewriting_rules_inited) return; /* already init'd */

	/* quark resource table entries */

	for (i = 0; i < XtNumber(rewriting_rule_table); i++) {
		wpsrrp[i].res.resource_quark =
			XrmStringToQuark(wpsrrp[i].res.resource_string);
	}

	/* ensure they are in ascending order ... */

	qsort((char *)rewriting_rule_table, XtNumber(rewriting_rule_table),
	      sizeof(WPSRewritingRule), _ComparWPSRR);

	rewriting_rules_inited = TRUE;
}

/*
 * this is the database enumeration function called from _EnumerateResourceDB.
 */

static Boolean
_DBRewriteEnumeration(XrmDatabase*	database,
		      XrmBindingList	bindings,
		      XrmQuarkList	quarks,
		      XrmRepresentation	*type,
		      XrmValue		*value,
		      XtPointer		closure)
{
	WPSRewritingRulePtr	wpsrrp	     = (WPSRewritingRulePtr)NULL;
	Cardinal		num_quarks   = (Cardinal)0;
	int			i;

	for(; quarks[num_quarks] != NULLQUARK; num_quarks++)
	;

	
	wpsrrp = (WPSRewritingRulePtr)bsearch((char *)&(quarks[num_quarks - 1]),
					      (char *)rewriting_rule_table,
					      XtNumber(rewriting_rule_table),
					      sizeof(WPSRewritingRule),
					      _ComparWPSRR);

	/*
	 * we cant apply the rewriting rule while we are enumerating the
	 * database according to the spec, therefore we must build a
	 * proc closure to be executed after we have completed the
	 * enumeration.
	 */

	if (wpsrrp != (WPSRewritingRulePtr)NULL) {
		WPSRRProcClosurePtr	wpsrrpcp;

		wpsrrpcp = (WPSRRProcClosurePtr)
				XtCalloc(1, SizeOfWPSRRProcClosure(num_quarks));

		wpsrrpcp->rr_table_index = wpsrrp - rewriting_rule_table;
		wpsrrpcp->num_quarks     = num_quarks;
		wpsrrpcp->type		 = *type;
		wpsrrpcp->value.size	 = value->size;
		wpsrrpcp->value.addr	 = value->addr;

		wpsrrpcp->quarks = QuarksOfWPSRRProcClosurePtr(wpsrrpcp);

		memcpy((char *)QuarksOfWPSRRProcClosurePtr(wpsrrpcp),
		       (char *)quarks,
		       (num_quarks + 1) * sizeof(XrmQuark));/* inc NULLQUARK */

		wpsrrpcp->bindings = BindingsOfWPSRRProcClosurePtr(wpsrrpcp);

		memcpy((char *)BindingsOfWPSRRProcClosurePtr(wpsrrpcp),
		       (char *)bindings,
		       num_quarks * sizeof(XrmBinding));
		
		wpsrrpcp->next      = wps_rr_closure_list;
		wps_rr_closure_list = wpsrrpcp;
	}

	return((Boolean)False);
}

#define SLIST_LEN	9

static Bool
_EnumerateResourceDB(XrmDatabase	db,
		     XrmQuark		base,
		     XrmQuarkList	res_names,
		     Cardinal		num_resources,
		     Boolean		(*DBEnum)(),
		     XtPointer		closure)
{
    XrmHashTable	stack_srch_list[SLIST_LEN];
    XrmHashTable *	search_list = stack_srch_list;
    unsigned int	slist_len   = SLIST_LEN;
    XrmQuark		names[3];

    XrmRepresentation 	res_type;
    XrmValue 		res_value;
    XrmBinding		bind_list[2];
    int			i;
    Bool		retval = False;

    names[0] = base;
    names[1] = names[2] = NULLQUARK;
    while (!XrmQGetSearchList(db, names, names,
			      search_list, slist_len))
    {
	if (search_list == stack_srch_list)
	    search_list = NULL;
	search_list = (XrmHashTable *) XtRealloc((XtPointer) search_list,
						 sizeof(XrmHashTable) *
						 (slist_len *= 2));
    }

    bind_list[0] = bind_list[1] = XrmBindTightly;
    for (i = 0; i < num_resources; i++) {
	if (XrmQGetSearchResource(search_list, res_names[i], NULL,
				  &res_type, &res_value))
	{
	    names[1] = res_names[i];
	    if ((*DBEnum)(db, bind_list, names,
			  &res_type, &res_value, closure))
	    {
		retval = True;
		break;
	    }
	}
    }

    if (search_list != stack_srch_list)
	XtFree((XtPointer) search_list);
    return(retval);
}

#undef SLIST_LEN
			   
/*
 * rewrite a resource database, locating all the WorkSpace Properties
 * applicable and rewrite them in the database according the their
 * rewriting rules.
 *
 * returns True if any resources have been rewritten False otherwise;
 *
 */

static Boolean
RewriteRDBForWPS(RootShellWidget	rsw,
		 XrmDatabase*		rdb,
		 XrmDatabase*		trdb,
		 XtPointer		closure)
{
	XrmDatabase*		prdb;
	WPSRRProcClosurePtr	wpsrrpcp;
	WPSRRProcClosurePtr	temp;
	Boolean			ret = (Boolean)False;
	int			i;
	XrmQuarkList		res_names;
	
	res_names = (XrmQuark *) XtMalloc(sizeof(XrmQuark)
					  *XtNumber(rewriting_rule_table));
	for (i=0; i < XtNumber(rewriting_rule_table); i++)
	    res_names[i] = rewriting_rule_table[i].res.resource_quark;
	(void) _EnumerateResourceDB(*rdb, OpenWindows(), res_names, i,
				    _DBRewriteEnumeration,
				    closure);
	XtFree((XtPointer) res_names);

	if (wps_rr_closure_list == (WPSRRProcClosurePtr)NULL)
		return ((Boolean)False);

	prdb = ((trdb == (XrmDatabase*)NULL) ? rdb : trdb);

	for (wpsrrpcp =  wps_rr_closure_list;
	     wpsrrpcp != (WPSRRProcClosurePtr)NULL;) {
		unsigned int	idx = wpsrrpcp->rr_table_index;

		ret |= (*rewriting_rule_table[idx].rewriting_rule)(
				 prdb,
				 rsw,
				 rewriting_rule_table[idx].res.resource_quark,
				 BindingsOfWPSRRProcClosurePtr(wpsrrpcp),
				 QuarksOfWPSRRProcClosurePtr(wpsrrpcp),
				 wpsrrpcp->num_quarks,
				 &(wpsrrpcp->type),
				 &(wpsrrpcp->value),
				 closure
		);

		temp = wpsrrpcp->next;
		XtFree((char *)wpsrrpcp);
		wpsrrpcp = temp;
	}

	/*
	 * mark the database as being updated ... if it was .....
	 */

	if (ret) {
		XrmPutStringResource(prdb, "_OlRDBBeenRewritten", "True");
	}

	wps_rr_closure_list = (WPSRRProcClosurePtr)NULL;

	return (ret);
}

/*FTNPROTOB*/
void
_SetDefaultAppCon OLARGLIST(( app_con ))
	OLGRA( XtAppContext,	app_con)
/*FTNPROTOE*/
{
	ProcessContext	proc = _XtGetProcessContext();

	if (proc->defaultAppContext == (XtAppContext)NULL) {
		proc->defaultAppContext = app_con;
	}
}

/*FTNPROTOB*/
Widget
_OlRootShellOfScreen OLARGLIST(( screen, subclass ))
			OLARG(Screen *,		screen)
			OLGRA(WidgetClass,	subclass)
/*FTNPROTOE*/
{
	register WidgetClass	wc;
	RSRootRegisteredProc	rootp;
	Widget			w = (Widget)NULL;

	for (wc = subclass;
	     wc != (WidgetClass)NULL && wc != rootShellWidgetClass;
	     wc = wc->core_class.superclass)
	;

	if (wc == (WidgetClass)NULL) return (Widget)NULL;

	rootp =
	  ((RootShellWidgetClass)subclass)->root_shell.root_registered;

	if (rootp != (RSRootRegisteredProc)NULL )
			w = (*rootp)(subclass, screen);

	return (w);
}


/*FTNPROTOB*/
void
_OlAddShellToRootList OLARGLIST(( shell, subclass ))
			OLARG(Widget,		shell)
			OLGRA(WidgetClass,	subclass)
/*FTNPROTOE*/
{
	RootShellWidget		root;
	RSAddShellProc		rootp;
	RootShellWidgetClass	rswc;

	if (!XtIsSubclass(shell, shellWidgetClass))
		return;

	root = (RootShellWidget)_OlRootShellOfScreen(shell->core.screen,
						     subclass);

        if (root == (RootShellWidget)NULL) {
		return;
	}

	rswc = (RootShellWidgetClass)root->core.widget_class;
	rootp = rswc->root_shell.add_shell;

	if (rootp != (RSAddShellProc)NULL)
		(*rootp)(root, shell);
}

/*FTNPROTOB*/
void
_OlDeleteShellFromRootList OLARGLIST(( shell, subclass ))
			OLARG(Widget,		shell)
			OLGRA(WidgetClass,	subclass)
/*FTNPROTOE*/
{
	RootShellWidget		root;
	RSAddShellProc		rootp;
	RootShellWidgetClass	rswc;

	if (!XtIsSubclass(shell, shellWidgetClass))
		return;

	root = (RootShellWidget)_OlRootShellOfScreen(shell->core.screen,
						    subclass);

        if (root == (RootShellWidget)NULL) {
		return;
	}

	rswc = (RootShellWidgetClass)root->core.widget_class;
	rootp = rswc->root_shell.delete_shell;

	if (rootp != (RSAddShellProc)NULL)
		(*rootp)(root, shell);
}

/*FTNPROTOB*/
void
_OlAddShellToDisplayList OLARGLIST(( shell ))
			OLGRA(Widget,	shell)
/*FTNPROTOE*/
{
	_OlAddShellToRootList(shell, displayShellWidgetClass);
}

/*FTNPROTOB*/
void
_OlDeleteShellFromDisplayList OLARGLIST(( shell ))
			OLGRA(Widget,	shell)
/*FTNPROTOE*/
{
	_OlDeleteShellFromRootList(shell, displayShellWidgetClass);
}

/*FTNPROTOB*/
void
_OlAddShellToScreenList OLARGLIST(( shell ))
			OLGRA(Widget,	shell)
/*FTNPROTOE*/
{
	_OlAddShellToRootList(shell, screenShellWidgetClass);
}

/*FTNPROTOB*/
void
_OlDeleteShellFromScreenList OLARGLIST(( shell ))
			OLGRA(Widget,	shell)
/*FTNPROTOE*/
{
	_OlDeleteShellFromRootList(shell, screenShellWidgetClass);
}

/*
 * a tad inefficient but it gets the job done .... since there is unlikely
 * to be many subclasses of root it doesnt really matter too much!
 *
 * the overhead is a redundant DB probe per resource per subclass overridden.
 */

static void
_FetchApplRes OLARGLIST((rsw, wc, args, num_args))
	OLARG(register RootShellWidget,	rsw)
	OLARG(register WidgetClass,	wc)
	OLARG(register ArgList,		args)
	OLGRA(register Cardinal,	num_args)
{
	if (wc != rootShellWidgetClass)
		_FetchApplRes(rsw, wc->core_class.superclass, args, num_args);

	{ 
		Widget			appl = rsw->root.appl_shell;
		RootShellWidgetClass	rswc = (RootShellWidgetClass)wc;

		if (rswc->root_shell.appl_res != (XtResourceList)NULL &&
		    rswc->root_shell.num_appl_res > (Cardinal)NULL) {
			XtGetApplicationResources(appl, (XtPointer)rsw, 
			  	  		  rswc->root_shell.appl_res,
				  		  rswc->root_shell.num_appl_res,
						  (ArgList)NULL, 0);
		}

	}
}
/*FTNPROTOB*/
void
_OlGetRootShellApplRes OLARGLIST((rsw, args, num_args))
	OLARG(RootShellWidget,	rsw)
	OLARG(ArgList,		args)
	OLGRA(Cardinal,		num_args)
/*FTNPROTOE*/
{
	if (!XtIsSubclass((Widget)rsw, rootShellWidgetClass)) return;

	if (rsw->root.appl_shell != (Widget)NULL)
		_FetchApplRes(rsw, rsw->core.widget_class, args, num_args);
}

/***************************** USER CALLS ********************************/


/*************************************************************************
 *
 *	_OlGetListOfDisplayShells()
 *
 * USE THIS LIST AS READ-ONLY!!!!!!
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
_OlGetListOfDisplayShells OLARGLIST((list, num))
	OLARG(Widget **,	list)
	OLGRA(Cardinal *,	num)
/*FTNPROTOE*/
{
	DisplayShellWidgetClass	dswc;

	dswc = (DisplayShellWidgetClass)displayShellWidgetClass;

	*list = dswc->root_shell.root_shells;
	*num  = dswc->root_shell.num_roots;
}

/*************************************************************************
 *
 *	_OlGetListOfScreenShells()
 *
 * USE THIS LIST AS READ-ONLY!!!!!!
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
_OlGetListOfScreenShells OLARGLIST((list, num))
	OLARG(Widget **,	list)
	OLGRA(Cardinal *,	num)
/*FTNPROTOE*/
{
	ScreenShellWidgetClass	sswc;

	sswc = (ScreenShellWidgetClass)screenShellWidgetClass;

	*list = sswc->root_shell.root_shells;
	*num  = sswc->root_shell.num_roots;
}


/*************************************************************************
 *
 *	OlInternAtom
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Atom
OlInternAtom(dpy, name)
	Display *dpy;
	const char *name;
/*FTNPROTOE*/
{
	Widget		dsw;
	Atom		ret;
	XrmValue	from,
			to;

	dsw = _OlGetDisplayShellOfScreen(DefaultScreenOfDisplay(dpy));
	from.addr = (XtPointer) name;
	from.size = strlen(name);

	to.size = sizeof(Atom);
	to.addr = (caddr_t)&ret;

	XtConvertAndStore(dsw, XtRString, &from, XtRAtom, &to);

	return (ret);
}

/*************************************************************************
 *
 *	OlCreateDisplayShell
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Widget
OlCreateDisplayShell OLARGLIST(( w, args, num_args ))
	OLARG(Widget,	w)
	OLARG(ArgList,	args)
	OLGRA(Cardinal,	num_args)
/*FTNPROTOE*/
{
	extern	Widget	OlApplicationWidget;

	Widget		 	shell = _OlGetShellOfWidget(w);
	DisplayShellWidget	dsw;
	ArgList		 	merge_args = args;
	Cardinal	 	merge_num  = num_args;
	Arg			largs[3];
	Cardinal		num = 0;
	String			name;
	Arg			*ash_arg = (Arg *)NULL,
				*scr_arg = (Arg *)NULL;

	if (w == (Widget)NULL || shell == (Widget)NULL) return (Widget)NULL;
	
	dsw = (DisplayShellWidget)_OlGetDisplayShellOfWidget(w);

	for (; num < num_args; num++) {
		if (ash_arg != (Arg *)NULL && 
		    (args[num].name == XtNapplShell ||
		     strcmp(args[num].name, XtNapplShell)))
			ash_arg = args + num;
		if (scr_arg != (Arg *)NULL &&
		    (args[num].name == XtNscreen ||
		     strcmp(args[num].name, XtNscreen)))
			scr_arg = args + num;
	}

	num = 0;

	if (dsw == (DisplayShellWidget)NULL ||
	    dsw->root.appl_shell == (Widget)NULL) {
		ApplicationShellWidget	ash;

		if (XtParent(shell) != (Widget)NULL)
			shell = _OlGetShellOfWidget(XtParent(shell));

		name = shell->core.name;
	
		if (XtIsSubclass(shell, applicationShellWidgetClass) &&
		    ash_arg == (Arg *)NULL) {
			ash = (ApplicationShellWidget)shell;

			XtSetArg(largs[num], XtNapplShell, (XtPointer)ash); 
			num++;
		}

		if (dsw != (DisplayShellWidget)NULL) {
			merge_args = XtMergeArgLists(args, num_args, largs, num);
							    
			XtSetValues((Widget)dsw, merge_args, num_args + num);

			XtFree((char *)merge_args);
		}
	}

	if (dsw == (DisplayShellWidget)NULL) {
		if (scr_arg != (Arg *)NULL) {
			scr_arg->value = (XtArgVal)
					 ScreenOfDisplay(XtDisplay(w), 0);
		} else {
			XtSetArg(largs[num], XtNscreen,
				 ScreenOfDisplay(XtDisplay(w), 0)); num++;

		}
		XtSetArg(largs[num], XtNvendorInstance, w); num++;

		merge_args = XtMergeArgLists(args, num_args,
					     largs , num);
		merge_num  += num;

		dsw = (DisplayShellWidget)
			      XtAppCreateShell(name,
					       (String)NULL,
					       displayShellWidgetClass,
					       XtDisplay(w),
					       merge_args, merge_num);

		if (OlApplicationWidget == (Widget)NULL &&
		    XtIsSubclass(w, applicationShellWidgetClass))
			OlApplicationWidget = w;

		XtFree((char *)merge_args);
	}

	return ((Widget)dsw);
}

/*************************************************************************
 *
 *	OlDestroyDisplayShell
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
OlDestroyDisplayShell OLARGLIST(( widget, xpd ))
	OLARG(Widget,	widget)
	OLGRA(Boolean,	xpd)
/*FTNPROTOE*/
{
	int			i;
	DisplayShellWidget	dsw = (DisplayShellWidget)
					_OlGetDisplayShellOfWidget(widget);

	if (dsw == (DisplayShellWidget)NULL) return;

	if (xpd)
		 for (i = 0; i < dsw->root.num_shells; i++)
			XtDestroyWidget(dsw->root.shells[i]);

	if (dsw->root.num_shells == 0 || xpd) {
		_OlCleanupPDVEDB(dsw->core.screen->display);
		XtDestroyWidget((Widget)dsw);
	}
}

/*************************************************************************
 *
 *	OlCreateScreenShell
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Widget
OlCreateScreenShell OLARGLIST(( w, args, num_args ))
	OLARG(Widget,	w)
	OLARG(ArgList,	args)
	OLGRA(Cardinal,	num_args)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw;
	Widget			shell = _OlGetShellOfWidget(w);
	ApplicationShellWidget	ash;
	ArgList		 	merge_args = args;
	Cardinal	 	merge_num  = num_args;
	Arg			largs[3]; /* a small Scottish seaside town */
	Cardinal		num = 0;
	String			name;
	Arg			*ash_arg = (Arg *)NULL,
				*scr_arg = (Arg *)NULL;

	if (w == (Widget)NULL || shell == (Widget)NULL) return (Widget)NULL;
	
	ssw = (ScreenShellWidget)_OlGetScreenShellOfWidget(w);

	for (; num < num_args; num++) {
		if (ash_arg != (Arg *)NULL && 
		    (args[num].name == XtNapplShell ||
		     strcmp(args[num].name, XtNapplShell)))
			ash_arg = args + num;
		if (scr_arg != (Arg *)NULL &&
		    (args[num].name == XtNscreen ||
		     strcmp(args[num].name, XtNscreen)))
			scr_arg = args + num;
	}

	num = 0;

	if (ssw == (ScreenShellWidget)NULL ||
	    ssw->root.appl_shell == (Widget)NULL) {
		Widget			*list;
		Cardinal		nwidgets;
		DisplayShellWidget	dsw;

		if (XtParent(shell) != (Widget)NULL)
			shell = _OlGetShellOfWidget(XtParent(shell));

		name = shell->core.name;

		if (ash_arg == (Arg *)NULL) {
			if (XtIsSubclass(shell, applicationShellWidgetClass)) {
				ash = (ApplicationShellWidget)shell;
			} else {
				dsw = (DisplayShellWidget)
						_OlGetDisplayShellOfWidget(w);

				if (dsw != (DisplayShellWidget)NULL &&
				    dsw->root.appl_shell != (Widget)NULL)
					ash = (ApplicationShellWidget)
							(dsw->root.appl_shell);
				else
					return ((Widget)ssw);
				
			}

			XtSetArg(largs[num], XtNapplShell, (XtPointer)ash);
			num++;
		}

		_OlGetListOfScreenShells(&list, &nwidgets);

		merge_args = XtMergeArgLists(args, num_args, largs, num);

		while(nwidgets--) {
			if (XtDisplay(*list) == XtDisplay(ash))
				XtSetValues(*list, merge_args, num_args + num);
			list++;
		}

		XtFree((char *)merge_args);
	}

	if (ssw == (ScreenShellWidget)NULL) {
		if (scr_arg != (Arg *)NULL) {
			scr_arg->value = (XtArgVal)(w->core.screen);
		} else {
			XtSetArg(largs[num], XtNscreen, w->core.screen); num++;

		}
		XtSetArg(largs[num], XtNvendorInstance, w); num++;

		merge_args = XtMergeArgLists(args, num_args,
					     largs , num);
		merge_num  += num;

		ssw = (ScreenShellWidget)
				XtAppCreateShell(name,
						 (String)NULL,
						 screenShellWidgetClass,
						 XtDisplay(w),
						 merge_args,
						 merge_num);

		XtFree((char *)merge_args);
	}

	return ((Widget)ssw);
}

/*************************************************************************
 *
 *	OlDestroyScreenShell
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
OlDestroyScreenShell OLARGLIST(( widget, xpd ))
	OLARG(Widget,	widget)
	OLGRA(Boolean,	xpd)
/*FTNPROTOE*/
{
	int			i;
	ScreenShellWidget	ssw = (ScreenShellWidget)
					_OlGetScreenShellOfWidget(widget);

	if (ssw == (ScreenShellWidget)NULL) return;

	if (xpd)
		 for (i = 0; i < ssw->root.num_shells; i++)
			XtDestroyWidget(ssw->root.shells[i]);

	if (ssw->root.num_shells == 0 || xpd) {
		XtDestroyWidget((Widget)ssw);
	}
}

/*************************************************************************
 *
 *	OlgIs3d
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Boolean	OlgIs3d OLARGLIST(( screen ))
	OLGRA(Screen *,	screen)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw;

	ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(screen);

	if (ssw == (ScreenShellWidget)NULL || !ssw->screen.three_d)
		return (Boolean)False;
	else
		return (Boolean)True;
}


/*******************************************************************************
 *
 * OlToolkitInitialize() -  a convenience routine used by applications
 * to initialize the Xt(TM) and OLIT(TM) toolkits
 *
 *******************************************************************************/
/*FTNPROTOB*/
void
OlToolkitInitialize(XtPointer param)
/*FTNPROTOE*/
{
	_OlLoadVendorShell();
}


/*************************************************************************
 *	_OlOnXtGrabList()
 *
 *	naughtiness abounds .... not really relevant to RootShell
 *	but in here becasue we include IntrinsicI.h!
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Boolean
_OlWidgetOnXtGrabList OLARGLIST ((widget))
	OLGRA(Widget,	widget)
/*FTNPROTOE*/
{
	extern Boolean _XtOnGrabList OL_ARGS (( Widget, XtGrabList ));

	XtPerDisplay pd;
	XtPerDisplayInput pdi;
	XtGrabList  grabList;

	pd = _XtGetPerDisplay(XtDisplay(widget));
	pdi = _XtGetPerDisplayInput(XtDisplay(widget));
	grabList = *_XtGetGrabList(pdi);

	return _XtOnGrabList(widget, grabList);
}

/**************************************************************************
 *
 *	_OlRegisterShell
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
_OlRegisterShell OLARGLIST((w))
        OLGRA( Widget, w)
/*FTNPROTOE*/
{
	if (XtIsSubclass(w, shellWidgetClass)) {
		_OlAddShellToDisplayList(w);
		_OlAddShellToScreenList(w);
	}
}

/**************************************************************************
 *
 *	_OlUnregisterShell
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
_OlUnregisterShell OLARGLIST((w))
        OLGRA( Widget, w)
/*FTNPROTOE*/
{
	if (XtIsSubclass(w, shellWidgetClass)) {
		_OlDeleteShellFromDisplayList(w);
		_OlDeleteShellFromScreenList(w);
	}
}

/**************************************************************************
 *
 *	_OlGetDisplayShellOfScreen
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Widget
_OlGetDisplayShellOfScreen OLARGLIST((scr))
	OLGRA(Screen *,	scr)
/*FTNPROTOE*/
{
	scr = ScreenOfDisplay(DisplayOfScreen(scr), 0);
	return _OlRootShellOfScreen(scr, displayShellWidgetClass);
}

/**************************************************************************
 *
 *	_OlGetDisplayShellOfWidget
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Widget
_OlGetDisplayShellOfWidget OLARGLIST((w))
	OLGRA(Widget,	w)
/*FTNPROTOE*/
{
	return _OlRootShellOfScreen(ScreenOfDisplay(XtDisplayOfObject(w), 0),
				     displayShellWidgetClass);
}

/**************************************************************************
 *
 *	_OlGetScreenShellOfWidget
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Widget
_OlGetScreenShellOfWidget OLARGLIST((w))
	OLGRA(Widget,	w)
/*FTNPROTOE*/
{
	return _OlRootShellOfScreen(XtScreenOfObject(w), screenShellWidgetClass);
}

/**************************************************************************
 *
 *	_OlGetScreenShellOfScreen
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Widget
_OlGetScreenShellOfScreen OLARGLIST((scr))
	OLGRA(Screen *,	scr)
/*FTNPROTOE*/
{
	return _OlRootShellOfScreen(scr, screenShellWidgetClass);
}

/**************************************************************************
 *
 *	_OlGetAppAtributesRef
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
static void
_LoadAppAttributes OLARGLIST(( app_attrs, dsw, ssw))
	OLARG(_OlAppAttributes *,	app_attrs)
	OLARG(DisplayShellWidget,	dsw)
	OLGRA(ScreenShellWidget,	ssw)
/*FTNPROTOE*/
{
	if (app_attrs == (_OlAppAttributes *)NULL) return;

	if (dsw != (DisplayShellWidget)NULL) {
#define	Copy(field)	app_attrs->field = dsw->display.field
		Copy(multi_click_timeout);
		Copy(beep_volume);
		Copy(beep);
		Copy(select_does_preview);
		Copy(grab_pointer);
		Copy(grab_server);
		Copy(mouseless);
		Copy(multi_object_count);
		Copy(dont_care);
		Copy(mnemonic_modifiers);
		Copy(show_mnemonics);
		Copy(show_accelerators);
		Copy(shift_name);
		Copy(lock_name);
		Copy(control_name);
		Copy(mod1_name);
		Copy(mod2_name);
		Copy(mod3_name);
		Copy(mod4_name);
		Copy(mod5_name);

		Copy(help_model);
		Copy(mouse_status);

		Copy(key_remap_timeout);
#ifdef  sun
		Copy(use_short_OlWinAttr);
#endif  /* sun */
#undef	Copy
	}
	if (ssw != (ScreenShellWidget)NULL) {
#define	Copy(field)	app_attrs->field = ssw->screen.field
		Copy(mouse_damping_factor);
		Copy(three_d); 
		Copy(scale_map_file);
		Copy(drag_right_distance);
		Copy(menu_mark_region);
		Copy(input_focus_color);
		Copy(text_font_color);
		Copy(text_background);
		Copy(control_background);
		Copy(control_foreground);
		Copy(control_font_color);
		Copy(generic_background);
#undef	Copy
	}
}

/*FTNPROTOB*/
_OlAppAttributes *
_OlGetAppAttributesRef OLARGLIST(( widget ))
	OLGRA( Widget,	widget)
/*FTNPROTOE*/
{
	_OlAppAttributes	*app_attrs = (_OlAppAttributes *)NULL;
	DisplayShellWidget	dsw;
	ScreenShellWidget	ssw;
	Screen			*screen = XtScreenOfObject(widget);

	dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(screen);
	ssw = (ScreenShellWidget) _OlGetScreenShellOfScreen(screen);

	if (ssw != (ScreenShellWidget)NULL && dsw != (DisplayShellWidget)NULL) {
		app_attrs = ssw->screen.app_attrs;
		if (app_attrs == (_OlAppAttributes *)NULL ||
		    ssw->screen.app_attrs_need_update) {
			UpdatePrevAppAttrs(ssw);
			app_attrs = ssw->screen.app_attrs =
				(_OlAppAttributes *)
					XtCalloc(1, sizeof(_OlAppAttributes));
			_LoadAppAttributes(app_attrs, dsw, ssw);
			ssw->screen.app_attrs_need_update = (Boolean)False;
		}

	}

	return (app_attrs);
}

/**************************************************************************
 *
 *	_OlGetPrevAppAttributesRef
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
_OlAppAttributes *
_OlGetPrevAppAttributesRef OLARGLIST(( widget ))
	OLGRA( Widget,	widget)
/*FTNPROTOE*/
{
	_OlAppAttributes	*app_attrs = (_OlAppAttributes *)NULL;
	ScreenShellWidget	ssw;
	Screen			*screen = XtScreenOfObject(widget);

	ssw = (ScreenShellWidget) _OlGetScreenShellOfScreen(screen);

	if (ssw != (ScreenShellWidget)NULL) {
		app_attrs = ssw->screen.prev_app_attrs;
		if (app_attrs == (_OlAppAttributes *)NULL)
			app_attrs = _OlGetAppAttributesRef(widget);
	}
	return (app_attrs);
}

/**************************************************************************
 *
 *	OlQueryMnemonicDisplay
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
OlDefine
OlQueryMnemonicDisplay OLARGLIST((w))
	OLGRA( Widget,	w)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw;

	dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

	return (dsw->display.show_mnemonics);
}

/**************************************************************************
 *
 *	OlOKToGrabServer
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Boolean
OlOKToGrabServer OLARGLIST((w))
	OLGRA( Widget,	w)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw;

	dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

	return (dsw->display.grab_server);
}

/**************************************************************************
 *
 *	OlOKToGrabPointer
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Boolean
OlOKToGrabPointer OLARGLIST((w))
	OLGRA( Widget,	w)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw;

	dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

	return (dsw->display.grab_pointer);
}

/**************************************************************************
 *
 *	OlGetBeep
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
OlDefine
OlGetBeep OLARGLIST((w))
	OLGRA( Widget,	w)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw;

	dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

	return (dsw->display.beep);
}

/**************************************************************************
 *
 *	OlGetBeepVolume
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
int
OlGetBeepVolume OLARGLIST((w))
	OLGRA( Widget,	w)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw;

	dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

	return (dsw->display.beep_volume);
}

/**************************************************************************
 *
 *	OlQueryAcceleratorDisplay
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
OlDefine
OlQueryAcceleratorDisplay OLARGLIST((w))
	OLGRA( Widget,	w)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw;

	dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

	return (dsw->display.show_accelerators);
}

/**************************************************************************
 *
 *	_OlUseShortOLWinAttr
 *
 ****************************procedure*header*****************************/

#ifdef  sun
/*FTNPROTOB*/
Boolean
_OlUseShortOLWinAttr OLARGLIST(( dpy ))
        OLGRA( Display *, dpy)
/*FTNPROTOE*/
{
	DisplayShellWidget	dsw;

        dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(DefaultScreenOfDisplay(dpy));

        return (dsw->display.use_short_OlWinAttr);
}
#endif /* sun */

/**************************************************************************
 *
 *	_OlSelectDoesPreview
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Boolean
_OlSelectDoesPreview OLARGLIST((w))
        OLGRA( Widget,  w)
/*FTNPROTOE*/
{
        DisplayShellWidget      dsw;

        dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

        return (dsw->display.select_does_preview);
}
/**************************************************************************
 *
 *	_OlMouseless
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Boolean
_OlMouseless OLARGLIST((w))
        OLGRA( Widget,  w)
/*FTNPROTOE*/
{
        DisplayShellWidget      dsw;

        dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

        return (dsw->display.mouseless);
}

/**************************************************************************
 *
 *	_OlGetMouseDampingFactor
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Cardinal
_OlGetMouseDampingFactor OLARGLIST((w))
        OLGRA( Widget,  w)
/*FTNPROTOE*/
{
        ScreenShellWidget      ssw;

        ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(XtScreenOfObject(w));

        return (ssw->screen.mouse_damping_factor);
}
/**************************************************************************
 *
 *	_OlGetMultiClickTimeout
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Cardinal
_OlGetMultiClickTimeout OLARGLIST((w))
        OLGRA( Widget,  w)
/*FTNPROTOE*/
{
        DisplayShellWidget      dsw;

        dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

        return (dsw->display.multi_click_timeout);
}
/**************************************************************************
 *
 *	_OlGetMultiObjectCount
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
Cardinal
_OlGetMultiObjectCount OLARGLIST((w))
        OLGRA( Widget,  w)
/*FTNPROTOE*/
{
        DisplayShellWidget      dsw;

        dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(XtScreenOfObject(w));

        return (dsw->display.multi_object_count);
}


/**************************************************************************
 *
 *	_OlGetOlDefaultFont()
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
String
_OlGetOlDefaultFont OLARGLIST((screen))
        OLGRA( Screen *,  screen)
/*FTNPROTOE*/
{
        DisplayShellWidget      dsw;

        dsw = (DisplayShellWidget)_OlGetDisplayShellOfScreen(screen);

        return (dsw->display.ol_default_font);
}

/**************************************************************************
 *
 *	_OlGetScaleMap
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
char *
_OlGetScaleMap OLARGLIST((screen))
        OLGRA( Screen *,  screen)
/*FTNPROTOE*/
{
        ScreenShellWidget      ssw;

        ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(screen);

        return (ssw->screen.scale_map_file);
}

/**************************************************************************
 *
 *      _OlGetScale
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
int
_OlGetScale OLARGLIST((screen))
	OLGRA(Screen *,  screen)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw;

	ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(screen);

	return (ssw->screen.scale);
}

/**************************************************************************
 *
 *	OlGetApplicationValues
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
OlGetApplicationValues OLARGLIST((w, args, num_args))
	OLARG(Widget,	w)
	OLARG(ArgList,	args)
	OLGRA(Cardinal,	num_args)
/*FTNPROTOE*/
{
	Widget			ssw,
				dsw;
	RootShellWidgetClass	rswc;

	if (w == (Widget)NULL) return;

	ssw = _OlGetScreenShellOfScreen(XtScreenOfObject(w));
	dsw = _OlGetDisplayShellOfScreen(XtScreenOfObject(w));

	rswc = (RootShellWidgetClass)(dsw->core.widget_class);
	XtGetSubvalues((XtPointer)dsw,
		       rswc->root_shell.appl_res,
		       rswc->root_shell.num_appl_res,
		       args, num_args);

	rswc = (RootShellWidgetClass)(ssw->core.widget_class);
	XtGetSubvalues((XtPointer)ssw,
		       rswc->root_shell.appl_res,
		       rswc->root_shell.num_appl_res,
		       args, num_args);

}

/**************************************************************************
 *
 *	_OlInitAttributes
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
_OlInitAttributes OLARGLIST(( w ))
	OLGRA(Widget,	w)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw;
	Screen			*screen = XtScreenOfObject(w);

	ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(screen);
        OlgSetStyle3D (XtScreen(ssw), ssw->screen.three_d);
}

/**************************************************************************
 *
 *	OlAddDynamicScreenCB
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
OlAddDynamicScreenCB OLARGLIST((screen, proc, closure))
	OLARG(Screen *,			screen)
	OLARG(OlDynamicScreenCallback,	proc)
	OLGRA(XtPointer,		closure)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw;
	int			i;

	ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(screen);

	if (ssw == (ScreenShellWidget)NULL) return;

	for (i = 0; i < ssw->screen.num_dyn_cbs; i++) {
		if (ssw->screen.dyn_cbs[i].proc == proc &&
		    ssw->screen.dyn_cbs[i].closure == closure)
			return;	/* no duplicates */
	}

	if (VECTORFULL(ssw->screen.num_dyn_cbs, VECTOR_INCR) ||
	    ssw->screen.num_dyn_cbs == 0) {

		ssw->screen.dyn_cbs = (OlDynamicScreenCallbacks)
					XtRealloc((char *)ssw->screen.dyn_cbs,
						  (ssw->screen.num_dyn_cbs +
					           VECTOR_INCR) *
						   sizeof(OlDSCBRec));
	}

	ssw->screen.dyn_cbs[ssw->screen.num_dyn_cbs].proc      = proc;
	ssw->screen.dyn_cbs[ssw->screen.num_dyn_cbs++].closure = closure;
}

/**************************************************************************
 *
 *	OlRemoveDynamicScreenCB
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
OlRemoveDynamicScreenCB OLARGLIST((screen, proc, closure))
	OLARG(Screen *,			screen)
	OLARG(OlDynamicScreenCallback,	proc)
	OLGRA(XtPointer,		closure)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw;
	int			i;

	ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(screen);

	if (ssw == (ScreenShellWidget)NULL ||
	    ssw->screen.num_dyn_cbs == (Cardinal)0)
		return;

	for (i = 0; i < ssw->screen.num_dyn_cbs; i++)
		if (proc    == ssw->screen.dyn_cbs[i].proc &&
		    closure == ssw->screen.dyn_cbs[i].closure) break;

	if (i == ssw->screen.num_dyn_cbs) return; /* not found */

	ssw->screen.num_dyn_cbs--;

	if (i < ssw->screen.num_dyn_cbs) { /* not at end */
		memcpy((char *)(ssw->screen.dyn_cbs + i),
		       (char *)(ssw->screen.dyn_cbs + i + 1),
		       (ssw->screen.num_dyn_cbs - i) * sizeof(OlDSCBRec));
	}

	if (ssw->screen.num_dyn_cbs == 0) {
		XtFree((char *)ssw->screen.dyn_cbs);
		ssw->screen.dyn_cbs = (OlDynamicScreenCallbacks)NULL;
	} else { /* shrink-fit */
		unsigned int num;

		num = (ssw->screen.num_dyn_cbs / VECTOR_INCR) * VECTOR_INCR;

		if (ssw->screen.num_dyn_cbs % VECTOR_INCR)
			num += VECTOR_INCR;

		ssw->screen.dyn_cbs = (OlDynamicScreenCallbacks)
					XtRealloc((char *)ssw->screen.dyn_cbs,
						num * sizeof(OlDSCBRec));
	}
}

/**************************************************************************
 *
 *	OlCallDynamicScreenCBs
 *
 ****************************procedure*header*****************************/

/*FTNPROTOB*/
void
OlCallDynamicScreenCBs OLARGLIST((screen))
	OLGRA(Screen *,	screen)
/*FTNPROTOE*/
{
	ScreenShellWidget	ssw;
	int			i;

	ssw = (ScreenShellWidget)_OlGetScreenShellOfScreen(screen);

	if (ssw == (ScreenShellWidget)NULL) return;

	for (i = 0; i < ssw->screen.num_dyn_cbs; i++)
		(*ssw->screen.dyn_cbs[i].proc)(screen,
					       ssw->screen.dyn_cbs[i].closure);
}
