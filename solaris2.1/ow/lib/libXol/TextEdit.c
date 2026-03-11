#pragma ident	"@(#)TextEdit.c	3.63	92/09/28 lib/libXol SMI"	/* textedit:TextEdit.c 1.32	*/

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

/*
 * Description:  This file contains the TextEdit widget code.  The
 *               TextEdit widget allows editing/display of string and disk
 *               sources.
 */


#include <Xol/BulletinBP.h>
#include <Xol/Dynamic.h>
#include <Xol/Menu.h>
#include <Xol/OblongButt.h>
#include <Xol/OlCursors.h>
#include <Xol/OlDnDVCX.h>		/* new drag and drop */
#include <Xol/Olg.h>
#include <Xol/OpenLookP.h>
#include <Xol/RootShell.h>
#include <Xol/Scrollbar.h>
#include <Xol/ScrolledWP.h>
#include <Xol/TextDisp.h>
#include <Xol/TextEPos.h>
#include <Xol/TextEdit.h>
#include <Xol/TextEditP.h>
#include <Xol/TextFieldP.h>
#include <Xol/TextUtil.h>
#include <Xol/TextWrap.h>
#include <Xol/Util.h>
#include <Xol/buffutil.h>
#include <Xol/memutil.h>
#include <Xol/textbuff.h>

/*
 * BEWARE: Do *NOT* add any code until after the #undef char.
 * See the comment in OlCursors.c for a description of what we are doing
 * here.
 */
#define char _OlReadOnlyBitmapType
#include <Xol/bitmaps/textdupe_drag.xbm>
#include <Xol/bitmaps/textdupe_drag_mask.xbm>
#include <Xol/bitmaps/textdupe_insert.xbm>
#include <Xol/bitmaps/textdupe_insert_mask.xbm>
#include <Xol/bitmaps/textdupe_nodrop.xbm>
#include <Xol/bitmaps/textdupe_nodrop_mask.xbm>

#include <Xol/bitmaps/textmove_drag.xbm>
#include <Xol/bitmaps/textmove_drag_mask.xbm>
#include <Xol/bitmaps/textmove_insert.xbm>
#include <Xol/bitmaps/textmove_insert_mask.xbm>
#include <Xol/bitmaps/textmove_nodrop.xbm>
#include <Xol/bitmaps/textmove_nodrop_mask.xbm>
#undef char

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <X11/keysym.h>


#define APPL_FG      (1L<<0)
#define APPL_BG      (1L<<1)
#define APPL_FOCUS   (1L<<2)
#define VORDER(x,y)  ((x) ? (x) : (y))

#define HAS_FOCUS(w)	(((TextEditWidget)(w))->primitive.has_focus == TRUE)


static void             Delete();
static Boolean          _AdjustDisplayLocation();
static void             UpdateDisplay();
static TextPosition     ValidatePosition();
static void             ValidatePositions();
static void             ValidateMargins();
static void             ValidateGrowMode();     
static void             GetGCs();
static void             ScrolledWindowInterface();
static void             ResizeScrolledWindow();
static void             SetScrolledWindowScrollbars();
static void             VSBCallback();
static void             HSBCallback();

static void             ClassInitialize();
static void             ClassPartInitialize();
static void             Initialize();
static void             Realize();
static Widget		RegisterFocus OL_ARGS((Widget));
static void             Resize();
static void             Redisplay();
static void             Destroy();
static Boolean          SetValues();

static Boolean		ActivateWidget OL_ARGS((Widget, OlVirtualName,
						XtPointer));
static void             FocusHandler OL_ARGS((Widget, OlDefine));
static void             LoseClipboardOrDnD();
static Boolean          ConvertClipboardOrDnD();
static void             Paste();
static void             Paste2();
static void             Key OL_ARGS((Widget, OlVirtualEvent));
static void             Button OL_ARGS((Widget, OlVirtualEvent));
static void             Select();
static void             Adjust();
static void             PollPan();
static void             PollMouse();
static void             DragText();
static void		TextDropOnWindow();
static Boolean		TextEditResizeRequest(TextEditWidget ctx, int width, int height);

#ifdef NOT_USE
static void             DynamicInitialize();
static XtArgsFunc       DynamicHook();
#endif

#define XVIEW_CLICK_MODE	1

static void             ReceivePasteMessage();
static void             SendPasteMessage();
static void             PopupTextEditMenu();
static void		PopdownTextEditMenuCB();
static void             MenuUndo();
static void             MenuCut();
static void             MenuCopy();
static void             MenuPaste();
static void             MenuDelete();
static void             IgnorePropertyNotify();
static Boolean          TextEditCheckAndInsert();

static int PanX;
static int PanY;
static int click_mode = XVIEW_CLICK_MODE;

static char defaultTextEditTranslations[] = "\
	<FocusIn>:	OlAction()	\n\
	<FocusOut>:	OlAction()	\n\
	<Key>:		OlAction()	\n\
	<BtnDown>:	OlAction()	\n\
	<BtnUp>:	OlAction()	\n\
	<Message>:	message()	\n\
	<Prop>:		property()	\n\
";

static XtActionsRec textEditActionsTable [] = 
   {
      {"message",   ReceivePasteMessage},
      {"property",  IgnorePropertyNotify},
      {NULL, NULL}
   };

static OlEventHandlerRec
event_procs[] = {
	{ KeyPress,	Key	},
	{ ButtonPress,	Button	}
};

#define BYTE_OFFSET	XtOffsetOf(TextEditRec, textedit.dyn_flags)
static _OlDynResource dyn_res[] = {
{ { XtNbackground, XtCTextBackground, XtRPixel, sizeof(Pixel), 0,
	 XtRString, XtDefaultBackground }, BYTE_OFFSET,
	 OL_B_TEXTEDIT_BG, NULL },
{ { XtNfontColor, XtCTextFontColor, XtRPixel, sizeof(Pixel), 0,
	 XtRString, XtDefaultForeground }, BYTE_OFFSET,
	 OL_B_TEXTEDIT_FONTCOLOR, NULL },
};
#undef BYTE_OFFSET

#define OFFSET(field)    XtOffsetOf(TextEditRec, textedit.field)

static XtResource resources[] = 
{
  /* XtNcursorVisible is a Private resource. Do not document it */
  {XtNcursorVisible, XtCCursorVisible, XtRBoolean, sizeof(Boolean),
 	OFFSET(cursor_visible), XtRString, "False"},

  { XtNbackground, XtCTextBackground, XtRPixel, sizeof(Pixel),
    XtOffsetOf(TextEditRec, core.background_pixel), XtRString,
    XtDefaultBackground},

  { XtNtabTable, XtCTabTable, XtRPointer, sizeof(TabTable),
    OFFSET(tabs), XtRPointer, NULL},

  { XtNcharsVisible, XtCCharsVisible, XtRInt, sizeof(int),
    OFFSET(charsVisible), XtRString, "50"},

  { XtNlinesVisible, XtCLinesVisible, XtRInt, sizeof(int),
    OFFSET(linesVisible), XtRString, "16"},

  { XtNfontColor, XtCTextFontColor, XtRPixel, sizeof(Pixel),
    XtOffsetOf(TextEditRec, primitive.font_color), XtRString,
    XtDefaultForeground},

  { XtNdisplayPosition, XtCTextPosition, XtRInt, sizeof (TextPosition), 
    OFFSET(displayPosition), XtRString, "0"},

  { XtNcursorPosition, XtCTextPosition, XtRInt, sizeof(TextPosition), 
    OFFSET(cursorPosition), XtRString, "0"},

  { XtNselectStart, XtCTextPosition, XtRInt, sizeof(TextPosition), 
    OFFSET(selectStart), XtRString, "0"},

  { XtNselectEnd, XtCTextPosition, XtRInt, sizeof(TextPosition), 
    OFFSET(selectEnd), XtRString, "0"},

  { XtNleftMargin, XtCMargin, XtRDimension, sizeof (Dimension), 
    OFFSET(leftMargin), XtRString,   "4"},

  { XtNrightMargin, XtCMargin, XtRDimension, sizeof (Dimension), 
    OFFSET(rightMargin), XtRString,  "4"},

  { XtNtopMargin, XtCMargin, XtRDimension, sizeof (Dimension), 
    OFFSET(topMargin), XtRString,    "4"},

  { XtNbottomMargin, XtCMargin, XtRDimension, sizeof (Dimension), 
    OFFSET(bottomMargin), XtRString, "4"},

  { XtNeditType, XtCEditType, XtROlEditMode, sizeof (OlEditMode),
    OFFSET(editMode), XtRString, "textedit"},

  { XtNwrapMode, XtCWrapMode, XtROlWrapMode, sizeof (OlWrapMode),
    OFFSET(wrapMode), XtRString, "wrapwhitespace"},

  { XtNsourceType, XtCSourceType, XtROlSourceType, sizeof(OlSourceType),
    OFFSET(sourceType), XtRString, "stringsource"},

  { XtNsource, XtCSource, XtRString, sizeof (String), 
    OFFSET(source), XtRString, NULL},

  { XtNbuttons, XtCCallback, XtRCallback, sizeof(XtCallbackProc),
    OFFSET(buttons), XtRCallback, (XtPointer) NULL},

  { XtNkeys, XtCCallback, XtRCallback, sizeof(XtCallbackProc),
    OFFSET(keys), XtRCallback, (XtPointer) NULL},

  { XtNmotionVerification, XtCCallback, XtRCallback, sizeof(XtCallbackProc),
    OFFSET(motionVerification), XtRCallback, (XtPointer) NULL},

  { XtNmodifyVerification, XtCCallback, XtRCallback, sizeof(XtCallbackProc),
    OFFSET(modifyVerification), XtRCallback, (XtPointer) NULL},

  { XtNpostModifyNotification, XtCCallback, XtRCallback, sizeof(XtCallbackProc),
    OFFSET(postModifyNotification), XtRCallback, (XtPointer) NULL},

  { XtNblinkRate, XtCBlinkRate, XtRInt, sizeof (long),  /* NOTE: no XtRLong!!! */
    OFFSET(blinkRate), XtRString, "666"},

  { XtNmargin, XtCCallback, XtRCallback, sizeof(XtCallbackProc),
    OFFSET(margin), XtRCallback, (XtPointer) NULL},

  { XtNregisterFocusFunc, XtCRegisterFocusFunc, XtRFunction, sizeof(OlRegisterFocusFunc),
    OFFSET(register_focus), XtRFunction, (XtPointer) NULL },

  { XtNinsertTab, XtCInsertTab, XtRBoolean, sizeof(Boolean),
    OFFSET(insertTab), XtRImmediate, (XtPointer) TRUE},

  /*
   * XtNinsertReturn is a private resource that is used only by TextField
   * to tell textEdit widget not to consume or beep on a OL_RETURN key.
   */
  { XtNinsertReturn, XtCInsertReturn, XtRBoolean, sizeof(Boolean),
    OFFSET(insertReturn), XtRImmediate, (XtPointer) TRUE},

  { XtNdropSiteID, XtCReadOnly, XtRPointer, sizeof(OlDnDDropSiteID),
    OFFSET(dropsiteid), XtRImmediate, (XtPointer)NULL},

  { XtNgrowMode, XtCGrowMode, XtROlDefine, sizeof(OlDefine),
    OFFSET(growMode), XtRImmediate, (XtPointer)OL_GROW_OFF },
 
        /* resources added for Level 3 I18N */
  {XtNmenuTitle, XtCMenuTitle, XtRString, sizeof(String),
          OFFSET(menuTitle), XtRString, (XtPointer) "Edit" },
 
  {XtNundoLabel, XtCUndoLabel, XtRString, sizeof(String),
          OFFSET(undoLabel), XtRString, (XtPointer) "Undo" },
 
  {XtNcutLabel, XtCCutLabel, XtRString, sizeof(String),
          OFFSET(cutLabel), XtRString, (XtPointer) "Cut" },
 
  {XtNcopyLabel, XtCCopyLabel, XtRString, sizeof(String),
          OFFSET(copyLabel), XtRString, (XtPointer) "Copy" },
 
  {XtNpasteLabel, XtCPasteLabel, XtRString, sizeof(String),
          OFFSET(pasteLabel), XtRString, (XtPointer) "Paste" },
 
  {XtNdeleteLabel, XtCDeleteLabel, XtRString, sizeof(String),
          OFFSET(deleteLabel), XtRString, (XtPointer) "Delete" },
 
  {XtNundoMnemonic, XtCUndoMnemonic, OlRChar, sizeof(char),
          OFFSET(undoMnemonic), OlRChar, (XtPointer) NULL },
 
  {XtNcutMnemonic, XtCCutMnemonic, OlRChar, sizeof(char),
          OFFSET(cutMnemonic), OlRChar, (XtPointer) NULL },
 
  {XtNcopyMnemonic,XtCCopyMnemonic,OlRChar, sizeof(char),
          OFFSET(copyMnemonic), OlRChar, (XtPointer) NULL },
 
  {XtNpasteMnemonic,XtCPasteMnemonic,OlRChar, sizeof(char),
          OFFSET(pasteMnemonic), OlRChar, (XtPointer) NULL },
 
  {XtNdeleteMnemonic, XtCDeleteMnemonic, OlRChar, sizeof(char),
          OFFSET(deleteMnemonic), OlRChar, (XtPointer) NULL },
 

};
#undef OFFSET

TextEditClassRec textEditClassRec = {
        {
        /* superclass          */      (WidgetClass) &primitiveClassRec,
        /* class_name          */      "TextEdit",
        /* widget_size         */      sizeof(TextEditRec),
        /* class_initialize    */      ClassInitialize,
        /* class_part_init     */      ClassPartInitialize,
        /* class_inited        */      FALSE,
        /* initialize          */      Initialize,
        /* initialize_hook     */      NULL,
        /* realize             */      Realize,
        /* actions             */      textEditActionsTable,
        /* num_actions         */      XtNumber(textEditActionsTable),
        /* resources           */      resources,
        /* num_ resource       */      XtNumber(resources),
        /* xrm_class           */      NULLQUARK,
        /* compress_motion     */      TRUE,
        /* compress_exposure   */      TRUE,
        /* compress_enterleave */      TRUE,
        /* visible_interest    */      FALSE,
        /* destroy             */      Destroy,
        /* resize              */      Resize,
        /* expose              */      Redisplay,
        /* set_values          */      SetValues,
        /* set_values_hook     */      NULL,
        /* set_values_almost   */      XtInheritSetValuesAlmost,
        /* get_values_hook     */      NULL,
        /* accept_focus        */      XtInheritAcceptFocus,
        /* version             */      XtVersion,
        /* callback_private    */      NULL,
        /* tm_table            */      defaultTextEditTranslations
        },
        {
        /* primitive class 	*/
        /* reserved       	*/	NULL,
        /* highlight_handler	*/	FocusHandler,
        /* traversal_handler	*/	NULL,
        /* register_focus	*/	RegisterFocus,
        /* activate		*/	ActivateWidget,
        /* event_procs		*/	event_procs,
        /* num_event_procs	*/      XtNumber(event_procs),
        /* version		*/	OlVersion,
        /* extension		*/	NULL,
	/* dyn_data		*/	{ dyn_res, XtNumber(dyn_res) },
	/* transparent_proc	*/	NULL,
        },
        {
        /* TextEdit fields */
        NULL,
        }
};

WidgetClass textEditWidgetClass = (WidgetClass)&textEditClassRec;

/*
 * Delete
 *
 */

static void
Delete(ctx, event, keyarg, unused)
TextEditWidget ctx;
XEvent * event;
OlInputEvent keyarg;
int unused;
{
TextEditPart * text = &ctx-> textedit;
TextBuffer * textBuffer = text-> textBuffer;
TextPosition position;
TextLocation loc;
TextLocation newloc;
TextLocation oldloc;
TextPosition newpos;

if (text-> selectStart < text-> selectEnd)
   TextEditCheckAndInsert(ctx, "", 0);
else
   {
   switch(keyarg)
      {
      case OL_DELCHARFWD:
         position = text-> selectEnd + 1;
         if (position <= LastTextBufferPosition(textBuffer))
            {
            text-> selectEnd = position;
	    TextEditCheckAndInsert(ctx, "", 0);
            }
         break;
      case OL_DELCHARBAK:
         position = text-> selectStart - 1;
         if (position >= 0)
            {
            text-> selectStart = position;
	    TextEditCheckAndInsert(ctx, "", 0);
            }
         break;
      case OL_DELWORDFWD:
         oldloc = LocationOfPosition(textBuffer, text-> selectEnd);
         newloc = EndCurrentTextBufferWord(textBuffer, oldloc);
         if (SameTextLocation(newloc, oldloc))
            {
            newloc = NextTextBufferWord(textBuffer, newloc);
            newloc = EndCurrentTextBufferWord(textBuffer, newloc);
            }
         newpos = PositionOfLocation(textBuffer, newloc);
         if (newpos > text-> selectEnd)
            {
            text-> selectEnd = PositionOfLocation(textBuffer, newloc);
            TextEditCheckAndInsert(ctx, "", 0);
            }
         break;
      case OL_DELWORDBAK:
         oldloc = LocationOfPosition(textBuffer, text-> selectStart);
         newloc = StartCurrentTextBufferWord(textBuffer, oldloc);
         if (SameTextLocation(newloc, oldloc))
            newloc = PreviousTextBufferWord(textBuffer, newloc);
         newpos = PositionOfLocation(textBuffer, newloc);
         if (newpos < text-> selectStart)
            {
            text-> selectStart = PositionOfLocation(textBuffer, newloc);
            TextEditCheckAndInsert(ctx, "", 0);
            }
         break;
      case OL_DELLINEBAK:
         loc = LocationOfPosition(textBuffer, text-> selectStart);
         loc.offset = 0;
         position = PositionOfLocation(textBuffer, loc);
         if (position < text-> selectStart)
            {
            text-> selectStart = position;
            TextEditCheckAndInsert(ctx, "", 0);
            }
         break;
      case OL_DELLINEFWD:
         loc = LocationOfPosition(textBuffer, text-> selectEnd);
         loc.offset = LastCharacterInTextBufferLine(textBuffer, loc.line);
         position = PositionOfLocation(textBuffer, loc);
         if (position > text-> selectEnd)
            {
            text-> selectEnd = position;
            TextEditCheckAndInsert(ctx, "", 0);
            }
         break;
      case OL_DELLINE:
         if (!TextBufferEmpty(textBuffer))
            {
            loc = LocationOfPosition(textBuffer, text-> selectStart);
            loc.offset = 0;
            text-> selectStart = PositionOfLocation(textBuffer, loc);

            loc = LocationOfPosition(textBuffer, text-> selectEnd);
            loc.offset = LastCharacterInTextBufferLine(textBuffer, loc.line);
            text-> selectEnd = PositionOfLocation(textBuffer, loc);

            /*
             * include the newline (if it's there)
             */

            position = text-> selectEnd + 1;
            if (position <= LastTextBufferPosition(textBuffer))
               text-> selectEnd = position;

            TextEditCheckAndInsert(ctx, "", 0);
            }
         break;
      default:
         return;
      }
   }
   
} /* end of Delete */
/*
 * AdjustPosition
 *
 */

