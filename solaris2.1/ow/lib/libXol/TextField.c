#pragma ident	"@(#)TextField.c	3.21	92/08/18 lib/libXol SMI"	/* textfield:src/TextField.c 1.62	*/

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


#include <Xol/Dynamic.h>
#include <Xol/OpenLookP.h>
#include <Xol/TextDisp.h>
#include <Xol/TextEdit.h>
#include <Xol/TextEditP.h>
#include <Xol/TextFieldP.h>
#include <Xol/TextWrap.h>
#include <Xol/Util.h>
#include <Xol/buffutil.h>
#include <Xol/memutil.h>
#include <Xol/textbuff.h>

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>


#define LeftArrowActive(ctx)  \
   (ctx-> textedit.xOffset != 0)

#define RightArrowActive(ctx) \
   (ctx-> textedit.maxX + ctx-> textedit.xOffset > PAGEWID(ctx))

#define InLeftArrow(width,arrow,x)  \
   (0 <= (int)x && (int)x < (int)arrow)

#define InRightArrow(width,arrow,x) \
   ((int)width - (int)arrow < x && x <= (int)width)

#define TF_HORIZONTAL_SHIFT(ctx, text) (_OlMax((text->charsVisible /3) , 1) * ENSPACE(ctx->primitive.font))

#define SHIFT_AMOUNT(ctx,text) \
   ((text-> selectMode == 6)  || (text->selectMode == 8)  || \
    (text->selectMode == 9)   || (text-> selectMode == 65)|| \
   (text-> selectMode == 85)  || (text-> selectMode == 95)|| \
   text-> charsVisible < 10 ? FONTWID(ctx) : \
					TF_HORIZONTAL_SHIFT(ctx, text))

#define RemoveTimer(timer, w)    \
   if (timer != NULL)            \
      XtRemoveTimeOut(timer);    \
   timer = NULL;                 \
   w-> textedit.shouldBlink = TRUE


					/* static procedures */
static void              GetBitmaps();
static void              MarginCallback();
static void              VerifyKey();
static void              VerifyModify();
static void              VerifyMotion();
static Boolean           ScrollField();
static void              PollMouse();
static void              ButtonDown();
static void              ButtonUp();
static Widget		 EditsRegisterFocus();
static void		 HighlightHandler OL_ARGS((Widget, OlDefine));
static Boolean		 AcceptFocus();

static void              ChangeManaged();
static void              Destroy();
static XtGeometryResult  GeometryManager();
static void              GetValuesHook();
static void              Initialize();
static Boolean           LayoutChildren();
static Boolean           PassIntoHook();
static void              Resize();
static Widget		 RegisterFocus();
static void		 TransparentProc();
static Boolean           SetValues();

static XtIntervalId      Timer;

#define BYTE_OFFSET	XtOffsetOf(TextFieldRec, textField.dyn_flags)
static _OlDynResource dyn_res[] = {
#ifdef COLORED_LIKE_TEXT
{ { XtNbackground, XtCTextBackground, XtRPixel, sizeof(Pixel), 0,
	XtRString, XtDefaultBackground }, BYTE_OFFSET,
	OL_B_TEXTFIELD_BG, NULL },
#endif
{ { XtNforeground, XtCForeground, XtRPixel, sizeof(Pixel), 0,
	XtRString, XtDefaultForeground }, BYTE_OFFSET,
	OL_B_TEXTFIELD_FG, NULL },
{ { XtNfontColor, XtCFontColor, XtRPixel, sizeof(Pixel), 0,
        XtRString, XtDefaultForeground }, BYTE_OFFSET,
        OL_B_TEXTFIELD_FC, NULL },
};
#undef BYTE_OFFSET

/*
 * Define Resource list associated with the Widget Instance
 *
 */

#define OFFSET(field) XtOffsetOf(TextFieldRec, textField.field)

static XtResource resources[] =
 {
  /* XtNcursorVisible is a Private resource. Do not document it */
  {XtNcursorVisible, XtCCursorVisible, XtRBoolean, sizeof(Boolean),
 	OFFSET(cursor_visible), XtRString, "False"},

#ifdef COLORED_LIKE_TEXT
  { XtNbackground, XtCTextBackground, XtRPixel, sizeof(Pixel),
    XtOffsetOf(TextFieldRec, core.background_pixel), XtRString,
    XtDefaultBackground
  },
#endif
  { XtNtextEditWidget, XtCTextEditWidget, XtRWidget, sizeof(Widget),
    OFFSET(textWidget), XtRWidget, NULL
  },
  { XtNstring, XtCString, XtRString, sizeof (String),
     OFFSET(string), XtRString, NULL
  },
  { XtNinitialDelay, XtCInitialDelay, XtRInt, sizeof(int),
    OFFSET(initialDelay), XtRImmediate, (XtPointer)500
  },
  { XtNrepeatRate, XtCRepeatRate, XtRInt, sizeof(int),
     OFFSET(repeatRate), XtRImmediate, (XtPointer)100
  },
  { XtNmaximumSize, XtCMaximumSize, XtRInt, sizeof(int),
     OFFSET(maximumSize), XtRImmediate, 0
  },
  { XtNcharsVisible, XtCCharsVisible, XtRInt, sizeof(int),
     OFFSET(charsVisible), XtRImmediate, 0
  },
  { XtNfont, XtCFont, XtRFontStruct, sizeof(XFontStruct *),
     OFFSET(font), XtRString, XtDefaultFont
  },
  { XtNfontColor, XtCFontColor, XtRPixel, sizeof(Pixel),
     OFFSET(font_color),XtRString, XtDefaultForeground
  },
  { XtNverification, XtCCallback, XtRCallback, sizeof(XtCallbackProc),
     OFFSET(verification), XtRCallback, NULL
  },
  { XtNinsertTab, XtCInsertTab, XtRBoolean, sizeof(Boolean),
     OFFSET(insertTab), XtRImmediate, (XtPointer)FALSE
  },
  { XtNforeground, XtCForeground, XtRPixel, sizeof(Pixel),
    OFFSET(foreground), XtRString, XtDefaultForeground
  },
  /* XtNcursorVisible is a private resource: do not document */
  {XtNeditType, XtCEditType, XtROlEditMode, sizeof(OlEditMode),
 	OFFSET(editMode), XtRString, "textedit"},
  { XtNscale, XtCScale, XtRInt, sizeof(int),
    OFFSET(scale), XtRImmediate, (XtPointer) OL_DEFAULT_POINT_SIZE
  }
 };

#undef OFFSET

/*
 * Define Class Record structure to be initialized at Compile time
 *
 */

TextFieldClassRec /*NEW*/textFieldClassRec = {
  {
/* core_class fields      */
    /* superclass         */    (WidgetClass) &managerClassRec,
    /* class_name         */    "TextField",
    /* widget_size        */    sizeof(TextFieldRec),
    /* class_initialize   */    NULL,
    /* class_part_init    */	NULL,
    /* class_inited       */	FALSE,
    /* initialize         */    (XtInitProc)Initialize,
    /* initialize_hook    */    (XtArgsProc)PassIntoHook,
    /* realize            */    XtInheritRealize,
    /* actions		  */	NULL,
    /* num_actions	  */	0,
    /* resources          */    resources,
    /* num_resources      */    XtNumber(resources),
    /* xrm_class          */    NULLQUARK,
    /* compress_motion	  */	TRUE,
    /* compress_exposure  */	TRUE,
    /* compress_enterlv   */    TRUE,
    /* visible_interest   */    FALSE,
    /* destroy            */    Destroy,
    /* resize             */    Resize,
    /* expose             */    NULL,
    /* set_values         */    SetValues,
    /* set_values_hook    */    (XtArgsFunc)PassIntoHook,
    /* set_values_almost  */    XtInheritSetValuesAlmost,
    /* get_values_hook    */	GetValuesHook,
    /* accept_focus       */    AcceptFocus,
    /* version            */	XtVersion,
    /* callback_private   */	NULL,
    /* tm_table           */	XtInheritTranslations,
    /* query_geometry     */	NULL, 
  },{
/* composite_class fields */
    /* geometry_manager   */    (XtGeometryHandler) GeometryManager,
    /* change_managed     */    (XtWidgetProc) ChangeManaged,
    /* insert_child	  */	XtInheritInsertChild,
    /* delete_child	  */	XtInheritDeleteChild,
    /* extension	  */    NULL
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
    /* highlight_handler  */	HighlightHandler,
    /* reserved		  */	NULL,
    /* reserved		  */	NULL,
    /* traversal_handler  */    NULL,
    /* activate		  */    NULL,
    /* event_procs	  */    NULL,
    /* num_event_procs	  */	0,
    /* register_focus	  */	RegisterFocus,
    /* reserved		  */	NULL,
    /* version		  */	OlVersion,
    /* extension	  */	NULL,
    /* dyn_data		  */	{ dyn_res, XtNumber(dyn_res) },
    /* transparent_proc   */	TransparentProc,
   },{
/* textField class */     
    /* none		*/	NULL
 }	
};
WidgetClass /*NEW*/textFieldWidgetClass = (WidgetClass)&/*NEW*/textFieldClassRec;


/*
 * MarginCallback
 *
 */