static TextPosition
AdjustPosition(current, dlen, ilen, editstart, delend)
TextPosition current;
int dlen;
int ilen;
TextPosition editstart;
TextPosition delend;
{

if (current < editstart)
   ;
else
   {
   if (current >= delend) {
      current -= dlen;
      current += ilen;
   }
   else
      current = editstart;
   }

return (current);

} /* end of AdjustPosition */
/*
 * _AdjustDisplayLocation
 *
 */

static Boolean
_AdjustDisplayLocation(ctx, text, wrapTable, currentDP, page)
TextEditWidget ctx;
TextEditPart * text;
WrapTable *    wrapTable;
TextLocation * currentDP;
int            page;
{
int            diff;
TextLocation   min;
TextLocation   max;
Boolean        retval;

if (text-> lineCount <= text-> linesVisible && 
    currentDP-> line == 0 &&
    currentDP-> offset == 0)
   {
   text-> displayLocation = *currentDP;
   text-> displayPosition = 0;
   retval =  FALSE;
   }
else
   {
   min = _FirstWrapLine(wrapTable);
   max = _LastWrapLine(wrapTable);

   (void) _IncrementWrapLocation(wrapTable, *currentDP, page + 0, max, &diff);

   /*
   if ((diff = diff - page + 1) < 0)
      *currentDP = _IncrementWrapLocation(wrapTable, *currentDP, diff, min, NULL);
   */
   text-> displayLocation = _LocationOfWrapLocation(wrapTable, *currentDP);
   text-> displayPosition = 
      PositionOfLocation(text-> textBuffer, text-> displayLocation);

   retval = (diff < 0);
   }

return (retval);

} /* end of _AdjustDisplayLocation */
/*
 * _CheckForScrollbarStateChange
 *
 */

Boolean
_CheckForScrollbarStateChange(ctx, text)
TextEditWidget ctx;
TextEditPart * text;
{
Boolean      saveUpdateState;
int          vsb_state_change;
int          hsb_state_change;
Boolean      retval;

if (text-> vsb == NULL)
   retval = 0;
else
   {
   vsb_state_change = 
      (text-> need_vsb == 2 && text-> linesVisible >= text-> lineCount) || 
      (text-> need_vsb == 0 && text-> linesVisible <  text-> lineCount);
   hsb_state_change = 
      (text-> need_hsb == 2 && PAGEWID(ctx) >= text-> maxX) ||
      (text-> need_hsb == 0 && PAGEWID(ctx) <  text-> maxX && 
       text-> wrapMode == OL_WRAP_OFF);

   if (retval = (hsb_state_change || vsb_state_change))
      {
      saveUpdateState = text-> updateState;
      text-> updateState = FALSE;

      OlLayoutScrolledWindow(XtParent(XtParent(ctx)), 0);

      text-> updateState = saveUpdateState;
      }
   }

return (retval);

} /* end of _CheckForScrollbarStateChange */

static Boolean
TextEditResizeRequest(TextEditWidget ctx,
		      int            width,
		      int            height)
{
    TextEditPart   *text = &ctx->textedit;
    Boolean         save_updateState = text->updateState;
    Boolean	    resized = (Boolean)False;
	    
    text->updateState = (Boolean) False;
    if (XtGeometryYes == XtMakeResizeRequest((Widget) ctx, width, height, NULL, NULL)) {
	resized = (Boolean)True;
	Resize((Widget)ctx);
    }
    text->updateState = save_updateState;
    return(resized);
}
/*
 * UpdateDisplay
 *
 */

static void
UpdateDisplay(ctx, textBuffer, requestor)
TextEditWidget ctx;
TextBuffer * textBuffer;
int requestor;
{
TextEditPart * text    = &ctx-> textedit;
int            page;
Boolean        moved   = FALSE;

TextPosition editStart;
TextPosition delEnd;
TextPosition position;
TextLocation currentDP;
TextLocation currentIP;
WrapTable *  wrapTable = text-> wrapTable;
int          diff;
int          i;
int          row;
int          xoffset;
int          space_needed;
int          LastValidLine;
int          start;
Boolean      resized = False;   

XRectangle rect;

OlTextMotionCallData     motion_call_data;
OlTextPostModifyCallData post_modify_call_data;
int	    num_lines;
int new_start = wrapTable->cur_start;
int new_end   = wrapTable->cur_end;

if (textBuffer-> insert.hint == 0 &&
    textBuffer-> deleted.hint == 0)
   return; /* nothing to do !!! */

editStart = PositionOfLocation(textBuffer, textBuffer-> deleted.start);

if (textBuffer-> insert.string == NULL || textBuffer-> insert.string[0] == '\0')
   {
   position = editStart;
   /* AKA: position = PositionOfLocation(textBuffer, textBuffer-> deleted.start); */
   }
else
   position = PositionOfLocation(textBuffer, textBuffer-> insert.end);

num_lines = LinesInTextBuffer(text-> textBuffer);
space_needed = num_lines + 1 - text->wrapTable->contents->size;

LastValidLine = textBuffer-> deleted.end.line + 1;

start = textBuffer-> deleted.start.line;

/* }page break{ */
if (space_needed == 0) {
    new_start = new_end = start;
   _UpdateWrapTable(ctx, start, start);
} else
   {
	
   for (i = start; i < LastValidLine; i++)
      FreeBuffer((Buffer *)(text-> wrapTable->contents->p[i]));

   if (space_needed > 0)
      {
      GrowBuffer((Buffer *)(text-> wrapTable->contents), space_needed);
      memmove(&text-> wrapTable->contents->p[LastValidLine + space_needed], 
              &text-> wrapTable->contents->p[LastValidLine], 
              sizeof(text->wrapTable->contents->p[0]) * 
              (text-> wrapTable->contents->size - (LastValidLine + space_needed)));
      text-> wrapTable->contents->used = num_lines;
      new_start = start;
      new_end   = start + space_needed;
      _UpdateWrapTable(ctx, new_start, new_end);
      }
   else
      if (space_needed < 0)
         {
         memmove(&text->wrapTable->contents->p[LastValidLine + space_needed], 
                 &text->wrapTable->contents->p[LastValidLine], 
                 sizeof(text->wrapTable->contents->p[0]) * 
                 (text->wrapTable->contents->size - LastValidLine ));
         GrowBuffer((Buffer *)(text->wrapTable->contents), space_needed);
         text->wrapTable->contents->used = num_lines;
	 new_start = start;
	 new_end   = LastValidLine + space_needed - 1;
	 _UpdateWrapTable(ctx, new_start, new_end);
         }

   }
   {
       int cur_start = wrapTable->cur_start;
       int cur_end   = MIN(wrapTable->cur_end, num_lines-1);

       if (wrapTable->cur_start >= num_lines)
	   cur_start = num_lines - 1;
       if (cur_end < new_start) {
	   if (new_start - cur_end > 1)
	       _UpdateWrapTable(ctx, cur_end+1, new_start-1);
	   new_start = cur_start;
       } else if (new_end < cur_start) {
	   if (cur_start - new_end > 1)
	       _UpdateWrapTable(ctx, new_end+1, cur_start-1);
	   new_end = cur_end;
       } else {
	   new_start = cur_start;
	   new_end   = cur_end;
       }
       wrapTable->cur_start = new_start;
       wrapTable->cur_end   = new_end;
   }

wrapTable = text-> wrapTable;

/* }page break{ */

/* AutoGrow stuff 
 * ToDo - If Resize request fails ,maybe we can note it to avoid future
 * resize requests in that direction . Ref TextPane.c/Text.c 
 */
if (text->growMode != OL_GROW_OFF) {
	Dimension width = ctx->core.width;
	Dimension height = ctx->core.height;

	if (text->growMode != OL_GROW_VERTICAL) {  /* Horizontal or Both */
		Dimension maxWidth;
	        maxWidth = text->leftMargin + text->rightMargin + text->maxX;
	        width = (maxWidth > ctx->core.width) ? 
				maxWidth : ctx->core.width;
	}

	if (text->growMode != OL_GROW_HORIZONTAL) {  /* Vertical or Both */
		Dimension maxHeight;
	        maxHeight = text->lineHeight * text->lineCount +
				PAGE_T_GAP(ctx) + PAGE_B_GAP(ctx);
	        height = (maxHeight > ctx->core.height) ? 
				maxHeight : ctx->core.height;
	}

	if ((width != ctx->core.width) || (height != ctx->core.height))
	    resized = TextEditResizeRequest(ctx, width, height);
}

if (requestor)
   {
   _TurnTextCursorOff(ctx);

   if (text-> displayPosition > editStart)
      {
      moved = TRUE;
      text-> displayPosition = editStart;
      text-> displayLocation = textBuffer-> deleted.start;
      }

   page = LINES_VISIBLE(ctx);
   currentDP = _WrapLocationOfLocation(wrapTable, text-> displayLocation);
   moved |= _AdjustDisplayLocation(ctx, text, wrapTable, &currentDP, page);
   moved |= _CheckForScrollbarStateChange(ctx, text);
   page = LINES_VISIBLE(ctx);

   text-> cursorPosition           = 
   text-> selectStart              =
   text-> selectEnd                = 
   motion_call_data.current_cursor =
   motion_call_data.new_cursor     =
   motion_call_data.select_start   =
   motion_call_data.select_end     = position;
   motion_call_data.ok             = TRUE;

   XtCallCallbacks((Widget)ctx, XtNmotionVerification, &motion_call_data);

   text-> cursorLocation= LocationOfPosition(textBuffer, text-> cursorPosition);
   currentIP = _WrapLocationOfLocation(wrapTable, text-> cursorLocation);

   _CalculateCursorRowAndXOffset(ctx, &row, &xoffset, currentDP, currentIP);

   if (xoffset)
      {
      moved = TRUE;
      text-> xOffset -= xoffset;
      }

   if (row < 0 || page <= row)
      {
      moved = TRUE;
      currentDP = (row >= page) ?
      _IncrementWrapLocation(wrapTable, currentDP, row - (page - 1), 
         _LastDisplayedWrapLine(wrapTable,page), &row):
      _IncrementWrapLocation(wrapTable, currentDP, row, 
         _FirstWrapLine(wrapTable), &row);
      text-> displayLocation = _LocationOfWrapLocation(wrapTable, currentDP);
      text-> displayPosition = 
         PositionOfLocation(text-> textBuffer, text-> displayLocation);
      }
   }
else /* non-requestor */
   {
   /*    
   int Dlen = textBuffer-> deleted.end.offset - textBuffer-> deleted.start.offset;
   int Ilen = textBuffer-> insert.end.offset - textBuffer-> insert.start.offset;

   delEnd   = PositionOfLocation(textBuffer, textBuffer-> deleted.end);
   */
   int Dlen, Ilen;

   delEnd = (int) textBuffer->deleted.end.buffer;
   Dlen = delEnd - (int) textBuffer->deleted.start.buffer;
   Ilen = (int) textBuffer->insert.end.buffer -
				(int) textBuffer->insert.start.buffer;


   /* Adjust the Cursor Position */
   text-> displayPosition = AdjustPosition
      (text-> displayPosition, Dlen, Ilen, editStart, delEnd);
   text-> cursorPosition = AdjustPosition
      (text-> cursorPosition, Dlen, Ilen, editStart, delEnd);
   text-> selectEnd = AdjustPosition
      (text-> selectEnd, Dlen, Ilen, editStart, delEnd);
   text-> selectStart = AdjustPosition
      (text-> selectStart, Dlen, Ilen, editStart, delEnd);

   text-> cursorLocation = 
      LocationOfPosition(textBuffer, text-> cursorPosition);
   text-> displayLocation = 
      LocationOfPosition(textBuffer, text-> displayPosition);

   currentDP = _WrapLocationOfLocation(wrapTable, text-> displayLocation);
   page = LINES_VISIBLE(ctx);
   moved = _AdjustDisplayLocation(ctx, text, wrapTable, &currentDP, page);
   moved = _CheckForScrollbarStateChange(ctx, text);
   }
/* }page break{ */



if (resized)  
   {
   rect.x      = 0;
   rect.y      = 0;
   rect.width  = ctx-> core.width;
   rect.height = ctx-> core.height;
   }
else
if (moved)
   {
   rect.x      = 0;
   rect.y      = 0;
   rect.width  = ctx-> core.width;
   rect.height = ctx-> core.height;
   if (XtIsRealized((Widget)ctx) && text-> updateState)
      XClearArea(XtDisplay(ctx), XtWindow(ctx), 
                 rect.x, rect.y, rect.width, rect.height, False);
   }
else
   {
   rect.x      = 0;
   rect.y      = 0;
   rect.width  = 0;
   rect.height = 0;
   }

_DisplayText(ctx, &rect);
SetScrolledWindowScrollbars(ctx, ctx-> core.width, ctx-> core.height);

if (text-> postModifyNotification != NULL)
   {
   post_modify_call_data.requestor        = requestor;
   post_modify_call_data.new_cursor       = text-> cursorPosition;
   post_modify_call_data.new_select_start = text-> selectStart;
   post_modify_call_data.new_select_end   = text-> selectEnd;
   post_modify_call_data.inserted         = textBuffer-> insert.string;
   post_modify_call_data.deleted          = textBuffer-> deleted.string;
   post_modify_call_data.delete_start     = textBuffer-> deleted.start;
   post_modify_call_data.delete_end       = textBuffer-> deleted.end;
   post_modify_call_data.insert_start     = textBuffer-> insert.start;
   post_modify_call_data.insert_end       = textBuffer-> insert.end;
   post_modify_call_data.cursor_position  = text-> cursorPosition;
   XtCallCallbacks((Widget)ctx, XtNpostModifyNotification, &post_modify_call_data);
   }

} /* end of UpdateDisplay */

extern Boolean
_BGDisplayChange(TextEditWidget ctx)
{
    TextEditPart *     text = &ctx->textedit;
    Boolean	       ret_val = FALSE;
    XRectangle	       rect;

    if (text->vsb != NULL &&
	text->wrapTable &&
	text->wrapTable->build_wrap) {    /* must be in a scrolled window
					   * and the size changed */
	if (text->wrapMode == OL_WRAP_OFF && PAGEWID(ctx) < text->maxX)	{
	    Boolean saveUpdateState = text->updateState;
	    
	    text->wrapTable->build_wrap = FALSE;

	    text->updateState           = FALSE;
	    OlLayoutScrolledWindow((ScrolledWindowWidget)
					(XtParent(XtParent(ctx))), 0);
	    text->updateState = saveUpdateState;
	    
	    rect.x      = rect.y = 0;
	    rect.width  = ctx->core.width;
	    rect.height = ctx->core.height;
	    if (XtIsRealized((Widget) ctx) && text->updateState)
		XClearArea(XtDisplay(ctx), XtWindow(ctx),
			   rect.x, rect.y, rect.width, rect.height, False);
	    
	    _DisplayText(ctx, &rect);
	    SetScrolledWindowScrollbars(ctx, ctx->core.width, ctx->core.height);
	    
	    text->wrapTable->build_wrap = TRUE;
	    ret_val                     = TRUE;
	}
    }
    return(ret_val);
}

/*
 * UndoUpdate
 *
 */

static void
UndoUpdate(ctx)
TextEditWidget ctx;
{
TextEditPart * text = &ctx-> textedit;
TextBuffer * textBuffer = text-> textBuffer;
char * buffer;
int length;

if (textBuffer-> insert.string == NULL && textBuffer-> deleted.string == NULL)
   _OlBeepDisplay((Widget)ctx, 1);
else
   {
   if (textBuffer-> deleted.string != NULL)
      {
      length = strlen(textBuffer-> deleted.string);
      buffer = strcpy(MALLOC(length + 1), textBuffer-> deleted.string);
      }
   else
      {
      length = 0;
      buffer = strcpy(MALLOC(1), "");
      }

   if (_MoveSelection
      (ctx, PositionOfLocation(textBuffer, textBuffer-> insert.start), 0, 0, 0))
      {
      text-> selectEnd = PositionOfLocation(textBuffer, textBuffer-> insert.end);

      TextEditCheckAndInsert(ctx, buffer, length);
      FREE(buffer);
      }
   }

} /* end of UndoUpdate */
/*
 * ValidatePosition
 *
 */

static TextPosition
ValidatePosition(min, pos, last, name)
TextPosition min;
TextPosition pos;
TextPosition last;
char *       name;
{
TextPosition retval;

if (min <= pos && pos <= last)
   retval = pos;
else
   {
   char errmsg[1000];

   retval = min;
   (void) sprintf
      (errmsg, "TextEdit: Invalid %s position %d set to %d!\n", name, pos, min);

   OlWarning(errmsg);
   }

return (retval);
   
} /* end of ValidatePosition */
/*
 * ValidatePositions
 *
 */

static void
ValidatePositions(text)
TextEditPart * text;
{
TextPosition last = LastTextBufferPosition(text-> textBuffer);

text-> displayPosition = 
   ValidatePosition(0, text-> displayPosition, last, "displayPosition");

text-> cursorPosition = 
   ValidatePosition(0, text-> cursorPosition, last, "cursorPosition");

text-> selectStart = 
   ValidatePosition(0, text-> selectStart, last, "selectStart");

text-> selectEnd   = 
   ValidatePosition(0, text-> selectEnd, last, "selectEnd");

if (text-> cursorPosition != text-> selectStart &&
    text-> cursorPosition != text-> selectEnd)
   text-> selectStart = text-> selectEnd = text-> cursorPosition;

text-> displayLocation = 
   LocationOfPosition(text-> textBuffer, text-> displayPosition);

text-> cursorLocation = 
   LocationOfPosition(text-> textBuffer, text-> cursorPosition);

} /* end of ValidatePositions */
/*
 * ValidateMargins
 *
 */