static void 
MarginCallback(w, client_data, call_data)
Widget  w;
XtPointer client_data;
XtPointer call_data;
{
	TextFieldWidget tfw              = (TextFieldWidget)client_data;
	TextEditWidget  ctx              = (TextEditWidget)w;
	TextEditPart *  text             = &ctx-> textedit;
	TextFieldPart * tf               = &tfw-> textField;
	Display *       dpy              = XtDisplay(w);
	Window          win              = XtWindow(w);
	GC              gc               = text-> gc;
	Position        baseline         = ctx-> core.height - 1;
	Dimension       width            = ctx-> core.width;
	Dimension       fontwid          = FONTWID(ctx);
	Position        lineLeftX        = PAGE_L_MARGIN(ctx);
	Position        lineRightX       = PAGE_R_MARGIN(ctx);
	XRectangle      l_rect;
	XRectangle      r_rect;
	_OlgDesc	*ul, *ur, *ll, *lr;
	OlgAttrs        *pAttrs = tf->pAttrs;
	_OlgDevice	*pDev = pAttrs->pDev;
	Screen          *scr = XtScreen((Widget)tfw);
	Boolean         sensitive = XtIsSensitive((Widget)tfw);

    	if (!sensitive)
	    if (OlgIs3d(scr)) {
		XSetStipple(DisplayOfScreen(scr), OlgGetBrightGC(pAttrs), 
				pDev->inactiveStipple);
		XSetFillStyle(DisplayOfScreen(scr), OlgGetBrightGC(pAttrs),
				FillStippled);
	   	XSetStipple(DisplayOfScreen(scr), OlgGetBg3GC(pAttrs),
				pDev->inactiveStipple);
		XSetFillStyle(DisplayOfScreen(scr), OlgGetBg3GC(pAttrs),
				FillStippled);
	    }
	    else
	    {
		XSetStipple(DisplayOfScreen(scr), OlgGetFgGC(pAttrs),
				pDev->inactiveStipple);
		XSetFillStyle(DisplayOfScreen(scr), OlgGetFgGC(pAttrs),
				FillStippled);
	    }

/* Select the correct corners */
	if (OlgIs3d(tfw->core.screen)) {
		ul = &pDev->rect3UL;
		ur = &pDev->rect3UR;
		ll = &pDev->rect3LL;
		lr = &pDev->rect3LR;
	}
	else {
		ul = &pDev->rect2UL;
		ur = &pDev->rect2UR;
		ll = &pDev->rect2LL;
		lr = &pDev->rect2LR;
	}

	l_rect.width = tf->arrowWidth;
	l_rect.height = tf->arrowHeight;
	l_rect.y = baseline - tf->arrowHeight;
	l_rect.x = 0;

	r_rect.x = ctx->core.width - (tf->arrowWidth + 1);
	r_rect.width = tf->arrowWidth;
	r_rect.y = baseline - tf->arrowHeight;
	r_rect.height = tf->arrowHeight;

	if (LeftArrowActive(ctx)) {
		tf-> l_on = TRUE;
		lineLeftX = tf->arrowWidth + 1;
		OlgDrawFilledRBox (scr, win, pAttrs,
					l_rect.x, l_rect.y,
					l_rect.width, l_rect.height,
					ul, ur, ll, lr,
         				tf-> polling == POLL_LEFT ? 
							NULL : FB_UP);

		OlgDrawRBox (scr, win, pAttrs,
				l_rect.x, l_rect.y,
				l_rect.width, l_rect.height,
				ul, ur, ll, lr, 
         			tf-> polling == POLL_LEFT ? NULL : RB_UP);

		OlgDrawObject (	scr, win,
				OlgIs3d(tfw->core.screen) ? OlgGetBg3GC(pAttrs) : 
						OlgGetFgGC(pAttrs),
				&pDev->arrowLeft,
				l_rect.x + tf->arrowWidth/2, 
				l_rect.y + tf->arrowHeight/2);

	}
	else if (tf-> l_on == TRUE) {
		tf-> l_on = FALSE;
		XClearArea(	dpy, win, l_rect.x, l_rect.y, 
				l_rect.width, l_rect.height, False);
		_DisplayText(ctx, &l_rect);
		_TurnTextCursorOff(ctx);
	}

	if (RightArrowActive(ctx)) {
		tf-> r_on = TRUE;
		lineRightX = width - tf->arrowWidth - 2;

		OlgDrawFilledRBox (scr, win, pAttrs,
					r_rect.x, r_rect.y,
					r_rect.width, r_rect.height,
					ul, ur, ll, lr,
         				tf-> polling == POLL_RIGHT ? 
							NULL : FB_UP);

		OlgDrawRBox (scr, win, pAttrs,
				r_rect.x, r_rect.y,
				r_rect.width, r_rect.height,
				ul, ur, ll, lr, 
         			tf-> polling == POLL_RIGHT ? NULL : RB_UP);

		OlgDrawObject (scr, win,
				OlgIs3d(tfw->core.screen) ? OlgGetBg3GC(pAttrs) : 
						OlgGetFgGC(pAttrs),
				&pDev->arrowRight,
				r_rect.x + tf->arrowWidth/2, 
				r_rect.y + tf->arrowHeight/2);

	}
	else if (tf-> r_on == TRUE) {
		tf-> r_on = FALSE;
		XClearArea(	dpy, win, r_rect.x, r_rect.y, 
				r_rect.width, r_rect.height, False);
		_DisplayText(ctx, &r_rect);
		_TurnTextCursorOff(ctx);
	}

	if (lineRightX > lineLeftX) {
		width = lineRightX - lineLeftX;
		OlgDrawLine (scr, win, pAttrs,
				lineLeftX, baseline-2,
				width, 1, False);
	}

    /* If we fooled with the GCs, restore them. */
    	if (!sensitive)
	   if (OlgIs3d(scr)) {
	    	XSetFillStyle (DisplayOfScreen (scr), OlgGetBrightGC (pAttrs),
			   FillSolid);
	    	XSetFillStyle (DisplayOfScreen (scr), OlgGetBg3GC (pAttrs),
			   FillSolid);
	   }
	   else {
	    	XSetFillStyle (DisplayOfScreen (scr), OlgGetFgGC (pAttrs),
			   FillSolid);
	   }
} /* end of MarginCallback */

/*
 * VerifyKey
 *
 */