static void
ValidateMargins(ctx, text, fs)
TextEditWidget ctx;
TextEditPart * text;
XFontStruct *  fs;
{
Dimension      min_margin;

if (text-> leftMargin < (min_margin = fs-> max_bounds.width / 2 + 1)) 
   text-> leftMargin = min_margin;
if (text-> rightMargin < min_margin) 
   text-> rightMargin = min_margin;
if (text-> bottomMargin < (min_margin = FONTHT(ctx) / 3 + 1)) 
   text-> bottomMargin = min_margin;

} /* end of ValidateMargins */

static void
ValidateGrowMode(text)
TextEditPart * text;
{
	if (((text->growMode == OL_GROW_HORIZONTAL) ||
	     (text->growMode == OL_GROW_BOTH))   &&
	    (text->wrapMode != OL_WRAP_OFF)) {
    		OlWarning("WrapMode is incompatible with current GrowMode.\n Resetting WrapMode to wrapoff\n");
		text->wrapMode = OL_WRAP_OFF;	
	}
}

/*
 * GetGCs
 * NOTE: ctx and text must refer to the same widget.
 *
 */

static void
GetGCs(ctx, text)
TextEditWidget ctx;
TextEditPart * text;
{
XGCValues   values;

values.graphics_exposures = TRUE;
values.background         = ctx-> core.background_pixel;
values.foreground         = ctx->primitive.font_color;
values.font               = ctx->primitive.font-> fid;
values.stipple            = OlGet50PercentGrey(XtScreen(ctx));
values.ts_x_origin        = 0;
values.ts_y_origin        = 0;
values.fill_style         = XtIsSensitive((Widget)ctx) ? FillSolid :
							 FillStippled;

text-> gc = XtGetGC
   ( (Widget)ctx,
     (unsigned) GCGraphicsExposures | 
                GCForeground | GCBackground | 
                GCFont |
                GCTileStipXOrigin | GCTileStipYOrigin |
                GCStipple | GCFillStyle,
     &values);

values.foreground         = ctx-> core.background_pixel;
values.background         = ctx->primitive.font_color;
values.fill_style         = FillSolid;
text-> invgc = XtGetGC
   ( (Widget)ctx, 
     (unsigned) GCGraphicsExposures | 
                GCForeground | GCBackground | 
                GCFont |
                GCStipple | GCFillStyle,
     &values);

values.graphics_exposures = FALSE;
values.foreground         = ctx->primitive.input_focus_color;
values.background         = ctx-> core.background_pixel;
values.function           = GXxor;
text-> insgc = XtGetGC
   ( (Widget)ctx, 
     (unsigned) GCGraphicsExposures | GCForeground | GCBackground | GCFunction,
     &values);

_CreateTextCursors(ctx);

} /* end of GetGCs */
/*
 * WrapModeConverter
 *
 */

static Boolean
WrapModeConverter(dpy, args, num_args, from, to, converter_data)
Display		*dpy;
XrmValue	*args;
Cardinal	*num_args;
XrmValue	*from;
XrmValue	*to;
XtPointer	*converter_data;
{
static OlWrapMode mode;
OlWrapMode	  *mp;
char * p = from-> addr;

if (0 == strcmp(p, "wrapany") || 0 == strcmp(p, "olwrapany"))
   mode = OL_WRAP_ANY;
else
   if (0 == strcmp(p, "wrapwhitespace") || 0 == strcmp(p, "olwrapwhitespace"))
      mode = OL_WRAP_WHITE_SPACE;
   else
      if (0 == strcmp(p, "wrapoff") || 0 == strcmp(p, "olwrapoff"))
         mode = OL_WRAP_OFF;
      else
         {
         mode = OL_WRAP_OFF;
         }

mp = (OlWrapMode *)(to->addr);
if (mp == (OlWrapMode *)NULL || to->size != sizeof(OlWrapMode)) {
	to-> addr = (caddr_t)&mode;
	to-> size = sizeof(OlWrapMode);
} else
	*mp = mode;

return(True);
} /* end of WrapModeConverter */
/*
 * SourceTypeConverter
 *
 */

static Boolean
SourceTypeConverter(dpy, args, num_args, from, to, converter_data)
Display		*dpy;
XrmValue	*args;
Cardinal	*num_args;
XrmValue	*from;
XrmValue	*to;
XtPointer	*converter_data;
{
static OlSourceType mode;
OlSourceType	    *mp;
char * p = from-> addr;

if (0 == strcmp(p, "stringsource") || 0 == strcmp(p, "olstringsource"))
   mode = OL_STRING_SOURCE;
else
   if (0 == strcmp(p, "disksource") || 0 == strcmp(p, "oldisksource"))
      mode = OL_DISK_SOURCE;
   else
      {
      mode = OL_STRING_SOURCE;
      }

mp = (OlSourceType *)(to->addr);
if (mp == (OlSourceType *)NULL || to->size != sizeof(OlSourceType)) {
	to-> addr = (caddr_t)&mode;
	to-> size = sizeof(OlSourceType);
} else
	*mp = mode;

return (True);
} /* end of SourceTypeConverter */
/*
 * ScrolledWindowInterface
 *
 */

static void
ScrolledWindowInterface(ctx, gg)
TextEditWidget ctx;
OlSWGeometries * gg;
{
TextEditPart * text       = &ctx-> textedit;
Boolean force_vsb         = gg-> force_vsb;
Boolean force_hsb         = gg-> force_hsb;

ResizeScrolledWindow(ctx, XtParent(XtParent(ctx)), gg, 
                     gg-> sw_view_width, gg-> sw_view_height, False);

gg-> bbc_real_width  = text-> wrapMode != OL_WRAP_OFF ? gg-> bbc_width :
                       text-> maxX;
gg-> bbc_real_height = text-> lineHeight * text-> lineCount;

text-> need_vsb      = force_vsb ? 1 : (gg-> force_vsb ? 2 : 0);
text-> need_hsb      = force_hsb ? 1 : (gg-> force_hsb ? 2 : 0);

if (text-> need_vsb || text-> need_hsb)
   SetScrolledWindowScrollbars(ctx, gg-> bbc_width, gg-> bbc_height);

} /* end of ScrolledWindowInterface */
/*
 * ResizeScrolledWindow
 *
 */

static void
ResizeScrolledWindow(ctx, sw, gg, width, height, resize)
TextEditWidget ctx;
ScrolledWindowWidget sw;
OlSWGeometries * gg;
Dimension width;
Dimension height;
int resize;
{
TextEditPart * text        = &ctx-> textedit;
int            vsb_width   = resize ? 0 : gg-> vsb_width;
int            hsb_height  = resize ? 0 : gg-> hsb_height;
Arg            arg[5];
XFontStruct *  fs          = ctx->primitive.font;
TextBuffer *   textBuffer  = text-> textBuffer;
Dimension      save_width  = ctx-> core.width;
Dimension      save_height = ctx-> core.height;
TextLocation   currentDP;

ctx-> core.width = width;
ctx-> core.height = height;

if (text-> wrapTable != NULL)
   text-> displayPosition = 
      PositionOfLocation(text-> textBuffer, text-> displayLocation);

if (gg-> force_vsb && gg-> force_hsb)
   {
   ctx-> core.width = width - vsb_width;
   ctx-> core.height = height - hsb_height;
   _BuildWrapTable(ctx);
   }
else
   if (gg-> force_vsb || PAGE_LINE_HT(ctx) < LinesInTextBuffer(textBuffer))
      {
      gg-> force_vsb = TRUE;
      ctx-> core.width -= vsb_width;
      _BuildWrapTable(ctx);
      if (text-> wrapMode == OL_WRAP_OFF && text-> maxX > PAGEWID(ctx))
         {
         gg-> force_hsb = TRUE;
         ctx-> core.height = height - hsb_height;
         }
      }
   else
      if (gg-> force_hsb)
         {
         ctx-> core.height = height - hsb_height;
         _BuildWrapTable(ctx);
         gg-> force_vsb = text-> lineCount < text-> linesVisible;
         }
      else
         {
         if (text-> wrapMode == OL_WRAP_OFF)
            {
            _BuildWrapTable(ctx);
            if (text-> maxX > PAGEWID(ctx))
               {
               gg-> force_hsb = TRUE;
               ctx-> core.height = height - hsb_height;
               }
            text-> linesVisible = PAGE_LINE_HT(ctx);
            if (text-> linesVisible < text-> lineCount)
               {
               gg-> force_vsb = TRUE;
               ctx-> core.width -= vsb_width;
               }
            }
         else
            {
            _BuildWrapTable(ctx);
            if (text-> linesVisible < text-> lineCount)
               {
               gg-> force_vsb = TRUE;
               ctx-> core.width -= vsb_width;
               _BuildWrapTable(ctx);
               }
            }
         }

text-> linesVisible = PAGE_LINE_HT(ctx);
text->charsVisible = PAGEWID(ctx) / text->charWidth; 
text-> displayLocation = LocationOfPosition(textBuffer, text-> displayPosition);
if (save_width != ctx-> core.width  || 
    save_height != ctx-> core.height)
   text-> xOffset = 0;

currentDP = _WrapLocationOfLocation(text-> wrapTable, text-> displayLocation);
(void) _AdjustDisplayLocation(ctx, text, text-> wrapTable, 
                              &currentDP, text-> linesVisible);

width  = gg-> bbc_width  = ctx-> core.width;
height = gg-> bbc_height = ctx-> core.height;

ctx-> core.width  = save_width;
ctx-> core.height = save_height;

if (resize)
   {
   if (gg-> force_vsb)
      width += gg-> vsb_width;
   if (gg-> force_hsb)
      height += gg-> hsb_height;
   XtSetArg(arg[0], XtNwidth,  2 * gg-> bb_border_width + width);
   XtSetArg(arg[1], XtNheight, 2 * gg-> bb_border_width + height);
   XtSetValues((Widget)sw, arg, 2);
   OlDnDWidgetConfiguredInHier((Widget)sw);
   }

} /* end of ResizeScrolledWindow */
/*
 * SetScrolledWindowScrollbars
 *
 */

static void
SetScrolledWindowScrollbars(ctx, width, height)
TextEditWidget ctx;
Dimension      width;
Dimension      height;
{
TextEditPart * text      = &ctx-> textedit;
TextBuffer *   textBuffer= text->textBuffer;
WrapTable *    wrapTable = text->wrapTable;
Arg arg[10];
int pagewid          = width - PAGE_L_GAP(ctx) - PAGE_R_GAP(ctx);
int proportionLength;
int sliderMax;
int position         = _PositionOfWrapLocation (textBuffer, wrapTable, 
		_WrapLocationOfLocation(wrapTable, text->displayLocation));

if (text-> need_vsb)
   {
       TextLine	line;
       TextLocation	loc =
	   _WrapLocationOfLocation(wrapTable, text->displayLocation);

       sliderMax = PositionOfLine(textBuffer,
			      (line = LastTextBufferLine(textBuffer)));
       if (wrapTable->cur_end < line) {
	   _UpdateWrapTable(ctx, line, line);
	   sliderMax +=
	       wrapTable->contents->p[line]->p[wrapTable->contents->p[line]->used-1];
	   FreeBuffer((Buffer *) wrapTable->contents->p[line]);
       } else
	   sliderMax +=
	       wrapTable->contents->p[line]->p[wrapTable->contents->p[line]->used-1];

       loc = _IncrementWrapLocation(wrapTable, loc, text->linesVisible,
				    _LastWrapLine(wrapTable), NULL);
       proportionLength = _PositionOfWrapLocation(textBuffer, wrapTable, loc)
	   - text->displayPosition + 1;
       sliderMax += proportionLength;
       XtSetArg(arg[0], XtNsliderMax, sliderMax);
       XtSetArg(arg[1], XtNproportionLength, proportionLength);
       XtSetArg(arg[2], XtNsliderValue, position);
       XtSetValues(ctx->textedit.vsb, arg, 3);
       wrapTable->proportion = proportionLength;
   }

if (text-> need_hsb)
   {
   proportionLength = MIN(pagewid, ctx-> textedit.maxX);

   if (text-> xOffset && (text-> maxX + text-> xOffset < proportionLength))
      text-> xOffset = proportionLength - text-> maxX;

   XtSetArg(arg[0], XtNsliderMax,        ctx-> textedit.maxX);
   XtSetArg(arg[1], XtNproportionLength, proportionLength);
   XtSetArg(arg[2], XtNsliderValue,      -ctx-> textedit.xOffset);
   XtSetValues(ctx-> textedit.hsb, arg, 3);
   }

} /* end of SetScrolledWindowScrollbars */
/*
 * VSBCallback
 *
 */

static void
VSBCallback(w, client_data, call_data)
Widget w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget      ctx = (TextEditWidget)client_data;
OlScrollbarVerify * p   = (OlScrollbarVerify *)call_data;
TextPosition        act_del;

if (p->ok) {
    act_del = _ScrollDisplayByTextPosDelta(ctx, p->delta);
    if (act_del != p->delta)
	p->new_location += (act_del - p->delta);
    if (p->new_location < p->slidermin)
	p->new_location = p->slidermin;
    else {
	int	prop_len = ctx->textedit.wrapTable->proportion;
	
	if (p->new_location > p->slidermax-prop_len)
	    p->new_location = p->slidermax-prop_len;
    }
}

} /* end of VSBCallback */
/*
 * HSBCallback
 *
 */

static void
HSBCallback(w, client_data, call_data)
Widget w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget      ctx = (TextEditWidget)client_data;
OlScrollbarVerify * p = (OlScrollbarVerify *)call_data;

if (p-> ok)
   _MoveDisplayLaterally(ctx, &ctx-> textedit, p-> delta, FALSE);

} /* end of HSBCallback */
/*
 * ClassInitialize 
 * 
 * This procedure registers the converters used by TextEdit widget.
 * 
 */

static void
ClassInitialize()
{ 

XtSetTypeConverter(XtRString, XtROlWrapMode, WrapModeConverter, 
               (XtConvertArgList)NULL, (Cardinal)0, XtCacheNone, (XtDestructor)NULL);
XtSetTypeConverter(XtRString, XtROlSourceType, SourceTypeConverter, 
               (XtConvertArgList)NULL, (Cardinal)0, XtCacheNone, (XtDestructor)NULL);
_OlAddOlDefineType ("grow_off", OL_GROW_OFF);
_OlAddOlDefineType ("grow_horizontal", OL_GROW_HORIZONTAL);
_OlAddOlDefineType ("grow_vertical", OL_GROW_VERTICAL);
_OlAddOlDefineType ("grow_both", OL_GROW_BOTH);
_OlAddOlDefineType ("wrapoff", OL_WRAP_OFF);
} /* end of ClassInitialize */

/*
 * ClassPartInitialize
 *
 * This routine allows inheritance of the TextEdit class procedure
*/

static void
ClassPartInitialize(class)
	WidgetClass class;
{
#ifdef SHARELIB
	void **__libXol__XtInherit = _libXol__XtInherit;
#undef _XtInherit
#define _XtInherit		(*__libXol__XtInherit)
#endif

	OlClassSearchTextDB (class);

	return;
}
/*
 *
 * Initialize
 * 
 *
 */

/* ARGSUSED */
static void
Initialize(request, new, args, num_args)
Widget request;
Widget new;
ArgList args;
Cardinal * num_args;
{
TextEditWidget ctx  = (TextEditWidget)new;
TextEditPart * text = &(ctx-> textedit);
XFontStruct *  fs;
Dimension      width;
Dimension      height;
Arg            arg[5];

if (text-> linesVisible <= 0)
   text-> linesVisible = 1;
if (text-> charsVisible <= 0)
   text-> charsVisible = 1;

fs = ctx->primitive.font;

switch(text-> sourceType)
   {
   case OL_DISK_SOURCE:
      text-> textBuffer = 
         ReadFileIntoTextBuffer(text-> source, UpdateDisplay, (caddr_t)ctx);
      if (text-> textBuffer == NULL)
         text-> textBuffer = ReadStringIntoTextBuffer("", UpdateDisplay, 
							(caddr_t)ctx);

      break;
   case OL_TEXT_BUFFER_SOURCE:
      text-> textBuffer = (TextBuffer *)text-> source;
      RegisterTextBufferUpdate(text-> textBuffer, UpdateDisplay, (caddr_t)ctx);
      break;
   case OL_STRING_SOURCE:
   default:
      text-> textBuffer = ReadStringIntoTextBuffer(text-> source, 
						UpdateDisplay, (caddr_t)ctx);
      break;
   }
text-> source = (char *)text-> textBuffer;

ValidateGrowMode(text);         
ValidatePositions(text);
ValidateMargins(ctx, text, fs);

text-> clip_contents= NULL;
text->dnd_contents  = NULL;
text-> shouldBlink  = TRUE;
text-> blink_timer  = (XtIntervalId) NULL;
text-> lineHeight   = FONTHT(ctx) + 0;
text-> charWidth    = ENSPACE(fs);
text-> xOffset      = 0;
text-> maxX         = 0;
text-> vsb          = (Widget)NULL;
text-> hsb          = (Widget)NULL;
text-> need_vsb     = FALSE;
text-> need_hsb     = FALSE;
text-> save_offset  = -1;
text-> selectMode   = 0;
text-> wrapTable    = (WrapTable *)NULL;
text-> mask         = 0;
text-> dynamic      = 0;
text-> CursorIn     = (Pixmap) 0;
text-> CursorOut    = (Pixmap) 0;
text-> cursor_state = OlCursorOff;
text-> updateState  = TRUE;
text-> DT           = (DisplayTable *)NULL;
text-> DTsize       = 0;
text-> anchor       = -1;
text-> prev_width   = text-> prev_height = 0;
text-> hadFocus	    = False;
text-> cursor_visible	= False;
text->wrap_work_proc_id = (XtWorkProcId) NULL;

width  = text-> charWidth * text-> charsVisible + 
         PAGE_L_GAP(ctx) + PAGE_R_GAP(ctx);
height = text-> lineHeight * text-> linesVisible + 
         PAGE_T_GAP(ctx) + PAGE_B_GAP(ctx);

if (ctx-> core.width == 0)
   ctx-> core.width  = MAX(ctx-> core.width, width);
if (ctx-> core.height == 0)
   ctx-> core.height = MAX(ctx-> core.height, height);

if (XtIsSubclass(XtParent(ctx), scrolledWindowWidgetClass))
   {
   ScrolledWindowWidget sw = (ScrolledWindowWidget)XtParent(ctx);
   Dimension vwidth  = sw->scrolled_window.view_width;
   Dimension vheight = sw->scrolled_window.view_height;
   OlSWGeometries geometries;
   geometries = GetOlSWGeometries(sw);

   ctx-> core.border_width = 0;

   XtSetArg(arg[0], XtNcomputeGeometries, ScrolledWindowInterface);
   XtSetArg(arg[1], XtNvAutoScroll, FALSE);
   XtSetArg(arg[2], XtNhAutoScroll, FALSE);
   XtSetValues((Widget)sw, arg, 3);

   XtAddCallback((Widget)sw, XtNvSliderMoved, VSBCallback, (XtPointer)ctx);
   XtAddCallback((Widget)sw, XtNhSliderMoved, HSBCallback, (XtPointer)ctx);

   text-> vsb = (Widget)geometries.vsb;
   text-> hsb = (Widget)geometries.hsb;

   ResizeScrolledWindow(ctx, sw, &geometries, 
                        (vwidth > 0) ? vwidth : ctx-> core.width, 
			(vheight > 0) ? vheight : ctx-> core.height, True);

   XtSetArg(arg[0], XtNgranularity,      1);
   XtSetArg(arg[1], XtNsliderMin,        0);
   XtSetValues(text-> vsb, arg, 2);

   {
       int max_val;

       XtSetArg(arg[0], XtNsliderMax,        &max_val);
       XtGetValues(text-> hsb, arg, 1);

       XtSetArg(arg[0], XtNgranularity,      MIN(max_val, text->charWidth));
       XtSetArg(arg[1], XtNsliderMin,        0);
       XtSetValues(text-> hsb, arg, 2);
   }
   SetScrolledWindowScrollbars(ctx, ctx-> core.width, ctx-> core.height);
   }
else
   {
   if (XtGeometryAlmost == XtMakeResizeRequest((Widget)ctx, 
         ctx-> core.width, ctx-> core.height, 
        &ctx-> core.width, &ctx-> core.height))
      XtMakeResizeRequest ((Widget)ctx, ctx-> core.width, ctx-> core.height, NULL, NULL);
   _BuildWrapTable(ctx);
   }

text-> linesVisible = PAGEHT(ctx) / text-> lineHeight;


	text->dropsiteid = (OlDnDDropSiteID)NULL;
	text->transient = (Atom)NULL;
} /* end of Initialize */
/*
 * Redisplay 
 * 
 * This routine processes all "expose region" XEvents. In general, its 
 * job is to the best job at minimal re-paint of the text, displayed in 
 * the window, that it can.
 * 
 */