static void 
VerifyKey(w, client_data, call_data)
Widget		 w;
XtPointer        client_data;
XtPointer        call_data;
{
TextEditWidget ctx = (TextEditWidget)w;
TextFieldWidget        tfw        = (TextFieldWidget)client_data;
TextEditPart *         text       = &ctx-> textedit;
TextBuffer *           textBuffer = text-> textBuffer;
OlInputCallDataPointer cd         = (OlInputCallDataPointer)call_data;
OlTextFieldVerify      verify_call_data;

switch(cd-> ol_event)
   {
   case OL_NEXT_FIELD:
   case OL_PREV_FIELD:
   case OL_RETURN:
      verify_call_data.string = GetTextBufferLocation(textBuffer, 0, NULL);
      verify_call_data.reason = 
         cd-> ol_event == OL_RETURN ? OlTextFieldReturn :
         cd-> ol_event == OL_NEXT_FIELD ? OlTextFieldNext :
         OlTextFieldPrevious;
      verify_call_data.ok = True;
      XtCallCallbacks((Widget)tfw, XtNverification, &verify_call_data);
      cd-> consumed = !verify_call_data.ok;
      break;
   default:
      break;
   }

} /* end of VerifyKey */
/*
 * VerifyModify
 *
 */

static void 
VerifyModify(w, client_data, call_data)
Widget		 w;
XtPointer        client_data;
XtPointer        call_data;
{
TextEditWidget ctx = (TextEditWidget)w;
TextFieldWidget             tfw  = (TextFieldWidget)client_data;
TextEditPart *              text = &ctx-> textedit;
OlTextModifyCallDataPointer cd   = (OlTextModifyCallDataPointer)call_data;

if (strchr(cd-> text, '\n') != 0)
   {
   _OlBeepDisplay((Widget)ctx, 1);
   cd-> ok = False;
   }
else
   if (tfw-> textField.maximumSize > 0)
      if (LengthOfTextBufferLine(ctx-> textedit.textBuffer, 0) - 1
          - (cd-> select_end - cd-> select_start)
          + (int)strlen(cd-> text) > tfw-> textField.maximumSize)
         {
         _OlBeepDisplay((Widget)ctx, 1);
         cd-> ok = False;
         }

} /* end of VerifyModify */
/*
 * VerifyMotion
 *
 */

static void 
VerifyMotion(w, client_data, call_data)
Widget		 w;
XtPointer        client_data;
XtPointer        call_data;
{
TextEditWidget ctx = (TextEditWidget)w;
TextFieldWidget             tfw  = (TextFieldWidget)client_data;
TextEditPart *              text = &ctx-> textedit;
OlTextMotionCallDataPointer cd   = (OlTextMotionCallDataPointer)call_data;
Boolean         need_left_arrow  = LeftArrowActive(ctx);
Boolean         need_right_arrow = RightArrowActive(ctx);
Position        delta            = 0;
char *          p;
Position        x;
XRectangle      rect;
Position        leftArrowX;
Position        rightArrowX;

if (need_left_arrow || need_right_arrow)
   {
   leftArrowX = tfw-> textField.arrowWidth;
   rightArrowX = ctx-> core.width - tfw-> textField.arrowWidth;

   p = GetTextBufferLocation(text-> textBuffer, 0, (TextLocation *)NULL);
   x = _StringWidth
      (0, p, 0, cd-> new_cursor - 1, ctx->primitive.font, text-> tabs) + 
      PAGE_L_MARGIN(ctx) + text-> xOffset;


   if (need_left_arrow && x <= leftArrowX)
      {
      delta = MAX(text-> xOffset, -(leftArrowX - x + SHIFT_AMOUNT(ctx,text)));
      }
   else
      if (need_right_arrow && x >= rightArrowX)
         {
         delta = x - rightArrowX + SHIFT_AMOUNT(ctx,text);
         }
   }

if (delta)
   {
   text-> xOffset -= delta;
   text-> cursorPosition = cd-> new_cursor;
   text-> cursorLocation = LocationOfPosition(text-> textBuffer,cd-> new_cursor);
   text-> selectStart   = cd-> select_start;
   text-> selectEnd     = cd-> select_end;
   (void)OlTextEditRedraw(ctx);
   cd-> ok = False;
   }

} /* end of VerifyMotion */
/*
 * ScrollField
 *
 */

static Boolean 
ScrollField(tfw, x, amount)
TextFieldWidget tfw;
Position        x;
int             amount;
{
TextEditWidget ctx              = (TextEditWidget)tfw-> textField.textWidget;
TextEditPart * text             = &ctx-> textedit;
TextFieldPart *tf               = &tfw-> textField;
Display *      dpy              = XtDisplay(ctx);
Window         win              = XtWindow(ctx);
GC             gc               = text-> invgc;
Position       baseline         = ctx-> core.height - 1;
Dimension      width            = ctx-> core.width;
Dimension      arrowWidth       = tf-> arrowWidth;
Dimension      arrowHeight      = tf-> arrowHeight;
Dimension      fontwid          = FONTWID(ctx);
Boolean        retval           = False;
int            delta;
XRectangle     rect;
XtAppContext   ac		= XtWidgetToApplicationContext((Widget)tfw);

rect.x = 0;
rect.y = 0;
rect.width = ctx-> core.width;
rect.height = ctx-> core.height;

if (InLeftArrow(width, arrowWidth, x) && LeftArrowActive(ctx))
   {
   _TurnTextCursorOff(ctx);
   delta = MAX(- ctx->primitive.font-> max_bounds.width, ctx-> textedit.xOffset);
   ctx-> textedit.xOffset -= delta;
   RemoveTimer(Timer, ctx);
   if (LeftArrowActive(ctx))
      {
      tf-> polling = POLL_LEFT;
      ctx-> textedit.shouldBlink = FALSE;
      Timer = XtAppAddTimeOut(ac, amount, PollMouse, tfw);
      }
   else
      XClearArea(dpy, win, 1, baseline - arrowHeight, 
         arrowWidth, arrowHeight, False);
   _DisplayText(ctx, &rect);
   retval = True;
   }
else
   if (InRightArrow(width, arrowWidth, x) && RightArrowActive(ctx))
      {
      _TurnTextCursorOff(ctx);
      delta = MIN(ctx->primitive.font-> max_bounds.width,
         ctx-> textedit.maxX + ctx-> textedit.xOffset - PAGEWID(ctx));
      ctx-> textedit.xOffset -= delta;
      RemoveTimer(Timer, ctx);
      if (RightArrowActive(ctx))
         {
         tf-> polling = POLL_RIGHT;
         ctx-> textedit.shouldBlink = FALSE;
         Timer = XtAppAddTimeOut(ac, amount, PollMouse, tfw);
         }
      else
         XClearArea(dpy, win, 
            width - arrowWidth - fontwid, baseline - arrowHeight,
            arrowWidth + fontwid, arrowHeight, False);
      _DisplayText(ctx, &rect);
      retval = True;
      }

return (retval);

} /* end of ScrollField */
/*
 * PollMouse
 *
 */

static void 
PollMouse(client_data, id)
XtPointer      client_data;
XtIntervalId id;
{
TextFieldWidget tfw = (TextFieldWidget)client_data;
TextEditWidget  ctx = (TextEditWidget)tfw-> textField.textWidget;
TextFieldPart * tf  = &tfw-> textField;

Timer = NULL;
if (tfw-> textField.polling == POLL_RIGHT)
   (void) ScrollField(tfw, (Position)ctx-> core.width, tf-> repeatRate);
else
   (void) ScrollField(tfw, (Position)0, tf-> repeatRate);

} /* end of PollMouse */
/*
 * ButtonDown
 *
 */

static void 
ButtonDown(w, client_data, call_data)
Widget  w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget    ctx   = (TextEditWidget)w;
TextFieldWidget   tfw   = (TextFieldWidget)client_data;
OlInputCallData * cd    = (OlInputCallData *)call_data;
XEvent *          event = cd-> event;

switch (LookupOlInputEvent(w, event, NULL, NULL, NULL))
   {
   case OL_SELECT:
   case OL_ADJUST:
      if (event-> type == ButtonPress)
         cd-> consumed = 
            ScrollField(tfw, event-> xbutton.x, tfw-> textField.initialDelay);
      break;
   default:
      break;
   }

} /* end of ButtonDown */
/*
 * ButtonUp
 *
 */

/* ARGSUSED */
static void 
ButtonUp(w, client_data, event, continue_to_dispatch)
Widget		w;
XtPointer	client_data;
XEvent *	event;
Boolean *	continue_to_dispatch;
{
TextEditWidget  ctx    = (TextEditWidget)w;
TextEditPart *  text   = &ctx-> textedit;
TextFieldWidget tfw    = (TextFieldWidget)client_data;
TextFieldPart * tf     = &tfw-> textField;
Dimension       width  = ctx-> core.width;
Dimension       arrow  = tf-> arrowWidth;
int             left   = text-> cursor_x - text-> CursorP-> xoffset;
int             right  = left + text-> CursorP-> width;

	RemoveTimer(Timer, ctx);
	tf-> polling = POLL_OFF;
	MarginCallback((Widget)ctx, tfw, (XtPointer)NULL);

	if ((LeftArrowActive(ctx)  && InLeftArrow(width, arrow, left)) ||
		(RightArrowActive(ctx) && InRightArrow(width, arrow, right))) {
		_TurnTextCursorOff(ctx);
		ctx-> textedit.shouldBlink = FALSE;
	}

} /* end of ButtonUp */

static Widget
EditsRegisterFocus(w)
Widget w;
{
	return(XtParent(w));
}

static void
HighlightHandler OLARGLIST((w, type))
OLARG(Widget,		w)
OLGRA(OlDefine,		type)
{
	_OlCallHighlightHandler(((TextFieldWidget)w)->textField.textWidget,
		 type);
} /* END OF HighlightHandler */

static Boolean
AcceptFocus(w, timestamp)
Widget w;
Time timestamp;
{
	if(OlCanAcceptFocus(w, timestamp))
	    return(OlCallAcceptFocus(((TextFieldWidget)w)->textField.textWidget,
		 timestamp));
	else
		return(FALSE);
} /* END OF AcceptFocus */

/*
 * Initialize
 *
 */