static void
Redisplay(w, event, region)
Widget w;
XEvent * event;
Region region;
{
TextEditWidget ctx = (TextEditWidget)w;
TextEditPart * text = &ctx-> textedit;
XRectangle rect;

if (region != (Region)NULL)
   {
   XClipBox(region, &rect);
   }
else
   {
   switch (event-> type)
      {
      case Expose:
         rect.x      = event-> xexpose.x;
         rect.y      = event-> xexpose.y;
         rect.width  = event-> xexpose.width;
         rect.height = event-> xexpose.height;
         break;
      case GraphicsExpose:
         rect.x      = event-> xgraphicsexpose.x;
         rect.y      = event-> xgraphicsexpose.y;
         rect.width  = event-> xgraphicsexpose.width;
         rect.height = event-> xgraphicsexpose.height;
         break;
      case NoExpose:
      default:
         return;
      }
   }

if (text-> cursor_state == OlCursorOn)
   {
   if (region != (Region)NULL)
      XSetRegion(XtDisplay(ctx), text-> insgc, region);
   else
      XSetClipRectangles(XtDisplay(ctx), text->insgc, 0, 0, &rect, 1, Unsorted);

   /* Make sure the window is clear; a blinking curosr can be drawn
	due to some race condition between expose event delivery,
	calling of the timer proc and actual clearing of the window */

   XClearArea(XtDisplay(w),XtWindow(w),rect.x,rect.y,rect.width,
	                                        rect.height, False);
        /* The following call to turn cursor off
		 call actually turns the cursor on
                because the window is clear and a xor gc
                is used in _TurnTextCursorOff */

   _TurnTextCursorOff(ctx);
   text-> cursor_state = OlCursorOn;
   XSetClipMask(XtDisplay(ctx), text->insgc, None);
   }

_DisplayText(ctx, &rect);
   
} /* end of Redisplay */

/*
 * TriggerNotify
 *
 */
static void
AckDel(w, client_data, selection, type, value, length, format)
Widget 		w;
XtPointer client_data;
Atom * selection;
Atom * type;
XtPointer value;
unsigned long * length;
int * format;
{
TextEditWidget ctx  = (TextEditWidget)w;

	if ((Boolean)client_data) {
		OlDnDDragNDropDone((Widget)ctx, *selection, 
				   XtLastTimestampProcessed(
				       XtDisplay((Widget)ctx)),
				   NULL, NULL);
	}
}

typedef	struct _drop_closure {
		TextPosition		position;
		OlDnDTriggerOperation 	operation;
		Boolean			send_done;
} DropClosure, *DropClosurePtr;


static void
TriggerNotify OLARGLIST(( widget, window, x, y, selection, timestamp,
			  drop_site, operation, send_done, forwarded, closure))
	OLARG(Widget,		     widget)
	OLARG(Window,		     window)
	OLARG(Position,		     x)
	OLARG(Position,		     y)
	OLARG(Atom,		     selection)
	OLARG(Time,		     timestamp)
	OLARG(OlDnDDropSiteID,	     drop_site)
	OLARG(OlDnDTriggerOperation, operation)
	OLARG(Boolean,		     send_done)
	OLARG(Boolean,	     	     forwarded)
	OLGRA(XtPointer,	     closure)
{
	DropClosurePtr	drop; 
	Window          dummy;
	int             lx, ly;

	if (!XtIsSensitive(widget)) {
		if (send_done)
		    	OlDnDDragNDropDone(widget, selection,
		    	   XtLastTimestampProcessed(
			   	XtDisplay(widget)),
		    	   NULL, NULL);
		return ;
	}

	if(((TextEditWidget)widget)->textedit.editMode != OL_TEXT_EDIT) {
                _OlBeepDisplay(widget,1);
                if (send_done) 
                        OlDnDDragNDropDone(widget, selection,
                           XtLastTimestampProcessed( 
                                XtDisplay(widget)), 
                           NULL, NULL); 
                return;
        }

	drop = (DropClosurePtr)XtMalloc(sizeof(DropClosure));

	XTranslateCoordinates(XtDisplay(widget),
			      RootWindowOfScreen(XtScreen(widget)),
			      XtWindow(widget), (int)x, (int)y,
			      &lx, &ly, &dummy);
	drop->position 	= _PositionFromXY((TextEditWidget)widget,lx,ly);
	drop->operation = operation;
	drop->send_done = send_done;

        XtGetSelectionValue(widget,selection, XA_STRING, Paste2, 
						(XtPointer)drop,timestamp);

}

/*
 * Realize
 * 
 * This procedure creates the window for the Text widget, and defines 
 * the cursor.
 * 
 */

static void
_unrealize OLARGLIST((w, clientd, calld))
		OLARG(Widget,	w)
		OLARG(XtPointer,	clientd)
		OLGRA(XtPointer,	calld)
{
TextEditWidget ctx = (TextEditWidget)w;

	if (ctx->textedit.dropsiteid != (OlDnDDropSiteID)NULL) {
#if	0
		OlDnDDestroyDropSite(ctx->textedit.dropsiteid);
		/* this is done automatically by the DnD code */
#endif
		ctx->textedit.dropsiteid = (OlDnDDropSiteID)NULL;
	}
}

static void
Realize(ctx, valueMask, attributes )
TextEditWidget         ctx;
Mask *                 valueMask;
XSetWindowAttributes * attributes;
{
/* DynamicInitialize(ctx); */
GetGCs(ctx, &ctx-> textedit);

*valueMask |= CWBitGravity;
*valueMask |= CWBackPixel;
attributes-> bit_gravity = NorthWestGravity;
attributes-> background_pixel = ctx-> core.background_pixel;

XtCreateWindow((Widget)ctx, InputOutput, (Visual *)CopyFromParent,
   *valueMask, attributes);

XDefineCursor(XtDisplay((Widget)ctx),
	      XtWindow((Widget)ctx),
	      OlGetStandardCursor((Widget)ctx));

XGrabButton(XtDisplay(ctx),
   Button1Mask | Button2Mask | Button3Mask | Button4Mask | Button5Mask,
   AnyModifier,
   XtWindow(ctx), False,
   ButtonPressMask | ButtonReleaseMask | ButtonMotionMask,
   GrabModeAsync, GrabModeAsync, None, None);

if (ctx-> textedit.vsb != NULL) /* must be in a scrolled window */
   {
   Arg arg[1];
   XtSetArg(arg[0], XtNbackground, ctx-> core.background_pixel);
   XtSetValues(XtParent(ctx), arg, 1);
   }
else
   _BuildWrapTable(ctx);

	{
		OlDnDSiteRect	rect;

		rect.x = rect.y = 0;
		rect.width = ctx->core.width;
		rect.height = ctx->core.height;

		ctx->textedit.dropsiteid =
		    OlDnDRegisterWidgetDropSite((Widget)ctx,
			XtIsSensitive((Widget)ctx) &&
			    (ctx->textedit.editMode == OL_TEXT_EDIT) ? 
				OlDnDSitePreviewNone :
				OlDnDSitePreviewInsensitive,
				&rect, 1, TriggerNotify, NULL,
				(Boolean)True, NULL);
		XtAddCallback((Widget)ctx, XtNunrealizeCallback, 
			      _unrealize, (XtPointer)NULL);
	}
} /* end of Realize */

/*
 * RegisterFocus
 *
 */
static Widget
RegisterFocus(w)
    Widget	w;
{
    OlRegisterFocusFunc focus_func =
			((TextEditWidget)w)->textedit.register_focus;

    return ( (focus_func == NULL) ? w : (*focus_func)(w));
}

/*
 * Resize
 * 
 */

static void
Resize(w)
Widget          w;
{
TextEditWidget ctx = (TextEditWidget)w;

if (XtIsRealized((Widget)ctx)) 
   {
   _BuildWrapTable(ctx);
   SetScrolledWindowScrollbars(ctx, ctx-> core.width, ctx-> core.height);
   if (ctx-> textedit.updateState)
      {
      XRectangle 	rect;
      OlDnDSiteRect	dsrect;
      rect.x = 0;
      rect.y = 0;
      dsrect.x = dsrect.y = 0;
      dsrect.width = rect.width = ctx-> core.width;
      dsrect.height = rect.height = ctx-> core.height;
      _TurnTextCursorOff(ctx);
      XClearArea(XtDisplay(ctx), XtWindow(ctx), 0, 0, 0, 0, False);
      _DisplayText(ctx, &rect);
      OlDnDUpdateDropSiteGeometry(ctx->textedit.dropsiteid, &dsrect, 1);
      }
   }
} /* end of Resize */
/*
 * SetValues
 * 
 */

/* ARGSUSED */
static Boolean
SetValues(current, request, new, args, num_args)
Widget current;
Widget request;
Widget new;
ArgList args;
Cardinal * num_args;
{
TextEditWidget oldtw   = (TextEditWidget) current;
TextEditWidget newtw   = (TextEditWidget) new;
TextEditPart * oldtext = &(oldtw-> textedit);
TextEditPart * newtext = &(newtw-> textedit);
Boolean realized       = XtIsRealized(current);
Boolean redisplay      = FALSE;
OlCursorState save_cursorState = oldtext-> cursor_state;
Arg            arg[9];

_TurnTextCursorOff(oldtw);

/*
 * Handle resources which affect GCs
 */

if (oldtw-> core.background_pixel != newtw-> core.background_pixel ||
    oldtw->primitive.font_color   != newtw->primitive.font_color   ||
    oldtw->primitive.input_focus_color != newtw->primitive.input_focus_color ||
    oldtw->primitive.font         != newtw->primitive.font ||
    XtIsSensitive(current) != XtIsSensitive(new) ||
    oldtw->textedit.editMode != newtw->textedit.editMode)
   {
   XtReleaseGC(new,newtext->gc);
   XtReleaseGC(new,newtext->invgc);
   XtReleaseGC(new,newtext->insgc);
   GetGCs(newtw, newtext);
   newtext-> lineHeight = FONTHT(newtw) + 0;

   if (((XtIsSensitive(current) != XtIsSensitive(new)) ||
	(oldtw->textedit.editMode != newtw->textedit.editMode)) && realized ) {
      OlDnDSitePreviewHints preview_hints;

      /* At the time this code is called, we have already lost focus,
       * however since we are insensitive we are not going to
       * receive FocusOut events. Therefore, we set these
       * values explicitly.
       */
      if(XtIsSensitive(new) != XtIsSensitive(current)) {
                newtext->hadFocus = FALSE;
                newtw->primitive.has_focus = FALSE;
      }

      OlDnDQueryDropSiteInfo(newtw->textedit.dropsiteid, (Widget *)NULL,
		(Window *)NULL, &preview_hints, (OlDnDSiteRectPtr *)NULL,
		(unsigned int *)NULL, (Boolean *)NULL);
      if (XtIsSensitive(new) && (newtw->textedit.editMode == OL_TEXT_EDIT))
		preview_hints &= ~OlDnDSitePreviewInsensitive;
      else
		preview_hints |= OlDnDSitePreviewInsensitive;
      OlDnDChangeDropSitePreviewHints(newtw->textedit.dropsiteid,
					preview_hints);
   }

   if ((oldtw-> primitive.font != newtw-> primitive.font)
   && (newtext-> hsb != NULL))
      {
       int max_val;

       XtSetArg(arg[0], XtNsliderMax, &max_val);
       XtGetValues(newtext->hsb, arg, 1);

      newtext-> charWidth = ENSPACE(newtw->primitive.font);
      XtSetArg(arg[0], XtNgranularity, MIN(max_val, newtext-> charWidth));
      XtSetValues(newtext->hsb, arg, 1);
      }
   if ((oldtw-> core.background_pixel != newtw-> core.background_pixel) 
   && (newtw-> textedit.vsb != NULL))
      {
      XtSetArg(arg[0], XtNbackground, newtw-> core.background_pixel);
      XtSetValues(XtParent(newtw), arg, 1);
      }
   }

if ((newtext-> sourceType != oldtext-> sourceType) ||
    (newtext-> source     != oldtext-> source)) {
   FreeTextBuffer(newtext-> textBuffer, UpdateDisplay, newtw);
   switch(newtext-> sourceType) {
      case OL_DISK_SOURCE:
         newtext-> textBuffer = 
            ReadFileIntoTextBuffer(newtext-> source, UpdateDisplay, 
								(caddr_t)newtw);
         if (newtext-> textBuffer == NULL)
            newtext-> textBuffer = 
               ReadStringIntoTextBuffer("", UpdateDisplay, (caddr_t)newtw);
         break;
      case OL_TEXT_BUFFER_SOURCE:
         newtext-> textBuffer = (TextBuffer *)newtext-> source;
         RegisterTextBufferUpdate(newtext-> textBuffer, UpdateDisplay, 
							(caddr_t)newtw);
         break;
      case OL_STRING_SOURCE:
      default:
         newtext-> textBuffer = ReadStringIntoTextBuffer
            (newtext-> source, UpdateDisplay, (caddr_t)newtw);
         break;
      }
   newtext-> source = (char *)newtext-> textBuffer;
   newtext-> xOffset = 0;

   newtext-> selectMode = 0;
   redisplay = TRUE;
   }
else {
   if ((oldtext-> leftMargin          != newtext-> leftMargin)          ||
       (oldtext-> topMargin           != newtext-> topMargin)           ||
       (oldtext-> rightMargin         != newtext-> rightMargin)         ||
       (oldtext-> bottomMargin        != newtext-> bottomMargin)        ||
       (oldtext-> wrapMode            != newtext-> wrapMode)            ||
       (oldtw->primitive.font         != newtw->primitive.font)         ||
       (oldtext-> cursorPosition      != newtext-> cursorPosition)      ||
       (oldtext-> displayPosition     != newtext-> displayPosition)     ||
       (oldtext-> selectStart         != newtext-> selectStart)         ||
       (oldtext-> selectEnd           != newtext-> selectEnd)           ||
       (oldtw-> core.background_pixel != newtw-> core.background_pixel) ||
       (XtIsSensitive((Widget)oldtw)  != XtIsSensitive((Widget)newtw))  ||
       (oldtext->growMode             != newtext->growMode) 		||
       (oldtw->primitive.font_color   != newtw->primitive.font_color))
      {
      newtext-> selectMode = 0;
      redisplay = TRUE;

      if (oldtext-> wrapMode     != newtext-> wrapMode) 
         newtext-> xOffset = 0;
      }
   }

if (redisplay)
   {
   Boolean save_updateState = newtext-> updateState;
   TextLocation currentDP;

   newtext-> prev_width = newtext-> prev_height = 0;
   newtext-> cursor_state = OlCursorOff;
   newtext-> updateState = FALSE;

   ValidateGrowMode(newtext);   
   ValidatePositions(newtext);
   ValidateMargins(newtw, newtext, newtw->primitive.font);

   if (newtext-> vsb != NULL)
      OlLayoutScrolledWindow(XtParent(XtParent(newtw)), 0);
   else
      _BuildWrapTable(newtw);

   if ((oldtext->growMode != newtext->growMode) && 
       (newtext->growMode != OL_GROW_OFF)) {
	if (newtext->growMode != OL_GROW_VERTICAL) {
		Dimension maxWidth = newtext->leftMargin + 
				newtext->rightMargin + newtext->maxX;
		if (maxWidth > newtw->core.width ) 
			newtw->core.width = maxWidth;
	}
	if (newtext->growMode != OL_GROW_HORIZONTAL) {
		Dimension maxHeight = newtext->lineHeight * 
				newtext->lineCount + 
				PAGE_T_GAP(newtw) + PAGE_B_GAP(newtw);
		if (maxHeight > newtw->core.height ) 
			newtw->core.height = maxHeight;
	}
   }

   currentDP = _WrapLocationOfLocation(newtext-> wrapTable, 
                                       newtext-> displayLocation);
   (void)_AdjustDisplayLocation(newtw, newtext, newtext-> wrapTable, 
                                &currentDP, LINES_VISIBLE(newtw));
   newtext-> save_offset = -1;
   newtext-> updateState = save_updateState;
   }
else
   {
   newtext-> cursor_state = save_cursorState;
   _TurnTextCursorOff(newtw);
   newtext-> cursor_state = save_cursorState;
   }

    if(newtext->editMode != oldtext->editMode) {

        if(newtext->editMode == OL_TEXT_READ) {
                if(HAS_FOCUS(newtw) &&
                                newtext->cursor_state == OlCursorBlinkOff)
                        _ChangeTextCursor(newtw);
                else
                        if (newtext-> blink_timer != NULL) {
                         XtRemoveTimeOut(newtext-> blink_timer);
                         newtext-> blink_timer = NULL;
                }

        } else if(newtext->editMode == OL_TEXT_EDIT &&
                                        HAS_FOCUS(newtw)) 
                        _TurnCursorBlinkOn(newtw);
     }

 if(oldtext->cursor_visible && !newtext->cursor_visible){
        if(newtext->cursor_state == OlCursorOn)
                _TurnTextCursorOff(newtw);
        else 
                newtext->cursor_state = OlCursorOff;

	if (XtIsSubclass(XtParent(newtw), textFieldWidgetClass)) {
	    TextFieldWidget tf = (TextFieldWidget) XtParent(newtw);

	    tf->textField.cursor_visible = FALSE;
	}
    } else if(!oldtext->cursor_visible && newtext->cursor_visible) {
	_MakeTextCursorVisible(newtw);
	if (XtIsSubclass(XtParent(newtw), textFieldWidgetClass)) {
	    TextFieldWidget tf = (TextFieldWidget) XtParent(newtw);

	    tf->textField.cursor_visible = TRUE;
	}
    }

#ifdef DO_YOUR_OWN_REFRESH
if (realized && 
    redisplay && 
    newtext-> updateState && 
    newtw-> core.width  == oldtw-> core.width && 
    newtw-> core.height == oldtw-> core.height)
   {
   TextEditWidget ctx = newtw;
   XRectangle rect;
   rect.x = 0;
   rect.y = 0;
   rect.width = ctx-> core.width;
   rect.height = ctx-> core.height;
   _TurnTextCursorOff(ctx);
   XClearArea(XtDisplay(ctx), XtWindow(ctx), 0, 0, 0, 0, False);
   _DisplayText(ctx, &rect);
   }
#else
return ( realized && redisplay && newtext-> updateState && 
         newtw-> core.width  == oldtw-> core.width && 
         newtw-> core.height == oldtw-> core.height);
#endif

} /* end of SetValues */
/*
 * Destroy
 * 
 */