/* ARGSUSED */
static void 
Initialize(request, new, args, num_args)
TextFieldWidget request;
TextFieldWidget new;
ArgList         args;
Cardinal  *     num_args;
{
	TextFieldWidget tfw	= (TextFieldWidget)new;
	TextFieldPart * tf	= &tfw-> textField;
	ManagerPart *mp	= &tfw-> manager;
	int	marginWidth	= 1;
	int	charsVisible	= tf-> charsVisible;
	Arg	arg[21];
	TextEditWidget	ctx;

	if (tf-> string == NULL)
		tf-> string = "";

	tf-> l_on = tf-> r_on = FALSE;
	tf-> polling = POLL_OFF;

	if (charsVisible == 0)
		charsVisible = (tf-> maximumSize == 0) ? 20 : tf-> maximumSize;

	XtSetArg(arg[0], XtNsource,       tf-> string);
	XtSetArg(arg[1], XtNsourceType,   OL_STRING_SOURCE);
	XtSetArg(arg[2], XtNwrapMode,     OL_WRAP_OFF);
	XtSetArg(arg[3], XtNlinesVisible, 1);
	if (tfw-> core.width > 0)
   		XtSetArg(arg[4], XtNwidth,        tfw-> core.width);
	else
		XtSetArg(arg[4], XtNcharsVisible, charsVisible);
	XtSetArg(arg[5], XtNtopMargin,    1);
	XtSetArg(arg[6], XtNbottomMargin, 3);
	XtSetArg(arg[7], XtNleftMargin,   marginWidth);
	XtSetArg(arg[8], XtNrightMargin,  marginWidth);
	XtSetArg(arg[9], XtNfont,         tf-> font);
	XtSetArg(arg[10], XtNregisterFocusFunc, EditsRegisterFocus);
	XtSetArg(arg[11], XtNinsertTab, tf->insertTab);
	XtSetArg(arg[12], XtNinsertReturn, FALSE);
	XtSetArg(arg[13], XtNbackground, tfw->core.background_pixel);
	XtSetArg(arg[14], XtNinputFocusColor,
                                tfw->manager.input_focus_color);
        XtSetArg(arg[15], XtNfontColor,tf->font_color);
	XtSetArg(arg[16], XtNcursorPosition, strlen(tf->string));
	XtSetArg(arg[17], XtNeditType, tf->editMode);
	XtSetArg(arg[18], XtNcursorVisible, tf->cursor_visible);
	tf-> textWidget = XtCreateManagedWidget   
   			("Textedit", textEditWidgetClass, 
						(Widget)tfw, arg, 19);

	ctx = (TextEditWidget)tf-> textWidget;
	tf-> string = (char *)ctx-> textedit.textBuffer;

	_OlDeleteDescendant((Widget)ctx);	/* delete from traversal list */
						/*  and add myself instead */
	_OlUpdateTraversalWidget((Widget)tfw, mp->reference_name,
				 mp->reference_widget, True);

	XtAddCallback(tf-> textWidget, XtNmargin, MarginCallback, 
					(XtPointer)tfw);
	XtAddCallback(tf-> textWidget, XtNmodifyVerification, 
			VerifyModify, (XtPointer)tfw);
	XtAddCallback(tf-> textWidget, XtNmotionVerification, 
			VerifyMotion, (XtPointer)tfw);
	XtAddCallback(tf-> textWidget, XtNbuttons, ButtonDown, 
						(XtPointer)tfw);
	XtAddCallback(tf-> textWidget, XtNkeys, VerifyKey, 
						(XtPointer)tfw);

	XtAddEventHandler(tf-> textWidget, ButtonReleaseMask, False, 
			ButtonUp, tfw);


	tf->pAttrs = 
		OlgCreateAttrs (	tfw,
					tfw->textField.foreground,
					&(tfw->core.background_pixel),
					False,
#ifndef	sun	/*OWV3*/
					OL_DEFAULT_POINT_SIZE);
#else	sun	/*OWV3*/
					tf->scale);
#endif	sun	/*OWV3*/

	OlgSizeAbbrevMenuB (	XtScreen(tfw),
				tf->pAttrs,
				&(tfw-> textField.arrowWidth),
				&(tfw-> textField.arrowHeight));
		
} /* end of Initialize */
/*
 * GetValuesHook
 *
 */

static void 
GetValuesHook(w, args, num_args)
Widget     w;
ArgList    args;
Cardinal * num_args;
{
TextFieldWidget tfw        = (TextFieldWidget)w;
TextEditWidget  ctx        = (TextEditWidget) tfw-> textField.textWidget;
TextEditPart *  text       = &ctx-> textedit;
TextBuffer *    textBuffer = text-> textBuffer;

register int i;
register int length;
char *       string;
char *       p;

if (*num_args > 0)
   for (i = 0; i < *num_args; i++)
      {
      if (0 == strcmp(args[i].name, XtNstring))
         {
         char ** retarea = (char **)(args[i].value);

         p = GetTextBufferLocation(textBuffer, 0, (TextLocation *)NULL); 
         length = LengthOfTextBufferLine(textBuffer, 0);
         string = MALLOC(length);
         memcpy(string, p, length);
         *retarea = string;
         }
      }

} /* end of GetValuesHook */
/*
 * PassIntoHook
 *
 */