static void
Destroy(ctx)
TextEditWidget ctx;
{
Display * dpy = XtDisplay(ctx);
Window    win = XtWindow(ctx);
int       i;
WrapContents *  wrapcon = ctx->textedit.wrapTable->contents;

FreeTextBuffer(ctx-> textedit.textBuffer, UpdateDisplay, ctx);

for (i = 0; i <= wrapcon->used; i++)
   FreeBuffer((Buffer *)(wrapcon->p[i]));
FREE(wrapcon->p);
if (wrapcon != (WrapContents *)NULL)
    XtFree((char *)wrapcon);
if (ctx-> textedit.wrapTable)
   FREE(ctx-> textedit.wrapTable);

for (i = 0; i < ctx-> textedit.DTsize; i++)
   if (ctx-> textedit.DT[i].p)
      FREE(ctx-> textedit.DT[i].p);
if (ctx-> textedit.DT)
   FREE(ctx-> textedit.DT);

if (ctx-> textedit.blink_timer != NULL)
   XtRemoveTimeOut(ctx-> textedit.blink_timer);


XtRemoveAllCallbacks((Widget)ctx, XtNmotionVerification);
XtRemoveAllCallbacks((Widget)ctx, XtNmodifyVerification);
XtRemoveAllCallbacks((Widget)ctx, XtNpostModifyNotification);
XtRemoveAllCallbacks((Widget)ctx, XtNmargin);
XtRemoveAllCallbacks((Widget)ctx, XtNkeys);
XtRemoveAllCallbacks((Widget)ctx, XtNbuttons);

/*
 *  If we own the CLIPBOARD contents, give up ownership and free the contents.
 */

if (win != (Window)NULL && XGetSelectionOwner(dpy, XA_CLIPBOARD(dpy)) == win)  
   {
   XSetSelectionOwner(dpy, XA_CLIPBOARD(dpy), 
                      None, XtLastTimestampProcessed(dpy));  
   if (ctx-> textedit.clip_contents)
	   FREE(ctx-> textedit.clip_contents);
   }

if (ctx->textedit.transient != (Atom)NULL && 
    XGetSelectionOwner(dpy, ctx->textedit.transient) == win) {
	   OlDnDDisownSelection((Widget)ctx, ctx->textedit.transient,
				CurrentTime);
	   if(ctx-> textedit.dnd_contents != NULL)
	   	FREE(ctx-> textedit.dnd_contents);
   }

if (ctx->textedit.transient != (Atom)NULL) {
	   OlDnDFreeTransientAtom((Widget)ctx, ctx->textedit.transient);
	ctx->textedit.transient = (Atom)NULL;
}
} /* end of Destroy */

/*
 * FocusHandler
 */
static void
FocusHandler OLARGLIST((w, highlight_type))
	OLARG( Widget,		w)
	OLGRA( OlDefine,	highlight_type)
{
TextEditWidget ctx = (TextEditWidget)w;

switch((int)highlight_type)
   {
   case OL_IN:
      if (HAS_FOCUS(ctx) && (ctx->textedit.hadFocus == False)) {
	if(!ctx->textedit.cursor_visible) {
	    _MakeTextCursorVisible(ctx);
	    if (XtIsSubclass(XtParent(ctx), textFieldWidgetClass)) {
		TextFieldWidget tf = (TextFieldWidget) XtParent(ctx);

		tf->textField.cursor_visible = TRUE;
	    }
        } else if(ctx->textedit.editMode == OL_TEXT_EDIT)
        	_ChangeTextCursor(ctx);
	 ctx->textedit.hadFocus = True;
      }
      break;
   case OL_OUT:
      if (!HAS_FOCUS(ctx) && (ctx->textedit.hadFocus == True)) {
	if(ctx->textedit.editMode == OL_TEXT_EDIT)
         _ChangeTextCursor(ctx);
	 ctx->textedit.hadFocus = False;
      }	
      break;
   default:
      OlWarning("TextEdit: Undefined highlight_type!");
   }

} /* end of FocusHandler */
/*
 * ConvertClipboardOrDnD
 *
 */

static Boolean
ConvertClipboardOrDnD (w, selection, target, type_return, value_return, length_return, format_return)
Widget  	w;
Atom *          selection;
Atom *          target;
Atom *          type_return;
XtPointer *       value_return;
unsigned long * length_return;
int *           format_return;
{
TextEditWidget ctx = (TextEditWidget)w;
Atom * atoms = NULL;
int    i;
char * str = NULL;
char * buffer;
Boolean retval = False;
char *clip_cont = ctx->textedit.clip_contents;
char *dnd_cont = ctx->textedit.dnd_contents;

if (*selection == XA_CLIPBOARD(XtDisplay(ctx)) ||
    *selection == ctx->textedit.transient)
   {
   if (*target == OlInternAtom(XtDisplay(ctx), TARGETS_NAME))
      {
      *format_return = (int)(8*sizeof(Atom));
      *length_return = (unsigned long)4;
      atoms=(Atom *)MALLOC((unsigned)((*length_return)*(sizeof(Atom))));
      atoms[0] = OlInternAtom(XtDisplay(ctx), TARGETS_NAME);
      atoms[1] = XA_STRING;
      atoms[2] = OlInternAtom(XtDisplay(ctx), DELETE_NAME);
      atoms[3] = OlInternAtom (XtDisplay(ctx), LENGTH_NAME);
      *value_return = (XtPointer)atoms;
      *type_return = XA_ATOM;
      retval = True;
      }
   else if (*target == XA_STRING)
      {
       str = (*selection == ctx->textedit.transient ?
                                        dnd_cont : clip_cont);
      i = strlen(str);

      buffer = MALLOC(1 + i);
      memcpy(buffer, str, i);
      buffer[i] = '\0';

      *format_return = 8;
      *length_return = i + 1;         /* include null byte */
      *value_return = (XtPointer)buffer;
      *type_return = XA_STRING;

      retval = True;
      }
   else if (*target == OlInternAtom(XtDisplay(ctx), DELETE_NAME))
      {
      /* delete the selection */
      if (ctx->textedit.editMode == OL_TEXT_EDIT)
	 TextEditCheckAndInsert(ctx, "", 0);
      *format_return = 8;
      *length_return = NULL;
      *value_return = NULL;
      *type_return = OlInternAtom(XtDisplay(ctx), DELETE_NAME);
      retval = True;
      }
#ifdef sun	/* JMK */
   else if (*target == OlInternAtom (XtDisplay(ctx), LENGTH_NAME)) {
	int *intbuffer;

	 str = (*selection == ctx->textedit.transient ?
                                        dnd_cont : clip_cont);
	intbuffer = (int *) XtMalloc(sizeof(int));
	*intbuffer = (int) (strlen (str));
	*value_return = (XtPointer)intbuffer;
	*length_return = 1;
	*format_return = sizeof(int) * 8;
	*type_return = (Atom) *target;
	retval = True;
      }
#endif
   else {
#ifdef	sun
	   char        *atom;
	   static char prefix[] = "_SUN_SELN";
  
	   atom = XGetAtomName(XtDisplay(ctx), *target);

	   if (strncmp(prefix, atom, strlen(prefix)) != 0)
#endif
	      OlWarning("TextEdit: Can't convert");
	   retval = False;
#ifdef	sun
	   XFree(atom);
#endif
   } /* else */
   }

return (retval);

} /* end of ConvertClipboardOrDnD */
/*
 * LoseClipboardOrDnD
 *
 */

static void
LoseClipboardOrDnD(w, atom)
Widget  w;
Atom *          atom;
{
TextEditWidget ctx = (TextEditWidget)w;

	if (ctx->textedit.transient != (Atom) NULL &&
        	ctx->textedit.transient == *atom) {
        	if(ctx->textedit.dnd_contents != NULL) {
                	FREE(ctx->textedit.dnd_contents);
                	ctx->textedit.dnd_contents = NULL;
        	}
        	OlDnDFreeTransientAtom((Widget) ctx, ctx->textedit.transient);
        	ctx->textedit.transient = (Atom) NULL;
    	} else      if (ctx->textedit.clip_contents != NULL) {
                        FREE(ctx->textedit.clip_contents);
                        ctx->textedit.clip_contents = NULL;
                }

} /* LoseClipboardOrDnD */
/*
 * Paste
 *
 */

static void
Paste(ctx, event, params, num_params)
TextEditWidget ctx;
XEvent *       event;
String *       params;
Cardinal *     num_params;
{
Display * dpy = XtDisplay(ctx);

	XtGetSelectionValue((Widget)ctx, XA_CLIPBOARD(dpy), 
                    XA_STRING, Paste2, NULL, 
			_XtLastTimestampProcessed((Widget)ctx));

} /* end of Paste */


/*
 * Paste2
 *
 */

static void
Paste2(w, client_data, selection, type, value, length, format)
Widget w;
XtPointer client_data;
Atom * selection;
Atom * type;
XtPointer value;
unsigned long * length;
int * format;
{
TextEditWidget ctx = (TextEditWidget)w;

	DropClosurePtr	drop = (DropClosurePtr)client_data;

	if ((*length) != 0) {
		TextEditPart *       text       = &ctx-> textedit;
		TextBuffer *         textBuffer = text-> textBuffer;
		TextLocation         startloc;
		TextLocation         endloc;
		OlTextModifyCallData call_data;
		Boolean              retval     = FALSE;

		if (((char *)value)[*length - 1] != '\0') {
			value = (XtPointer)XtRealloc((char *)value, 
						     ++(*length));
			((char *)value)[*length - 1] = '\0';
		}

		call_data.ok = TRUE;
		call_data.current_cursor   = text-> cursorPosition;
		call_data.new_cursor       =
		call_data.new_select_start =
		call_data.select_start     = text-> selectStart;

		if (drop != (DropClosurePtr)NULL) {
			call_data.new_select_end   = 
			call_data.select_end       = text-> selectEnd;
		} else {
			call_data.new_cursor       =
			call_data.new_select_start =
			call_data.new_select_end   = text-> cursorPosition +
							 (int)*length - 
							(text-> selectEnd - 
							 text-> selectStart);
		}

		call_data.text             = (char *)value;
		call_data.text_length      = *length;

   
		XtCallCallbacks((Widget)ctx, XtNmodifyVerification, &call_data);

		if (call_data.ok == TRUE) {
			if (drop != (DropClosurePtr)NULL) {
				startloc = endloc = LocationOfPosition(
							textBuffer,
							drop->position);
			} else {
			      startloc = LocationOfPosition(textBuffer,
							text-> selectStart);
			      endloc   = LocationOfPosition(textBuffer,
							text-> selectEnd);
			}

			ReplaceBlockInTextBuffer (textBuffer, &startloc,
						  &endloc, (char *)value,
						  UpdateDisplay, 
						  (caddr_t)ctx);
		}

		FREE(value);
	
		/* NOW that we got the data, if it was a DRAG_MOVE, request the
		 * selection to be deleted.
		 */
                if ((drop != (DropClosurePtr)NULL) &&
                                (drop->operation == OlDnDTriggerMoveOp)) {
                        XtGetSelectionValue((Widget)ctx, *selection,
                                        OlInternAtom(XtDisplay((Widget)ctx),
                                                DELETE_NAME),
                                        AckDel,
                                        (XtPointer)drop->send_done ,
                                        _XtLastTimestampProcessed((Widget)ctx));
 
                }
	}
	/* AckDel() calls OlDnDDragNDropDone(), so if we call XtGetSelectionValue()
	 * above on DELETE_NAME, we do NOT want to call the done proc again here.
	 */
	if (drop != (DropClosurePtr)NULL && drop->send_done &&
                !(((*length) != 0) && (drop->operation == OlDnDTriggerMoveOp))) {
		OlDnDDragNDropDone((Widget)ctx, *selection, 
			   XtLastTimestampProcessed(XtDisplay((Widget)ctx)),
				   NULL, NULL);
	}
} /* end of Paste2 */

static Boolean
ActivateWidget OLARGLIST((w, type, call_data))
	OLARG( Widget,		w)
	OLARG( OlVirtualName,	type)
	OLGRA( XtPointer,	call_data)
{
	Boolean consumed = False;

	switch (type)
	{
		case OL_COPY:
			consumed = True;
			(void) OlTextEditCopySelection((TextEditWidget)w, 
								False);
			break;
		case OL_CUT:
			consumed = True;
			if(((TextEditWidget)w)->textedit.editMode == 
								OL_TEXT_EDIT)
				(void)OlTextEditCopySelection(
						(TextEditWidget)w, True);
			else
				_OlBeepDisplay((Widget)w,1);
			break;
		default:
			break;
	}
	return (consumed);
} /* end of ActivateWidget */
/* 
 * Key
 *
 * The \fIKey\fR procedure is called whenever a key press event occurs
 * within the TextEdit window.  The procedure is called indirectly by
 * OlAction().
 * Even though the XtNconsumedCallback callback was called by OlAction,
 * This procedure calls the keys callback list to maintain compatibility
 * with older releases to see if the application used this mechanism
 * to intercept the event.  If it has, the event is consumed to prevent
 * the generic routine from handling it.
 * If no callbacks exist or if they all indicate disinterest in the
 * event then the internal procedure to handle interesting key press
 * activity associated with the event is called.
 *
 */

static void
Key(w, ve)
Widget w;
OlVirtualEvent ve;
{
XEvent *	event = ve->xevent;
TextEditWidget ctx  = (TextEditWidget) w;
KeySym keysym;
char * buffer = NULL;
int length;
OlInputCallData cd;
TextPosition position;

cd.consumed = False;
cd.event    = event;
cd.keysym   = &keysym;
cd.buffer   = buffer;
cd.length   = &length;
cd.ol_event = LookupOlInputEvent(w, event, cd.keysym, &cd.buffer, cd.length);

	/*
	 * Remap an unmodified tab key (iff mapped to OL_NEXTFIELD) to
	 * OL_UNKNOWN_KEY_INPUT, thus recognized as an insertable char.
	 */
   if ((ctx->textedit.insertTab == TRUE) &&
       (cd.ol_event == OL_NEXTFIELD) &&
       !(event->xkey.state & ~ve->dont_care) &&
	(*cd.length == 1) && (*cd.buffer == '\011')) {
	cd.ol_event = OL_UNKNOWN_KEY_INPUT;
   }

if (XtHasCallbacks(w, XtNkeys) == XtCallbackHasSome)
   XtCallCallbacks(w, XtNkeys, &cd);

if (cd.consumed == False) {
   cd.consumed = True;

   switch(cd.ol_event)
      {
      case OL_UNKNOWN_KEY_INPUT:
	 if (IsModifierKey(keysym)) 
		break;
	 /*  Keys like F1..., L1... etc have length == 0. But these could be
	  *  valid accelerators. So we check for this condition too below -
	  */
	 if (*cd.length == 0) {
		if ((_OlFetchMnemonicOwner(w, (XtPointer *)NULL, ve) ||
	          _OlFetchAcceleratorOwner(w, (XtPointer *)NULL, ve))) {
			/* don't consume the event */
			cd.consumed = False;
		}
		break;
	 }

	 if (!(event->xkey.state & ~(ShiftMask | LockMask))) {
		TextEditCheckAndInsert(w, cd.buffer, *cd.length);
	 }
	 else if ((_OlFetchMnemonicOwner(w, (XtPointer *)NULL, ve) ||
		  _OlFetchAcceleratorOwner(w, (XtPointer *)NULL, ve))) {
					/* don't consume the event	*/
		cd.consumed = False;
	 }
	 else
		TextEditCheckAndInsert(w, cd.buffer, *cd.length);
         break;
      case OL_UNDO:
         UndoUpdate((TextEditWidget)w);
         break;
      case OL_PASTE:
	 {
	 Cardinal num_params = 0;
	 if(ctx->textedit.editMode == OL_TEXT_EDIT)
         	Paste((TextEditWidget)w, event, (String *)NULL, &num_params);
	 else
		_OlBeepDisplay(w,1);
	 }
         break;
#ifndef sun	/* Sun's model has no FlipEnds */
      case OL_SELFLIPENDS:
         if (ctx-> textedit.selectStart != ctx-> textedit.selectEnd)
            {
            if (ctx-> textedit.cursorPosition == ctx-> textedit.selectStart)
               _MoveSelection(ctx, ctx-> textedit.selectEnd, 
                  ctx-> textedit.selectStart, ctx-> textedit.selectEnd, 7);
            else
               _MoveSelection(ctx, ctx-> textedit.selectStart, 
                  ctx-> textedit.selectStart, ctx-> textedit.selectEnd, 7);
            }
         break;
#endif
      case OL_SELCHARFWD:
      case OL_SELCHARBAK:
      case OL_SELWORDFWD:
      case OL_SELWORDBAK:
      case OL_SELLINEFWD:
      case OL_SELLINEBAK:
      case OL_SELLINE:
         _ExtendSelection((Widget)ctx, cd.ol_event);
         break;
      case OL_DELCHARFWD:
      case OL_DELCHARBAK:
      case OL_DELWORDFWD:
      case OL_DELWORDBAK:
      case OL_DELLINEFWD:
      case OL_DELLINEBAK:
      case OL_DELLINE:
	 if(ctx->textedit.editMode == OL_TEXT_EDIT)
         	Delete((TextEditWidget)w, event, cd.ol_event, 0);
	 else
		_OlBeepDisplay(w,1);
         break;
      case OL_RETURN:
         if (ctx->textedit.insertReturn == TRUE)
         	TextEditCheckAndInsert(ctx, "\n", 1);
         else {
		/*
		 * If textedit doesn't consume OL_RETURN, it needs to
		 * continue the lookup as an OL core key. Because only
		 * textedit widget knows about OL_RETURN.
		 */
		OlLookupInputEvent(w, event, ve, OL_CORE_IE);
		cd.consumed = False;
         }
         break;
      case OL_REDRAW:
         OlTextEditRedraw(ctx);
         break;
      case OL_CHARFWD:
      case OL_CHARBAK:
      case OL_ROWDOWN:
      case OL_ROWUP:
      case OL_WORDFWD:
      case OL_WORDBAK:
      case OL_LINESTART:
      case OL_LINEEND:
      case OL_DOCSTART:
      case OL_DOCEND:
      case OL_PANESTART:
      case OL_PANEEND:
         _MoveCursorPosition(w, event, cd.ol_event, 0);
         break;
      case OL_PAGEUP:
      case OL_PAGEDOWN:
      case OL_HOME:
      case OL_END:
      case OL_SCROLLUP:
      case OL_SCROLLDOWN:
         (void)_MoveDisplayPosition(w, event, cd.ol_event, 0);
         break;
      case OL_SCROLLRIGHT:
         _MoveDisplayLaterally(ctx, &ctx-> textedit, MIN(PAGEWID(ctx), ctx-> textedit.maxX + ctx-> textedit.xOffset - PAGEWID(ctx)), TRUE);
         break;
      case OL_SCROLLRIGHTEDGE:
         _MoveDisplayLaterally(ctx, &ctx-> textedit, ctx-> textedit.maxX + ctx-> textedit.xOffset - PAGEWID(ctx), TRUE);
         break;
      case OL_SCROLLLEFT:
         _MoveDisplayLaterally(ctx, &ctx-> textedit, MAX(-PAGEWID(ctx), ctx-> textedit.xOffset), TRUE);
         break;
      case OL_SCROLLLEFTEDGE:
         _MoveDisplayLaterally(ctx, &ctx-> textedit, ctx-> textedit.xOffset, TRUE);
         break;
      case OL_MENUKEY:
         PopupTextEditMenu(ctx);
         break;
#ifndef sun	/* Sun's model does not have mouseless DnD */
      case OL_DRAG:
         position = _PositionFromXY(ctx, event-> xkey.x, event-> xkey.y);
         DragText(ctx, &ctx->textedit, position, OlMoveDrag);
         break;
#endif
      default:
			/* The default action is to let the event pass
			 * through.  We do this by marking it as
			 * being unconsumed.  (Remember, we marked as being
			 * consumed in this 'if' block.
			 */
         cd.consumed = False;
         break;
      }
   }
   ve->consumed = cd.consumed;
} /* end of Key */

/*
 * _OlSetClickMode
 *
 */
extern void _OlSetClickMode(mode)
int mode;
{
click_mode = mode;
} /* end of _OlSetClickMode */

/* 
 * Button
 *
 * The \fIButton\fR procedure is called whenever a button down event occurs
 * within the TextEdit window.  The procedure is called indirectly by
 * OlAction().
 * Even though the XtNconsumedCallback callback was called by OlAction,
 * This procedure calls the buttons callback list to maintain compatibility
 * with older releases to see if the application used this mechanism
 * to intercept the event.  If it has, the event is consumed to prevent
 * the generic routine from handling it.
 * If no callbacks exist or if they all indicate disinterest in the
 * event then the internal procedure to handle interesting button down
 * activity associated with the event is called.
 *
 */

static void
Button(w, ve)
Widget w;
OlVirtualEvent ve;
{
XEvent *	event = ve->xevent;
TextEditWidget ctx  = (TextEditWidget) w;
TextEditPart * text = &ctx-> textedit;
TextPosition position;

OlInputCallData cd;

cd.consumed = False;
cd.event    = event;
cd.ol_event = LookupOlInputEvent(w, event, NULL, NULL, NULL);

if (XtHasCallbacks(w, XtNbuttons) == XtCallbackHasSome)
   XtCallCallbacks(w, XtNbuttons, &cd);

if (cd.consumed == False) {
   cd.consumed = True;
   switch(cd.ol_event)
   {
   case OL_SELECT:
      _TextEditOwnPrimary(ctx, ((XButtonEvent *)event)-> time);
      if (!HAS_FOCUS(ctx))
         (void) OlCallAcceptFocus(w, ((XButtonEvent *)event)-> time);
      if (XtIsSubclass(XtParent(ctx), textFieldWidgetClass) ||
	  (click_mode == XVIEW_CLICK_MODE))
      		Select(ctx, event);
      break;
   case OL_ADJUST:
      if (XtIsSubclass(XtParent(ctx), textFieldWidgetClass))
         _TextEditOwnPrimary(ctx, ((XButtonEvent *)event)-> time);
      Adjust(ctx, event);
      break;
   case OL_DUPLICATE:
      position = _PositionFromXY(ctx, event-> xbutton.x, event-> xbutton.y);
      if (text-> selectStart <= position && position <= text-> selectEnd - 1)
         DragText(ctx, text, position, OlCopyDrag);
      break;
   case OL_PAN:
      {
      text-> mask = event-> xbutton.state | 1<<(event-> xbutton.button+7);
      PanX = event-> xbutton.x;
      PanY = event-> xbutton.y - PAGE_T_MARGIN(ctx);
      OlGrabDragPointer((Widget)ctx,
			OlGetPanCursor((Widget)ctx),
			XtWindow((Widget)ctx));
      XtAppAddTimeOut(XtWidgetToApplicationContext((Widget)ctx),
		      0, PollPan, (XtPointer)ctx);
      }
      break;
   case OL_MENU:
      PopupTextEditMenu(ctx);
      break;
   case OL_CONSTRAIN:
   default:
			/* The default action is to let the event pass
			 * through.  We do this by marking it as
			 * being unconsumed.  (Remember, we marked as being
			 * consumed in this 'if' block.
			 */
      cd.consumed = False;
      break;
   }
 }
 ve->consumed = cd.consumed;
} /* end of Button */


static ButtonAction
PeekAheadForEvents OLARGLIST((w, event))
	OLARG( Widget,		w)
	OLGRA( XEvent *,	event)
{
	static Time	last_click_time = 0;
	static int	last_x_root = 0, last_y_root = 0;
	static Window	last_root = (Window)0;
	static Boolean  multi_click_pending = False;
	static Boolean  pointer_grabbed = False;
	Boolean found_event = False;
	ButtonAction	action   = NOT_DETERMINED;
	XEvent		newevent;
	Cardinal	mouse_damping_factor = 
				_OlGetMouseDampingFactor(w),
			multi_click_timeout  = 
				_OlGetMultiClickTimeout(w);


	if(!pointer_grabbed)
		while (XGrabPointer(XtDisplayOfObject(w),
                	XtWindowOfObject(w), False,
			ButtonPressMask  |
                	ButtonMotionMask | ButtonReleaseMask,
                	GrabModeAsync,
                	GrabModeAsync, None, None, CurrentTime) 
			!= GrabSuccess)
					;

	found_event = XCheckWindowEvent(XtDisplayOfObject(w), 
					XtWindowOfObject(w),
					ButtonMotionMask | 
					ButtonReleaseMask, &newevent);

	if(found_event)	{
		if ( (newevent.type == MotionNotify)  &&
			((ABS_DELTA(newevent.xmotion.x, 
					event-> xbutton.x) >=
					mouse_damping_factor) ||
    			 (ABS_DELTA(newevent.xmotion.y, 
				event-> xbutton.y) >=
					mouse_damping_factor))) { 
				multi_click_pending = False;
				pointer_grabbed = False;
				action = MOUSE_MOVE;
		} else if (newevent.type == ButtonRelease) {
			if(!multi_click_pending)
				action = MOUSE_CLICK;

		        if ( (event->xbutton.time - last_click_time <=
			multi_click_timeout) && 
			(last_root == event->xbutton.root)  && 
			((ABS_DELTA(event->xbutton.x_root, 
					last_x_root) <= 
					mouse_damping_factor) ||
    			 (ABS_DELTA(event->xbutton.y_root, 
				last_y_root) <= 
					mouse_damping_factor)) &&
			!(multi_click_pending) ) 
      				action = MOUSE_MULTI_CLICK;
			else if(multi_click_pending)
				action = MOUSE_MULTI_CLICK_DONE;
				

			last_click_time = newevent.xbutton.time;
			last_x_root = newevent.xbutton.x_root;
			last_y_root = newevent.xbutton.y_root;
			last_root = newevent.xbutton.root;

			XUngrabPointer(XtDisplayOfObject(w), 
						CurrentTime);
			pointer_grabbed = False;
			multi_click_pending = False;
			}
	} else if ( (event->xbutton.time - last_click_time <=
			multi_click_timeout) && 
			(last_root == event->xbutton.root)  && 
			((ABS_DELTA(event->xbutton.x_root, 
					last_x_root) <= 
					mouse_damping_factor) ||
    			 (ABS_DELTA(event->xbutton.y_root, 
				last_y_root) <= 
					mouse_damping_factor)) &&
			!(multi_click_pending) ) {
				multi_click_pending = True;
      				action = MOUSE_MULTI_CLICK_PENDING;
		} 
			
	return (action);
} /* end of PeekAheadForEvents */

/*
 * Select
 *
 * The \fISelect\fR procedure is called when a SELECT mouse press is
 * discovered.  The routine determines what kind of SELECT activity
 * the user is attempting: a simple click - to extend the selection
 * to the point of the click, a double click  - to select the next
 * larger unit of text (chr, word, line, paragraph, document, char...),
 * a drag and drop operation - to copy a selection,
 * or if the user is attempting to alter the selection by dragging SELECT.  
 * In the latter case the selection is selection is initiated here and 
 * a poll loop is established using PollMouse.  The poll loop will 
 * continue to extend the selection until the state of the mouse 
 * changes (i.e., the user releases the SELECT button).
 *
 */

static void
Select(ctx, event)
TextEditWidget ctx;
XEvent *       event;
{
TextEditPart * text = &ctx-> textedit;
TextPosition position;
ButtonAction action;
Boolean multi_click_pending = False; 

do {
  switch((action = PeekAheadForEvents((Widget)ctx, event))) {
   case MOUSE_MOVE:
      position = _PositionFromXY(ctx, event-> xbutton.x, 
					event-> xbutton.y);
      if ((text-> selectStart <= position  
		&& position <= text-> selectEnd - 1)
		&& !multi_click_pending)
         DragText(ctx, text, position, OlMoveDrag);
      else {
	 switch(text-> selectMode) {
		case 0: 
         		_MoveSelection(ctx, position, 0,0,0); 
			text->selectMode = 6;
			break;
		case 1:
			text-> selectMode = 8;
			break;
		case 2:
			text->selectMode = 9;
			break;
		default:
         		_MoveSelection(ctx, position, 0, 0,0); 
			text->selectMode = 6;
			break;
	 } /* switch */
         _MoveSelection(ctx, position, 0, 0, text->selectMode);
         text-> shouldBlink = FALSE;
         text-> mask = 
            event-> xbutton.state | 1<<(event-> xbutton.button+7);
         _TurnTextCursorOff(ctx);
         XtAppAddTimeOut(XtWidgetToApplicationContext((Widget)ctx), 0,
			 PollMouse, (XtPointer)ctx);
      } /* else */
      break;
   case MOUSE_CLICK:
      _MoveSelection
         (ctx, _PositionFromXY(ctx, event-> xbutton.x, 
				event-> xbutton.y), 0, 0, 0);
      break;
   case MOUSE_MULTI_CLICK:
      if (++text-> selectMode == 5)
         text-> selectMode = 0;
      _MoveSelection
         (ctx, _PositionFromXY(ctx, event-> xbutton.x, 
			event-> xbutton.y), 0, 0, text-> selectMode);
      break;
   case MOUSE_MULTI_CLICK_PENDING:
      if (++text-> selectMode == 5)
         text-> selectMode = 0;
      _MoveSelection
         (ctx, _PositionFromXY(ctx, event-> xbutton.x, 
		event-> xbutton.y), 0, 0, text-> selectMode);
	multi_click_pending = True;
      break;
   case MOUSE_MULTI_CLICK_DONE:
	multi_click_pending = False;
	break;
   default:
      break;
  }
} while ((action == MOUSE_MULTI_CLICK_PENDING) 
			|| (action == NOT_DETERMINED));


} /* end of Select */
/*
 * Adjust
 *
 * The \fIAdjust\fR procedure is called when a ADJUST mouse press is
 * discovered.  The routine determines what kind of ADJUST activity
 * the user is attempting: a simple click - to extend the selection
 * to the point of the click (double click is considered the same as
 * two sequential single clicks) or if the user is attempting to
 * alter the selection by dragging the ADJUST.  In the latter case
 * the slection is adjusted here and a poll loop is established using
 * PollMouse.  The poll loop will continue to extend the selection
 * until the state of the mouse changes (i.e., the user releases the
 * ADJUST button).
 *
 */

static void
Adjust(ctx, event)
TextEditWidget ctx;
XEvent *       event;
{
TextEditPart * text = &ctx-> textedit;
ButtonAction action;
TextPosition position;

do {
 switch((action = PeekAheadForEvents((Widget)ctx, event))) {
   case MOUSE_MOVE:
      position = _PositionFromXY(ctx, event-> xbutton.x, 
					event-> xbutton.y);
	 switch(text-> selectMode) {
		case 0: 
			text-> selectMode = 6;
			break;
		case 5:
		case 6:
		case 65:
			text->selectMode = 65;
			break;
		case 1:
			text->selectMode = 8;
			break;
		case 51:
		case 8:
		case 85:
			text->selectMode = 85;
			break;
		case 2:
			text-> selectMode = 9;
			break;
		case 52:
		case 9:
		case 95:
			text->selectMode = 95;
			break;
		default:
			text->selectMode = 5;
			break;
	 } /* switch */

      _MoveSelection(ctx, position, 0, 0, text->selectMode);
      text-> shouldBlink = FALSE;
      text-> mask = 
         event-> xbutton.state | 1<<(event-> xbutton.button+7);
      _TurnTextCursorOff(ctx);
      XtAppAddTimeOut(XtWidgetToApplicationContext((Widget)ctx),
		      0, PollMouse, (XtPointer)ctx);
      break;
   case MOUSE_MULTI_CLICK:
   case MOUSE_CLICK:
      switch(text-> selectMode) {
      case 0:
      case 5:
      case 6:
      case 65:
      	_MoveSelection
         (ctx, _PositionFromXY(ctx, event-> xbutton.x, 
					event-> xbutton.y), 0, 0, 5);
	break;
      case 1:
      case 51:
      case 8:
      case 85:
      	_MoveSelection
         (ctx, _PositionFromXY(ctx, event-> xbutton.x, 
					event-> xbutton.y), 0, 0, 51);
	break;
      case 2:
      case 52:
      case 9:
      case 95:
      	_MoveSelection
         (ctx, _PositionFromXY(ctx, event-> xbutton.x, 
					event-> xbutton.y), 0, 0, 52);
	break;
      }
     break;
   default:
      break;
 }
} while ((action == MOUSE_MULTI_CLICK_PENDING) 
			|| (action == NOT_DETERMINED));

} /* end of Adjust */

/*
 * PollPan
 *
 * The \fIPollPan\fR procedure is used to poll the mouse until the press
 * which initiated the pan is released.  
 *
 * Note: This routine currently constrains panning to vertical movement.
 * Care must be taken to intelligently support horizontal panning
 * since it is unlike a user will very often want to use it and a fine
 * grain will cause lots of activity (i.e., redraws and copy areas)
 *
 */

static void
PollPan(client_data, id)
XtPointer client_data;
XtIntervalId id;
{
TextEditWidget ctx  = (TextEditWidget)client_data;
TextEditPart * text = &ctx-> textedit;

/* for query pointer */
Window            root;
Window            child;
int               rootx, rooty, winx, winy;
unsigned int      mask;

XQueryPointer(XtDisplay(ctx), XtWindow(ctx), 
              &root, &child, &rootx, &rooty, &winx, &winy, &mask);

if (mask != text-> mask)
   {
   text-> shouldBlink = TRUE; /* let the timer expire */
   OlUngrabDragPointer((Widget)ctx);
   }
else
   {
   int vdelta = (PanY - (winy - (int)PAGE_T_MARGIN(ctx))) / FONTHT(ctx);

#ifdef SUPPORT_HORIZONTAL_PAN
   int hdelta = PanX - winx;
   TextEditPart * text = &ctx-> textedit;
   if (vdelta && text-> wrapMode == OL_WRAP_OFF && text-> maxX > PAGEWID(ctx))
      _MoveDisplayLaterally(ctx, &ctx-> textedit, vdelta, TRUE);
#endif

   if (vdelta)
      PanY-= (_MoveDisplayPosition(ctx, id, OL_PGM_GOTO, vdelta) * FONTHT(ctx));

   XtAppAddTimeOut(XtWidgetToApplicationContext((Widget)ctx),
		   (unsigned long)0, (XtTimerCallbackProc)PollPan, 
					(XtPointer)ctx);
   }

} /* end of PollPan */
/*
 * PollMouse
 *
 * The \fIPollMouse\fR procedure is used to poll the mouse until
 * the state of the mouse changes relative to when the poll was started
 * (e.g., as a result of a Select or Adjust drag).  If the state
 * remains the same the selection is extended (by calling _MoveSelection)
 * and another poll is scheduled.  If the state of the mouse changes
 * the poll is ignored and the polling is stopped.
 *
 */