static Boolean 
PassIntoHook(w, args, num_args)
Widget     w;
ArgList    args;
Cardinal * num_args;
{
TextFieldWidget tfw  = (TextFieldWidget)w;
TextEditWidget  ctx  = (TextEditWidget) tfw-> textField.textWidget;
TextEditPart *  text = &ctx-> textedit;
int             argc = 0;
Arg             arg[20];

register int    i;
register int    j;

static char *   pass_into_names[] =
   {
   XtNfontColor,
   XtNfont,
   XtNtraversalOn,
   XtNbackground,
   XtNmodifyVerification,
   XtNmotionVerification,
   XtNpostModifyNotification,
   XtNinputFocusColor,
   XtNfontColor,
   XtNeditType
   };

if (*num_args > 0)
   for (i = 0; i < XtNumber(pass_into_names); i++)
      {
      for (j = 0; j < *num_args; j++)
         if (0 == strcmp(pass_into_names[i], args[j].name))
            {
            arg[argc] = args[j];
            argc++;
            break;
            }
      }

if (argc != 0)
   XtSetValues((Widget)ctx, arg, argc);

return(FALSE);

} /* end of PassIntoHook */

/******************************function*header****************************
 * RegisterFocus - return widget id to register on Shell
 */
static Widget
RegisterFocus(w)
   Widget w;
{
    return (w);		/* return self */
}

static void
TransparentProc OLARGLIST((w, pixel, pixmap))
	OLARG(Widget, w)
	OLARG(Pixel, pixel)
	OLGRA(Pixmap, pixmap)
{
	Arg arg[1];

	if (pixmap != XtUnspecifiedPixmap)
		XtSetArg(arg[0], XtNbackgroundPixmap, ParentRelative);
	else
		XtSetArg(arg[0], XtNbackground, pixel);

	XtSetValues(((TextFieldWidget)w)->textField.textWidget, arg, 1);
}

/*
 * SetValues
 *
 */

/* ARGSUSED */
static Boolean 
SetValues (current, request, new, call_args, num_call_args)
TextFieldWidget current;
TextFieldWidget request;
TextFieldWidget new;
ArgList		call_args;
Cardinal *	num_call_args;
{
Arg arg[11];
TextEditWidget ctx = (TextEditWidget)new-> textField.textWidget;
char * p;
int i = 0;
Boolean newColors = False;
 
p = GetTextBufferLocation(ctx-> textedit.textBuffer, 0, (TextLocation *)NULL);
 
if (((TextBuffer *)new-> textField.string != ctx-> textedit.textBuffer) &&
    (strcmp(p, new-> textField.string) != 0))
   {
   XtSetArg(arg[i], XtNsource,         new-> textField.string); i++;
   XtSetArg(arg[i], XtNsourceType,     OL_STRING_SOURCE); i++;
   XtSetArg(arg[i], XtNcursorPosition, strlen(new->textField.string)); i++;
   XtSetArg(arg[i], XtNselectStart,    0); i++;
   XtSetArg(arg[i], XtNselectEnd,      0); i++;
   }
 
if (new->textField.insertTab != current->textField.insertTab) {
        XtSetArg(arg[i], XtNinsertTab, new->textField.insertTab); i++;
}
 
if (new->core.background_pixel != current->core.background_pixel) {
        XtSetArg(arg[i], XtNbackground, new->core.background_pixel); i++;
        newColors = True;
}
 
if (new->textField.foreground != current->textField.foreground)
        newColors = True;
 
if (newColors)
{
	if (new->textField.pAttrs != (OlgAttrs *)NULL)
		OlgDestroyAttrs((Widget)new, new->textField.pAttrs);

        new->textField.pAttrs = OlgCreateAttrs (        new,
                                        new->textField.foreground,
                                        &(new->core.background_pixel),
                                        False,
#ifndef sun     /*OWV3*/
                                        OL_DEFAULT_POINT_SIZE);
#else   sun     /*OWV3*/
                                        new->textField.scale);
#endif  sun     /*OWV3*/
}
 
/* if XtNinputFocusColor is different */
if(new->manager.input_focus_color
                != current->manager.input_focus_color) {
                XtSetArg(arg[i],XtNinputFocusColor,
                        new->manager.input_focus_color); i++;
                }
 
/* if XtNfontColor is different */
if(new->textField.font_color
                != current->textField.font_color) {
                XtSetArg(arg[i],XtNfontColor,
                        new->textField.font_color); i++;
                }
 
 /* if XtNcursorVisible is different */
 if(new->textField.cursor_visible != current->textField.cursor_visible) {
     /*
      * Set the latest value of cursor_visible resource in textedit
      * widget to keep it in sync
      */
 
     XtSetArg(arg[i],XtNcursorVisible, new->textField.cursor_visible); i++;
 }


if(new->textField.editMode
                  != current->textField.editMode) {
 	XtSetArg(arg[i],XtNeditType,
                          new->textField.editMode); i++;
}

if (i) {
   XtSetValues((Widget)ctx, arg, i);
}
 
new-> textField.string = (char *)ctx-> textedit.textBuffer;
 
        
return (newColors);
 
} /* end of SetValues */
/*
 * Resize 
 *
 */

static void 
Resize(w)
TextFieldWidget w;
{
TextFieldWidget tfw           = (TextFieldWidget)w;
TextEditWidget  ctx           = (TextEditWidget)tfw-> textField.textWidget;
int             bw            = (int)ctx-> core.border_width;
int             bwx2          = bw * 2;

XtResizeWidget((Widget)ctx, tfw->core.width - bwx2, 
			tfw->core.height - bwx2, bw);

/*
(void) LayoutChildren(w);
*/
} /* end of Resize */

/*
 * GeometryManager
 * 
 */