static void
PollMouse(client_data, id)
XtPointer client_data;
XtIntervalId id;
{
TextEditWidget ctx  = (TextEditWidget)client_data;
TextEditPart * text = &ctx-> textedit;

/* for query pointer */
Window            root;
Window            child;
int               rootx, rooty, winx, winy;
unsigned int      mask;

XQueryPointer(XtDisplay(ctx), XtWindow(ctx), 
              &root, &child, &rootx, &rooty, &winx, &winy, &mask);

if (mask != text-> mask)
   {
   text-> shouldBlink = TRUE; /* let the timer expire */
   XUngrabPointer(XtDisplay(ctx), CurrentTime);
   text-> cursor_state = OlCursorOn;
   _TurnTextCursorOff(ctx);
   text-> cursor_state = OlCursorOn;
   if(text-> selectMode == 65 ||
      text-> selectMode == 85 ||
      text-> selectMode == 95) 
      text-> anchor = text->selectStart;
   }
else
   {
   _MoveSelection(ctx, _PositionFromXY(ctx, winx, winy), 0, 0,
						text->selectMode); 
   XtAppAddTimeOut(XtWidgetToApplicationContext((Widget)ctx),
		   (unsigned long)0, (XtTimerCallbackProc)PollMouse, 
					(XtPointer)ctx);
   }

} /* end of PollMouse */

static void
CleanupTransaction OLARGLIST(( widget, selection, state, timestamp, closure))
		OLARG(Widget,		      widget)
		OLARG(Atom,		      selection)
		OLARG( OlDnDTransactionState, state)
		OLARG( Time, 		      timestamp)
		OLGRA( XtPointer, 	      closure)
{
	TextEditWidget	ctx = (TextEditWidget)widget;

	switch (state) {
		case OlDnDTransactionDone:
		case OlDnDTransactionRequestorError:
		case OlDnDTransactionRequestorWindowDeath:
			if (selection != ctx->textedit.transient)
				break;
			OlDnDDisownSelection(widget, selection, CurrentTime);
			OlDnDFreeTransientAtom((Widget)ctx,
					       ctx->textedit.transient);
			ctx->textedit.transient = (Atom)NULL;
			if (ctx->textedit.dnd_contents != (char *)NULL) {
				FREE(ctx->textedit.dnd_contents);
				ctx->textedit.dnd_contents = (char *)NULL;
			}
			break;
		case OlDnDTransactionEnds:
		case OlDnDTransactionBegins:
		;
	}
}

/*
 * DragText
 *
 * The \fIDragText\fR procedure handles the drag-and-drop operation.
 * It creates the cursor to be used during the drag and calls the utility
 * drag and drop functions to monitor the drag.  Once the user has dropped
 * the text the DragText procedure determines where the drop was made.
 * If the drop occurs on the widget where the drag initiated then either
 * the drop point was in the midst of the selection - indicating that
 * the user wished to abort the drop or the drop was outside the selection
 * indicating that the text is to be copied at the drop point.
 * If the drop occurs on another window the SendPasteMessage function
 * is called to tell the drop window that text had been dropped on
 * it - leaving the transfer of data to the dropee.
 */

struct _cursors {
	Cursor	Drag,
		Drop,
		NoDrop;
};

static void
animate OLARGLIST((widget, eventcode, timestamp, insensitive, closure))
	OLARG(Widget,		widget)
	OLARG(int,		eventcode)
	OLARG(Time,		timestamp)
	OLARG(Boolean,		insensitive)
	OLGRA(XtPointer, 	closure)
{
	Cursor	c;
	struct  _cursors	*cp = (struct _cursors *)closure;

	if (eventcode == EnterNotify) {
		c = (insensitive ? cp->NoDrop : cp->Drop);
	} else {
		c = cp->Drag;
	}

	OlChangeGrabbedDragCursor(widget, c);
}

static void 
DragText(ctx, text, position, drag_mode)
TextEditWidget ctx;
TextEditPart * text;
TextPosition position;
OlDragMode drag_mode;
{
Window    drop_window;
Position  x;
Position  y;
Display * dpy = XtDisplay(ctx);
Window    win = RootWindowOfScreen(XtScreen(ctx));
char      buffer[4];
int       len;
int       size;

GC     		CursorGC;
Cursor 		DragCursor;
Cursor 		DropCursor;
Cursor 		NoDropCursor;

OlDnDDragDropInfo	rinfo;

struct	_cursors	cursors;

Pixmap DragSource;
Pixmap DragMask;
Pixmap DropSource;
Pixmap DropMask;
Pixmap NoDropSource;
Pixmap NoDropMask;

XRectangle    rect;
XGCValues     values;

   rect.x      = 21;	/* this really sucks big time!! */
   rect.y      = 18;
   rect.width  = 29;
   rect.height = 13;

#ifndef	__STDC__
#define	MKBM(bm_name)	 						\
		XCreateBitmapFromData(dpy, win, 			\
			      (char *)bm_name/**/_bits,			\
			      bm_name/**/_width, bm_name/**/_height)
#else
#define	MKBM(bm_name)	 						\
		XCreateBitmapFromData(dpy, win, 			\
			      (char *)bm_name ## _bits,			\
			      bm_name ## _width, bm_name ## _height)
#endif

   if (drag_mode == OlMoveDrag) {
	DragSource   = MKBM(textmove_drag);
	DragMask     = MKBM(textmove_drag_mask);
	DropSource   = MKBM(textmove_insert);
	DropMask     = MKBM(textmove_insert_mask);
	NoDropSource = MKBM(textmove_nodrop);
	NoDropMask   = MKBM(textmove_nodrop_mask);
   } else { /* OlCopyDrag */
	DragSource   = MKBM(textdupe_drag);
	DragMask     = MKBM(textdupe_drag_mask);
	DropSource   = MKBM(textdupe_insert);
	DropMask     = MKBM(textdupe_insert_mask);
	NoDropSource = MKBM(textdupe_nodrop);
	NoDropMask   = MKBM(textdupe_nodrop_mask);
   }

   values.font = ctx->primitive.font->fid;
   CursorGC = XCreateGC(dpy, DragSource, GCFont, (XGCValues *)&values);

   XSetClipRectangles(dpy, CursorGC, 0, 0, &rect, 1, Unsorted);

   len = CopyTextBufferBlock(text-> textBuffer, buffer, text-> selectStart, 
         		_OlMin(text-> selectStart + 3, text-> selectEnd) - 1);
   size = text-> selectEnd - text-> selectStart;

   cursors.Drag =
   DragCursor   = _CreateCursorFromBitmaps(dpy, (Widget)ctx, 
					 DragSource, DragMask,
					 CursorGC, "black", "white",
					 buffer, len,
					 rect.x, rect.y + 10,
					 textmove_drag_x_hot,
					 textmove_drag_y_hot, 0);

   cursors.Drop =
   DropCursor   = _CreateCursorFromBitmaps(dpy, (Widget)ctx, 
					 DropSource, DropMask,
					 CursorGC, "black", "white",
					 buffer, len,
					 rect.x, rect.y + 10,
					 textmove_drag_x_hot,
					 textmove_drag_y_hot, 0);

   cursors.NoDrop =
   NoDropCursor   = _CreateCursorFromBitmaps(dpy, (Widget)ctx, 
					 NoDropSource, NoDropMask,
					 CursorGC, "black", "white",
					 buffer, len,
					 rect.x , rect.y + 10,
					 textmove_drag_x_hot,
					 textmove_drag_y_hot, 0);


   OlGrabDragPointer( (Widget)ctx, DragCursor, None);
   if (OlDnDDragAndDrop((Widget)ctx, &drop_window, &x, &y, &rinfo,
			 animate, &cursors)) {
	   TextDropOnWindow((Widget)ctx, drop_window, x, y, text, drag_mode,
			    &rinfo);
   } else _OlBeepDisplay((Widget)ctx, 1);

   OlUngrabDragPointer((Widget)ctx);

   XFreeCursor(XtDisplay(ctx), DragCursor);
   XFreeCursor(XtDisplay(ctx), DropCursor);
   XFreeCursor(XtDisplay(ctx), NoDropCursor);

   DragCursor   = (Cursor)NULL;
   DropCursor   = (Cursor)NULL;
   NoDropCursor = (Cursor)NULL;

   XFreePixmap(dpy, DragSource);
   XFreePixmap(dpy, DragMask);
   XFreePixmap(dpy, DropSource);
   XFreePixmap(dpy, DropMask);
   XFreePixmap(dpy, NoDropSource);
   XFreePixmap(dpy, NoDropMask);

   XFreeGC(dpy, CursorGC);
} /* end of DragText */

static void
TextDropOnWindow(ctx, drop_window, x, y, text, drag_mode, rinfo)
Widget    ctx;
Window    drop_window;
Position  x;
Position  y;
OlDragMode drag_mode;
TextEditPart * text;
OlDnDDragDropInfoPtr	rinfo;
{
Widget	drop_widget;
Display * dpy = XtDisplay(ctx);
Window    win = DefaultRootWindow(dpy);
Widget    shell;
TextPosition position;

drop_widget = XtWindowToWidget(dpy, drop_window);

shell  = (	drop_widget == NULL || 
		drop_window == RootWindowOfScreen(XtScreen(ctx))) ? 
		NULL : _OlGetShellOfWidget(drop_widget);

if (drop_widget == ctx) {
   if (((TextEditWidget)ctx)->textedit.editMode == OL_TEXT_EDIT) {
   	position = _PositionFromXY(ctx, x, y);
   	if (text-> selectStart <= position && position <= text-> selectEnd - 1)
      	    ;
   	else {
      	    if (drag_mode == OlMoveDrag) {
         	position = AdjustPosition
            	(position, text-> selectEnd - text-> selectStart, 
             	0, text-> selectStart, text-> selectEnd);
         	OlTextEditCopySelection((TextEditWidget)ctx, drag_mode 
					== OlCopyDrag ? False : True);
            } else {
         	OlTextEditCopySelection((TextEditWidget)ctx, drag_mode == 
						OlCopyDrag ? False : True);
            }

            if (_MoveSelection((TextEditWidget)ctx, position, 0, 0, 0)) {
	 	Cardinal num_params = 0;
         	Paste((TextEditWidget)ctx, (XEvent *)NULL, (String *)NULL, 
							&num_params);
      	    }
        }
   } else /* cannot accept a Drop if Read-only */
	_OlBeepDisplay((Widget)ctx, 1);

} else  {
   Boolean got_selection, drop_failed = False;

   if (text->transient == (Atom)NULL) {
	text->transient = OlDnDAllocTransientAtom(ctx);
	got_selection = False;
   } else got_selection = True;

   if (!got_selection)
	   got_selection = OlDnDOwnSelection(ctx, text->transient,
					     rinfo->drop_timestamp,
					     ConvertClipboardOrDnD, LoseClipboardOrDnD, 
					     (XtSelectionDoneProc)NULL, 
					     CleanupTransaction, NULL);

   if (got_selection) {
	      char **        ptr    = &text-> dnd_contents;

	      if (text-> dnd_contents != NULL) {
		 FREE(text-> dnd_contents);
		 text->dnd_contents = (char *)NULL;
	      }

	      OlTextEditReadSubString((TextEditWidget)ctx, ptr, 
				text-> selectStart, text-> selectEnd - 1);


	      if (!OlDnDDeliverTriggerMessage(ctx, rinfo->root_window,
					      rinfo->root_x, rinfo->root_y,
					      text->transient,
					      (drag_mode == OlMoveDrag ?
							OlDnDTriggerMoveOp: 
							OlDnDTriggerCopyOp),
					      rinfo->drop_timestamp)) {
			_OlBeepDisplay((Widget)ctx, 1);
			OlDnDDisownSelection(ctx, text->transient,
					     rinfo->drop_timestamp);
			OlDnDFreeTransientAtom(ctx, text->transient);
			text->transient = (Atom)NULL;
		} 
   }
} /* else */
}

/*
 * ReceivePasteMessage
 *
 */

static void
ReceivePasteMessage(w, event, params, num_params)
Widget   w;
XEvent * event;
String * params;
Cardinal num_params;
{
TextEditWidget ctx  = (TextEditWidget) w;
TextEditPart * text = &ctx-> textedit;
Position       x;
Position       y;
int            operation;

if (event-> xclient.message_type == OlInternAtom(event->xany.display,
						 OL_PASTE_MSG_NAME)) {
   x = (Position)event-> xclient.data.l[0];
   y = (Position)event-> xclient.data.l[1];
   operation = (int)event-> xclient.data.l[2];

   if (_MoveSelection(ctx, _PositionFromXY(ctx, x, y), 0, 0, 0)) {
      Cardinal num_params = 0;
      Paste(ctx, event, (String *)NULL, &num_params);
  }
}

} /* end of ReceivePasteMessage */
/*
 * SendPasteMessage
 *
 */

static void
SendPasteMessage(ctx, window, x, y, operation)
TextEditWidget ctx;
Window         window;
Position       x;
Position       y;
int            operation;
{
XEvent         event;
Status         Result;

event.xclient.type         = ClientMessage;
event.xclient.display      = XtDisplay(ctx);
event.xclient.window       = window;
event.xclient.message_type = OlInternAtom(XtDisplay(ctx), OL_PASTE_MSG_NAME);
event.xclient.format       = 32;
event.xclient.data.l[0]    = (long)x;
event.xclient.data.l[1]    = (long)y;
event.xclient.data.l[2]    = (long)operation;

Result = XSendEvent(XtDisplay(ctx), window, False, NoEventMask, &event);

/*
 * check the result and report failure !!!
 */

XSync(XtDisplay(ctx), False);

} /* end of SendPasteMessage */
/*
 * PopdownTextEditMenuCB (XtNpopdownCallback)
 */

static void
PopdownTextEditMenuCB(w, client_data, call_data)
	Widget		w;
	XtPointer	client_data;
	XtPointer	call_data;
{
	XtDestroyWidget(w);
	return;
} /* end of PopdownTextEditMenuCB */
/*
 * PopupTextEditMenu
 *
 *	note: the old code will destroy the menu when poping up the
 *		menu next time. This is OK in the general
 *		case but will fail in the following scenario:
 *			if an applic. (like olwsm) creates/destroys
 *			a popup window when poping it up/down.
 *			and that popup window contains at least
 *			one textedit. If you use the textedit menu
 *			at least once before poping it down. Most
 *			likely, the applic. will run into problems
 *			when pop up the popup window again and then
 *			use the textedit menu.
 *	      the new code will not defer this destroy process and
 *		this process will be done in the pop down call back.
 *		also get rid of the static definitions for MenuShell,
 *		UndoWidget, etc...
 */

static void
PopupTextEditMenu(ctx)
TextEditWidget ctx;
{
Widget MenuShell;
Widget UndoWidget;
Widget CutWidget;
Widget CopyWidget;
Widget PasteWidget;
Widget DeleteWidget;

TextEditPart * text       = &ctx-> textedit;
int            canedit    = text-> editMode == OL_TEXT_EDIT; 
TextBuffer *   textBuffer = text-> textBuffer;

   {
   Arg menuargs[2];
   Widget pane;

   XtSetArg(menuargs[0], XtNmenuAugment, FALSE);
   XtSetArg(menuargs[1], XtNtitle, ctx->textedit.menuTitle);
   MenuShell = 
      XtCreatePopupShell("Edit", menuShellWidgetClass, (Widget)ctx, 
							menuargs, 2);

		/* do destroy when poping it down */
   XtAddCallback(MenuShell, XtNpopdownCallback, PopdownTextEditMenuCB, NULL);

   XtSetArg(menuargs[0], XtNmenuPane, &pane);
   XtGetValues(MenuShell, menuargs, 1);

 
   XtSetArg(menuargs[0], XtNmnemonic, ctx->textedit.undoMnemonic);
   UndoWidget = XtCreateManagedWidget(ctx->textedit.undoLabel,
                        oblongButtonGadgetClass, pane, menuargs, 1);
   XtSetArg(menuargs[0], XtNmnemonic, ctx->textedit.cutMnemonic);
   CutWidget = XtCreateManagedWidget(ctx->textedit.cutLabel,
                        oblongButtonGadgetClass, pane, menuargs, 1);
   XtSetArg(menuargs[0], XtNmnemonic, ctx->textedit.copyMnemonic);
   CopyWidget = XtCreateManagedWidget(ctx->textedit.copyLabel,
                        oblongButtonGadgetClass, pane, menuargs, 1);
   XtSetArg(menuargs[0], XtNmnemonic, ctx->textedit.pasteMnemonic);
   PasteWidget = XtCreateManagedWidget(ctx->textedit.pasteLabel,
                        oblongButtonGadgetClass, pane, menuargs, 1);
   XtSetArg(menuargs[0], XtNmnemonic, ctx->textedit.deleteMnemonic);
   DeleteWidget = XtCreateManagedWidget(ctx->textedit.deleteLabel,
                        oblongButtonGadgetClass, pane, menuargs, 1);

   XtAddCallback(UndoWidget,   XtNselect, MenuUndo,   (XtPointer)ctx);
   XtAddCallback(CutWidget,    XtNselect, MenuCut,    (XtPointer)ctx);
   XtAddCallback(CopyWidget,   XtNselect, MenuCopy,   (XtPointer)ctx);
   XtAddCallback(PasteWidget,  XtNselect, MenuPaste,  (XtPointer)ctx);
   XtAddCallback(DeleteWidget, XtNselect, MenuDelete, (XtPointer)ctx);
   }

XtSetSensitive(UndoWidget,   (textBuffer-> insert.string != NULL || 
                              textBuffer-> deleted.string != NULL));
XtSetSensitive(CutWidget,    text-> selectEnd != text-> selectStart && canedit);
XtSetSensitive(CopyWidget,   text-> selectEnd != text-> selectStart);
XtSetSensitive(PasteWidget,  TRUE && canedit); /* FIX: figure this out */
XtSetSensitive(DeleteWidget, text-> selectEnd != text-> selectStart && canedit);

OlMenuPost(MenuShell);

} /* end of PopupTextEditMenu */
/*
 * MenuUndo
 *
 */

static void
MenuUndo(w, client_data, call_data)
Widget  w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget ctx = (TextEditWidget)client_data;

UndoUpdate(ctx);

} /* end of MenuUndo */
/*
 * MenuCut
 *
 */

static void
MenuCut(w, client_data, call_data)
Widget  w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget ctx = (TextEditWidget)client_data;

(void) OlTextEditCopySelection(ctx, True);

} /* end of MenuCut */
/*
 * MenuCopy
 *
 */

static void
MenuCopy(w, client_data, call_data)
Widget  w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget ctx = (TextEditWidget)client_data;

(void) OlTextEditCopySelection(ctx, False);

} /* end of MenuCopy */
/*
 * MenuPaste
 *
 */

static void
MenuPaste(w, client_data, call_data)
Widget  w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget ctx = (TextEditWidget)client_data;
Display *      dpy = XtDisplay(ctx);

XtGetSelectionValue((Widget)ctx, XA_CLIPBOARD(dpy), 
                    XA_STRING, Paste2, NULL, 
			_XtLastTimestampProcessed((Widget)ctx));

} /* end of MenuPaste */
/*
 * MenuDelete
 *
 */

static void
MenuDelete(w, client_data, call_data)
Widget  w;
XtPointer client_data;
XtPointer call_data;
{
TextEditWidget ctx = (TextEditWidget)client_data;

TextEditCheckAndInsert(ctx, "", 0);

} /* end of MenuDelete */
/*
 * OlTextEditClearBuffer
 *
 * The \fIOlTextEditClearBuffer\fR function is used to delete all of the text
 * associated with the TextEdit widget \fIctx\fR.
 * 
 * Return value:
 *
 * FALSE is returned if the widget supplied in not a TextEdit Widget or
 * if the clear operation fails; otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditUpdate(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditClearBuffer(ctx)
TextEditWidget ctx;
{
    Boolean retval;

    if (!XtIsSubclass(ctx, textEditWidgetClass))
   	retval = FALSE;
    else {
   	ctx-> textedit.selectStart = 0;
   	ctx-> textedit.selectEnd = LastTextBufferPosition(ctx->textedit.textBuffer);
   	retval = OlTextEditInsert(ctx, "", 0);
    }

    return (retval);

} /* end of OlTextEditClearBuffer */
/*
 * OlTextEditCopyBuffer
 *
 * The \fIOlTextEditCopyBuffer\fR function is used to retrieve a copy 
 * of the TextBuffer associated with the TextEdit Widget
 * \fIctx\fR.  The storage required for the copy is allocated
 * by this routine; it is the responsibility of the caller to
 * free this storage when appropriate.
 *
 * Return value:
 *
 * FALSE is returned if the widget supplied in not a TextEdit Widget or
 * if the buffer cannot be read; otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditReadSubString(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditCopyBuffer(ctx, buffer)
TextEditWidget ctx;
char ** buffer;
{
Boolean retval;

if (!XtIsSubclass(ctx, textEditWidgetClass))
   retval = FALSE;
else
   {
   TextBuffer * textBuffer = ctx-> textedit.textBuffer;

   if (TextBufferEmpty(textBuffer))
      {
      retval = (Boolean)TRUE;
      *buffer = (char *)strdup("");
      }
   else
      retval = 
         OlTextEditReadSubString(ctx, buffer,
	   0, LastTextBufferPosition(textBuffer) - 1);
   }

return (retval);

} /* end of OlTextEditCopyBuffer */
/*
 * OlTextEditCopySelection
 *
 * The \fIOlTextEditCopySelection\fR function is used to Copy or Cut the current
 * selection in the TextEdit \fIctx\fR.  If no selection exists or if the
 * TextEdit cannot acquire the CLIPBOARD, FALSE is returned.
 * Otherwise the * selection is copied to the CLIPBOARD, then
 * if the \fIdelete\fR flag 
 * is non-zero, the text is then deleted from the TextBuffer associated 
 * with the TextEdit widget (i.e., a CUT operation is performed).  Finally
 * TRUE is returned.
 *
 * Return value:
 *
 * FALSE is returned if the widget supplied is not a TextEdit Widget or
 * if the operation fails; otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditUpdate(3), OlTextEditGetCursorPosition(3), 
 * OlTextEditSetCursorPosition(3), OlTextEditReadSubString(3),
 * OlTextEditCopyBuffer(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditCopySelection(ctx, delete)
TextEditWidget ctx;
int            delete;
{
TextEditPart * text   = &ctx-> textedit;
char **        ptr    = &text-> clip_contents;
Boolean        retval = False;
Display *      dpy    = XtDisplay(ctx);

if (text-> selectStart == text-> selectEnd)
   {
   _OlBeepDisplay((Widget)ctx, 1);
   }
else 
   {
   if (!XtOwnSelection((Widget)ctx, XA_CLIPBOARD(dpy), 
       _XtLastTimestampProcessed((Widget)ctx), 
       ConvertClipboardOrDnD, LoseClipboardOrDnD, NULL)) 
      OlWarning("text: We didn't get the selection!\n");
   else
      {
      if (text-> clip_contents != NULL) {
         FREE(text-> clip_contents);
	 text->clip_contents = (char *)NULL;
      }

      OlTextEditReadSubString(ctx, ptr, text-> selectStart, text-> selectEnd - 1);

      if (delete)
         TextEditCheckAndInsert(ctx, "", 0);

      retval = True;
      }
   }

return (retval);

} /* end of OlTextEditCopySelection */
/*
 * OlTextEditGetCursorPosition
 *
 * The \fIOlTextEditGetCursorPosition\fR function is used to retrieve the
 * current selection \fIstart\fR and \fIend\fR and \fIcursorPosition\fR.
 *
 * Return value:
 *
 * FALSE is returned is the widget supplied is not a TextEdit Widget; 
 * otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditSetCursorPosition(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditGetCursorPosition(ctx, start, end, cursorPosition)
TextEditWidget ctx;
TextPosition * start;
TextPosition * end;
TextPosition * cursorPosition;
{
Boolean retval;

if (!XtIsSubclass(ctx, textEditWidgetClass))
   retval = FALSE;
else
   {
   TextEditPart * text = &ctx-> textedit;

   *start          = text-> selectStart;
   *end            = text-> selectEnd;
   *cursorPosition = text-> cursorPosition;
   retval = TRUE;
   }

return (retval);

} /* end of OlTextEditGetCursorPosition */
/*
 * OlTextEditGetLastPosition
 *
 * The \fIOlTextEditGetLastPosition\fR function is used to retrieve the
 * \fIposition\fR of the last character in the TextBuffer associated with
 * the TextEdit widget \fIctx\fR.
 *
 * Return value:
 *
 * FALSE is returned is the widget supplied is not a TextEdit Widget; 
 * otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditGetCursorPosition(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditGetLastPosition(ctx, position)
TextEditWidget ctx;
TextPosition * position;
{
Boolean retval;

if (!XtIsSubclass(ctx, textEditWidgetClass))
   retval = FALSE;
else
   {
   TextBuffer * textBuffer = ctx-> textedit.textBuffer;

   *position = LastTextBufferPosition(textBuffer);
   retval = TRUE;
   }

return (retval);

} /* end of OlTextEditGetLastPosition */
/*
 * OlTextEditInsert
 *
 * The \fIOlTextEditInsert\fR function is used to insert a \fIbuffer\fR
 * containing \fIlength\fR bytes in the TextBuffer associated with
 * the TextEdit widget \fIctx\fR.  The inserted text replaces the
 * current (if any) selection.
 *
 * Return Value:
 *
 * FALSE is returned if the widget supplied is not a TextEdit Widget or
 * if the insert operation fails; otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditGetCursorPosition(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditInsert(ctx, buffer, length)
TextEditWidget ctx;
String         buffer;
int            length;
{
   TextEditPart *       text       = &ctx-> textedit;
   TextBuffer *         textBuffer = text-> textBuffer;
   TextLocation         startloc;
   TextLocation         endloc;
   OlTextModifyCallData call_data;
   Boolean              retval     = FALSE;

   call_data.ok = TRUE;
   call_data.current_cursor   = text-> cursorPosition;
   call_data.select_start     = text-> selectStart;
   call_data.select_end       = text-> selectEnd;
   call_data.new_cursor       =
   call_data.new_select_start =
   call_data.new_select_end   = text-> cursorPosition + length -
				((text->cursorPosition == text->selectEnd) ?
                                (text-> selectEnd - text-> selectStart) : 0);
   call_data.text             = buffer;
   call_data.text_length      = length;
   
   XtCallCallbacks((Widget)ctx, XtNmodifyVerification, &call_data);

   if (call_data.ok == TRUE)
      {
      startloc = LocationOfPosition(textBuffer, text-> selectStart);
      endloc   = LocationOfPosition(textBuffer, text-> selectEnd);

      retval = EDIT_SUCCESS ==
      ReplaceBlockInTextBuffer
         (textBuffer, &startloc, &endloc, buffer, UpdateDisplay, 
							(caddr_t)ctx);
      }

   return (retval);

} /* end of OlTextEditInsert */

/*
 * OlTextEditMoveDisplayPosition - This routine allows display traversal 
 * within the textEdit's view area. It takes care of scroll updates.
 */
extern void
OlTextEditMoveDisplayPosition(ctx, move_type)
TextEditWidget ctx;
OlInputEvent move_type;
{

   if (!XtIsSubclass(ctx, textEditWidgetClass))
	return;
   else {
      XEvent	dummy;

      switch (move_type) {
	 case OL_SCROLLUP:
	 case OL_SCROLLDOWN:
	 case OL_PAGEUP:
	 case OL_PAGEDOWN:
	 case OL_HOME:
	 case OL_END:
	    _MoveDisplayPosition(ctx, (XEvent *) &dummy, move_type, 0);
	    break;
	 default:
	    OlWarning("TextEdit: Bad OlInputEvent in OlTextEditMoveDisplayPosition\n");
	    break;
       }
   }
}

/* Wrapper around OlTextEditInsert() ,which checks the current edit-mode
 * before issuing call. All user edits on TextEdit go thru this. 
 * Programmatic edits bypass this check invoking OlTextEditInsert()
 * directly ... as per bug #1052482
 */

static Boolean
TextEditCheckAndInsert(ctx, buffer, length)
TextEditWidget ctx;
String         buffer;
int            length;
{
	TextEditPart *       text       = &ctx-> textedit;

	if (text-> editMode == OL_TEXT_READ) {
   		_OlBeepDisplay((Widget)ctx, 1);
		return False;
	} else {
		OlTextEditInsert(ctx, buffer, length);
		return True;
	}
}





/*
 * OlTextEditPaste
 *
 * The \fIOlTextEditPaste\fR function is used to programmatically paste
 * the contents of the CLIPBOARD into the TextEdit widget \fIctx\fR.
 * The current (if any) selection is replaced by the contents of the
 * CLIPBOARD,
 *
 * Return value:
 *
 * FALSE is returned if the widget supplied in not a TextEdit Widget; 
 * otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditCopySelection(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */
 
extern Boolean
OlTextEditPaste(ctx)
TextEditWidget ctx;
{
Boolean retval = TRUE;

if (!XtIsSubclass(ctx, textEditWidgetClass))
   retval = FALSE;
else {
   Cardinal num_params = 0;
   Paste(ctx, (XEvent *)NULL, (String *)NULL, &num_params);
}

return (retval);

} /* end of OlTextEditPaste */
/*
 * OlTextEditReadSubString
 *
 * The \fIOlTextEditReadSubString\fR function is used to retreive a copy 
 * of a substring from the TextBuffer associated with the TextEdit Widget
 * \fIctx\fR between positions \fIstart\fR through \fIend\fR inclusive.
 * The storage required for the copy is allocated by this routine; it 
 * is the responsibility of the caller to free this storage when appropriate.
 *
 * Return value:
 *
 * FALSE is returned if the widget supplied in not a TextEdit Widget; 
 * otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditCopyBuffer(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditReadSubString(ctx, buffer, start, end)
TextEditWidget ctx;
char ** buffer;
TextPosition start;
TextPosition end;
{
Boolean retval;

if (!XtIsSubclass(ctx, textEditWidgetClass))
   retval = FALSE;
else
   {
   TextBuffer * textBuffer = ctx-> textedit.textBuffer;
   TextLocation startloc;
   TextLocation endloc;

   if (start > end || buffer == NULL)
      retval = FALSE;
   else
      {
      startloc = LocationOfPosition(textBuffer, start);
      endloc   = LocationOfPosition(textBuffer, end);
      if (startloc.buffer == NULL || endloc.buffer == NULL)
         retval = FALSE;
      else
         {
         *buffer = GetTextBufferBlock(textBuffer, startloc, endloc);
         retval = (*buffer != NULL);
         }
      }
   }

return (retval);

} /* end of OlTextEditReadSubString */
/*
 * OlTextEditRedraw
 *
 * The \fIOlTextEditRedraw\fR function is used to force a complete refresh
 * of the TextEdit widget display.  This routine does nothing if the
 * TextEdit widget is not realized or if the update state is set to FALSE.
 *
 * Return value:
 *
 * FALSE is returned if the widget supplied in not a TextEdit Widget or
 * if the widget is not realized or if the update state is FALSE; 
 * otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditUpdate(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditRedraw(ctx)
TextEditWidget ctx;
{
Boolean retval;
XRectangle rect;

if (!XtIsSubclass(ctx, textEditWidgetClass))
   retval = FALSE;
else
   {
   if (XtIsRealized((Widget)ctx) && ctx-> textedit.updateState)
      {
      rect.x = 0;
      rect.y = 0;
      rect.width = ctx-> core.width;
      rect.height = ctx-> core.height;
      XClearArea(XtDisplay(ctx), XtWindow(ctx), 
                 rect.x, rect.y, rect.width, rect.height, FALSE);
      _DisplayText(ctx, &rect);
      retval = TRUE;
      }
   else
      retval = FALSE;
   }

return (retval);

} /* end of OlTextEditRedraw */
/*
 * OlTextEditSetCursorPosition
 *
 * The \fIOlTextEditSetCursorPosition\fR function is used to change the
 * current selection \fIstart\fR and \fIend\fR and \fIcursorPosition\fR.
 * The function does NOT check (for efficiency) the validity of
 * the positions.  If invalid values are given results are unpredictable.
 * The function attempts to ensure that the cursorPosition is visible.
 *
 * Return value:
 *
 * FALSE is returned is the widget supplied is not a TextEdit Widget; 
 * otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditGetCursorPosition(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern Boolean
OlTextEditSetCursorPosition(ctx, start, end, cursorPosition)
TextEditWidget ctx;
TextPosition start;
TextPosition end;
TextPosition cursorPosition;
{
Boolean retval;

if (!XtIsSubclass(ctx, textEditWidgetClass)
|| (start != cursorPosition && end != cursorPosition)
||  start == -1 || end == -1 || cursorPosition == -1)
   retval = FALSE;
else
   {
   TextEditPart * text = &ctx-> textedit;

   _MoveSelection(ctx, cursorPosition, start, end, 7);

   retval = TRUE;
   }

return (retval);

} /* end of OlTextEditSetCursorPosition */
/*
 * OlTextEditTextBuffer
 *
 * The \fIOlTextEditTextBuffer\fR function is used to retrieve the 
 * TextBuffer pointer associated with the TextEdit widget \fIctx\fR.
 * This pointer can be used to access the facilities provided by
 * the Text Buffer Utilities module.
 *
 * See also:
 *
 * Text Buffer Utilities(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern TextBuffer *
OlTextEditTextBuffer(ctx)
TextEditWidget ctx;
{

return (ctx-> textedit.textBuffer);

} /* end of OlTextEditTextBuffer */
/*
 * OlTextEditUpdate
 *
 * The \fIOlTextEditUpdate\fR function is used to set the \fIupdateState\fR
 * of a TextEdit Widget.  Setting the state to FALSE turns screen update
 * off; setting the state to TRUE turns screen updates on and refreshes
 * the display.
 * .P
 *
 * Return value:
 *
 * FALSE is returned is the widget supplied is not a TextEdit Widget; 
 * otherwise TRUE is returned.
 *
 * See also:
 *
 * OlTextEditRedraw(3)
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern  Boolean
OlTextEditUpdate(TextEditWidget ctx, Boolean state)
{
Boolean retval;

if (!XtIsSubclass(ctx, textEditWidgetClass))
   retval = FALSE;
else
   {
   ctx-> textedit.updateState = state;
   if (ctx-> textedit.updateState)
      OlTextEditRedraw(ctx);
   else
      _TurnTextCursorOff(ctx);
   retval = TRUE;
   }

return (retval);

} /* end of OlTextEditUpdate */
/*
 * OlTextEditResize
 *
 * The \fIOlTextEditResize\fR procedure is used to request a size change
 * of a TextEdit widget \fIctx\fR to display \fIrequest_linesVisible\fR and
 * \fIrequest_charsVisible\fR.  This routine calculates the appropriate
 * geometry, then requests a resize of its parent.  Note: the new size may
 * or may not be honored by the widget'''s parent, therefor the outcome is
 * non-deterministic.
 *
 * Synopsis:
 *
 *#include <buffutil.h>
 *#include <textbuff.h>
 *#include <Dynamic.h>
 *#include <TextEdit.h>
 * ...
 */

extern void
OlTextEditResize(ctx, request_linesVisible, request_charsVisible)
TextEditWidget ctx;
int            request_linesVisible;
int            request_charsVisible;
{
TextEditPart * text = &ctx-> textedit;
Dimension      request_height;
Dimension      request_width;

request_height = text-> lineHeight * request_linesVisible + 
                 PAGE_T_GAP(ctx) + PAGE_B_GAP(ctx);
request_width  = ENSPACE(ctx-> primitive.font) * request_charsVisible +
                 PAGE_L_GAP(ctx) + PAGE_R_GAP(ctx);
request_width  = VORDER(request_width, ctx-> core.width);
request_height = MAX(text-> lineHeight, (int)request_height);

if (text-> vsb != NULL) /* must be in a scrolled window */
   {
   ScrolledWindowWidget sw = (ScrolledWindowWidget)XtParent(XtParent(ctx));
   OlSWGeometries geometries;

   geometries = GetOlSWGeometries(sw);
   ResizeScrolledWindow(ctx, sw, &geometries, request_width, request_height, TRUE);
   }
else
   {
   if (XtGeometryAlmost == XtMakeResizeRequest((Widget)ctx, 
      request_width,  request_height, &ctx-> core.width, &ctx-> core.height))
      XtMakeResizeRequest((Widget)ctx, ctx-> core.width, ctx-> core.height, NULL, NULL);
   }

} /* end of OlTextEditResize */
/*
 * IgnorePropertyNotify
 *
 */

static void
IgnorePropertyNotify(w, event, params, num_params)
Widget   w;
XEvent * event;
String * params;
Cardinal num_params;
{


/*
 *
 *           this space intentionally left blank
 *
 */



} /* end of IgnorePropertyNotify */