static XtGeometryResult 
GeometryManager(w, request, reply)
Widget             w;
XtWidgetGeometry * request;
XtWidgetGeometry * reply;
{
TextFieldWidget tfw         = (TextFieldWidget) w-> core.parent;

if ((request-> request_mode & CWWidth) == 0)
   request-> width = w-> core.width;
if ((request-> request_mode & CWHeight) == 0)
   request-> height = w-> core.height;
w-> core.width        = request-> width;
w-> core.height       = request-> height;

return (XtGeometryYes);

} /* end of GeometryManager */
/*
 *  LayoutChildren 
 *  
 */

static Boolean 
LayoutChildren (w)
Widget w;
{
TextFieldWidget tfw           = (TextFieldWidget)w;
TextEditWidget  ctx           = (TextEditWidget)tfw-> textField.textWidget;
int             bw            = (int)ctx-> core.border_width;
int             bwx2          = bw * 2;
Dimension       managerWidth  = tfw-> core.width;
Dimension       managerHeight = tfw-> core.height;
Dimension       childWidth    = ctx-> core.width + bwx2;
Dimension       childHeight   = ctx-> core.height + bwx2;
Dimension       replyWidth;
Dimension       replyHeight;
Boolean		retval;

replyWidth = managerWidth  = MAX(managerWidth,  childWidth);
replyHeight = managerHeight = MAX(managerHeight, childHeight);

if ((managerWidth != w-> core.width || managerHeight != w-> core.height))
   {
   switch 
      (XtMakeResizeRequest
       (w, managerWidth, managerHeight, &replyWidth, &replyHeight))
      {
      case XtGeometryYes:
         break;
      case XtGeometryNo:
         /*
          * This picks up the case where parent answers "No" but sets 
          * replyHeight and replyWidth to what I asked for.  Don't ask 
          * why; I don't understand either.
          */
         if ((replyWidth <= w->core.width)&&(replyHeight <= w->core.height))
            {
            XtResizeWidget((Widget)ctx, replyWidth - bwx2, 
				replyHeight - bwx2, bw);
	    retval = True;
            }
         else
            {
	    retval = False;
            }
	 return(retval);
      case XtGeometryAlmost:
         XtMakeResizeRequest(w, replyWidth, replyHeight, NULL, NULL);
         break;
      }
   }

if (replyWidth != managerWidth || replyHeight != managerHeight)
	XtResizeWidget((Widget)ctx, replyWidth - bwx2, 
					replyHeight - bwx2, bw);

return (True);

} /* end of LayoutChildren */
/*
 * ChangeManaged 
 * 
 */

static void 
ChangeManaged(w)
TextFieldWidget w;
{

(void) LayoutChildren ((Widget)w);

} /* end of ChangeManaged */
/*
 * Destroy
 *
 */

static void 
Destroy(tfw)
TextFieldWidget tfw;
{

OlgDestroyAttrs((Widget)tfw, tfw->textField.pAttrs);
XtRemoveAllCallbacks((Widget)tfw, XtNverification);

} /* end of Destroy */
/*
 * OlTextFieldCopyString
 *
 * The \fIOlTextFieldCopyString\fR function is used to copy the string
 * string associated with the TextField widget \fItfw\fR into the user
 * supplied area pointed to by \fIstring\fR.  The function returns the
 * length of this string.
 *
 * See also:
 *
 * OlTextFieldGetString(3)
 *
 * Synopsis:
 *
 * #include <buffutil.h>
 * #include <textbuff.h>
 * #include <TextField.h>
 * ...
 */

extern int 
OlTextFieldCopyString(tfw, string)
TextFieldWidget tfw;
char *          string;
{
TextEditWidget ctx        = (TextEditWidget) tfw-> textField.textWidget;
TextEditPart * text       = &ctx-> textedit;
TextBuffer *   textBuffer = text-> textBuffer;
int            length     = LengthOfTextBufferLine(textBuffer, 0);
char *         p;

p = GetTextBufferLocation(textBuffer, 0, (TextLocation *)NULL);
memcpy(string, p, length);

return (length);

} /* end of OlTextFieldCopyString */
/*
 * OlTextFieldGetString
 *
 * The \fIOlTextFieldGetString\fR function is used to retrieve a \fInew\fR
 * copy of the string associated with the TextField widget \fItfw\fR.
 * The function returns a pointer to the newly allocated string copy.
 * Optionally, if \fIsize\fR is not NULL, the function returns in \fIsize\fR
 * the length of the string.
 *
 * See also:
 *
 * OlTextFieldCopyString(3)
 *
 * Synopsis:
 *
 * #include <buffutil.h>
 * #include <textbuff.h>
 * #include <TextField.h>
 * ...
 */

extern char * 
OlTextFieldGetString(tfw, size)
TextFieldWidget tfw;
int *           size;
{
TextEditWidget ctx        = (TextEditWidget) tfw-> textField.textWidget;
TextEditPart * text       = &ctx-> textedit;
TextBuffer *   textBuffer = text-> textBuffer;
int            length     = LengthOfTextBufferLine(textBuffer, 0);
char *         p;
char *         string     = MALLOC(length);

p = GetTextBufferLocation(text-> textBuffer, 0, (TextLocation *)NULL);
memcpy(string, p, length);

if (size)
   *size = length;

return (string);

} /* end of OlTextFieldGetString */
