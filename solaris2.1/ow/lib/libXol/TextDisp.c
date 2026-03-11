#pragma ident	"@(#)TextDisp.c	3.12	92/08/19 lib/libXol SMI"	/* textedit:TextDisp.c 1.14	*/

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


#include <string.h>

#include <X11/IntrinsicP.h>

#include <Xol/Dynamic.h>
#include <Xol/OpenLookP.h>
#include <Xol/Scrollbar.h>
#include <Xol/TextDisp.h>
#include <Xol/TextEPos.h>
#include <Xol/TextEditP.h>
#include <Xol/TextUtil.h>
#include <Xol/TextWrap.h>
#include <Xol/Util.h>
#include <Xol/buffutil.h>
#include <Xol/memutil.h>
#include <Xol/strutil.h>
#include <Xol/textbuff.h>		/* must follow IntrinsicP.h */


#define HAS_FOCUS(w)	(((TextEditWidget)(w))->primitive.has_focus)
#define ACTIVE_CARET(w) (HAS_FOCUS(w) && ((((TextEditWidget)(w))->textedit.editMode == OL_TEXT_EDIT)))

static void         CalculateDisplayTable();
static XRectangle * CalculateRectangle();
static void         _BlinkCursor();

/*
 * CalculateDisplayTable
 *
 */

static void
CalculateDisplayTable(ctx)
	TextEditWidget ctx;
{
TextEditPart * text       = &(ctx-> textedit);
WrapTable *    wrapTable  = text-> wrapTable;
TextBuffer *   textBuffer = text-> textBuffer;

DisplayTable * DT;
char *         p;
register int   i;
TextLocation   wrapline;

if (text-> DT == NULL || text-> DTsize < text-> linesVisible)
   {
   if (text-> DTsize == 0)
      {
      text-> DT = (DisplayTable *)
         MALLOC(sizeof(DisplayTable) * text-> linesVisible);
      }
   else
      {
      text-> DT = (DisplayTable *)
         REALLOC(text-> DT, sizeof(DisplayTable) * text-> linesVisible);
      }
   }

DT = text-> DT;

for (i = 0; i < text-> DTsize; i++)
   if (DT[i].p)
      FREE(DT[i].p);

text-> DTsize = text-> linesVisible;

wrapline = _WrapLocationOfLocation(wrapTable, text-> displayLocation);

for (i = 0; i < text-> linesVisible; i++)
   {
   DT[i].wraploc = wrapline;
   if ((p = _GetNextWrappedLine(textBuffer, wrapTable, &wrapline)) == NULL)
      {
      for (; i < text-> linesVisible; i++)
         {
         DT[i].used = 
         DT[i].wraploc.line = DT[i].wraploc.offset = 0;
         DT[i].p = NULL;
         }
      }
   else
      {
      DT[i].used = _WrapLineLength(textBuffer, wrapTable, DT[i].wraploc);
      DT[i].p = memcpy(MALLOC(DT[i].used + 1), p, DT[i].used);
      DT[i].p[DT[i].used] = '\0';
      }
   }

} /* end of CalculateDisplayTable */
/*
 * CalculateRectangle
 *
 */

static XRectangle *
CalculateRectangle(ctx)
	TextEditWidget ctx;
{
TextEditPart * text       = &(ctx-> textedit);
WrapTable *    wrapTable  = text-> wrapTable;
TextBuffer *   textBuffer = text-> textBuffer;
XFontStruct *  fs         = ctx->primitive.font;
TabTable       tabs       = text-> tabs;
int fontht                = text-> lineHeight;

DisplayTable * DT;
char *         p;
register int   i;
TextLocation   wrapline;
int            y;
int            n;
int            m;
int            x;

static XRectangle rect;

if ((DT = text-> DT) == NULL)
   {
   rect.x      = 0;
   rect.y      = 0;
   rect.width  = ctx-> core.width;
   rect.height = ctx-> core.height;
   CalculateDisplayTable(ctx);
   }
else
   {
   rect.x      = 0;
   rect.y      = 0;
   rect.width  = 0;
   rect.height = 0;

   wrapline = _WrapLocationOfLocation(wrapTable, text-> displayLocation);

   y = PAGE_T_MARGIN(ctx);

   for (i = 0; i < text-> linesVisible; i++)
      {
      DT[i].wraploc = wrapline;
      if ((p = _GetNextWrappedLine(textBuffer, wrapTable, &wrapline)) == NULL)
         {
         rect.x = 0;
         rect.width = ctx-> core.width;
         if (rect.y == 0)
            rect.y = y /* REMOVE - fontht*/;
         for (; i < text-> linesVisible; i++)
            {
            DT[i].used = 0;
            DT[i].wraploc.line = DT[i].wraploc.offset = 0;
            if (DT[i].p)
               {
               FREE(DT[i].p);
               DT[i].p = NULL;
               }
            }
         rect.height = PAGE_B_MARGIN(ctx) - rect.y;
         }
      else
         {
         n = _WrapLineLength(textBuffer, wrapTable, DT[i].wraploc);
         if (DT[i].p == (char *)NULL ||
             (m = strnmch(DT[i].p, p, MAX(n, DT[i].used) - 1)) != -1)
/*
      if ((m = strmch(DT[i].p, p)) != -1)
*/
            {
            if (rect.y != 0)
               {
               rect.height = y - rect.y + fontht;
               rect.x = 0;
               rect.width = ctx-> core.width;
               }
            else
               {
               rect.y = y;
               rect.height = fontht;
               x = _StringWidth(0, p, 0, m - 1, fs, tabs) + text-> xOffset;
               rect.x = x + PAGE_L_MARGIN(ctx);
               rect.width = ctx-> core.width - rect.x;
               }
            DT[i].used = n;
            if (DT[i].p)
               FREE(DT[i].p);
            DT[i].p = memcpy(MALLOC(DT[i].used + 1), p, DT[i].used);
            DT[i].p[DT[i].used] = '\0';
            }
         }
      y += fontht;
      }
   }

return (&rect);

} /* end of CalculateRectangle */
/*
 * _DisplayText
 *
 */

extern void
_DisplayText(ctx, rect)
	TextEditWidget ctx;
	XRectangle *   rect;
{
TextEditPart *  text       = &(ctx-> textedit);
XFontStruct *   fs         = ctx->primitive.font;
WrapTable *     wrapTable  = text-> wrapTable;
TextBuffer *    textBuffer = text-> textBuffer;
int             ascent     = ASCENT(ctx);
int             fontht     = text-> lineHeight;
TabTable        tabs       = text-> tabs;
DisplayTable *  DT;
int             start;
int             end;
int             selectStart;
int             selectEnd;
Boolean         sensitive;
register int    i;
register int    y;
register char * p;
TextLocation    insline;
TextLocation    prevline;
int             diff;
TextPosition    wrappos;
TextPosition    len;
GC              normalgc  = text-> gc;
GC              selectgc  = text-> invgc;
TextPosition    offset;
int             x;
int             r;

OlTextMarginCallData margin_call_data;

#ifdef DEBUG
fprintf(stderr,"pageht = %d lineht = %d lineVisible = %d\n",
        PAGEHT(ctx), text-> lineHeight, text-> linesVisible);
#endif

if (!text-> updateState || text-> linesVisible < 1 || 
				!XtIsRealized((Widget)ctx)) 
   return;

if (rect-> width == 0 || rect-> height == 0)
   {
   margin_call_data.hint = OL_MARGIN_CALCULATED;
   rect = CalculateRectangle(ctx);
   }
else
   {
   margin_call_data.hint = OL_MARGIN_EXPOSED;
   CalculateDisplayTable(ctx);
   }
margin_call_data.rect = rect;


#ifdef DEBUG
(void) fprintf(stderr,"rect: %d,%d %dx%d fontht = %d tmargin = %d\n", 
   rect-> x, rect-> y, rect-> width, rect-> height, fontht, PAGE_T_MARGIN(ctx));
#endif

start = rect-> y - PAGE_T_MARGIN(ctx);
end   = start + rect-> height;

start = MAX(0, start) / fontht;
start = MIN(start, (text-> linesVisible - 1));

end   = MAX(0, end) / fontht;
end   = MIN(end, (text-> linesVisible - 1));
#ifdef DEBUG
(void)fprintf(stderr, "new: Start = %d end = %d vis = %d\n", 
              start, end, text-> linesVisible);
#endif

_TurnTextCursorOff(ctx);

XSetClipRectangles(XtDisplay(ctx), normalgc, 0, 0, rect, 1, Unsorted);
XSetClipRectangles(XtDisplay(ctx), selectgc, 0, 0, rect, 1, Unsorted);

DT = text-> DT;

/* Compute cursor position, only if you need to */
if (text->cursorLocation.line >= wrapTable->cur_start &&
    text->cursorLocation.line <= wrapTable->cur_end)
{
    insline = _WrapLocationOfLocation(wrapTable, text-> cursorLocation);
    (void) _MoveToWrapLocation(wrapTable, DT[0].wraploc, insline, &r);
}

if (DT[start].p != NULL) {
wrappos = _PositionOfWrapLocation(textBuffer, wrapTable, DT[start].wraploc);

if (XtIsSensitive((Widget)ctx)) {
	selectStart = text->selectStart;
	selectEnd = text->selectEnd;
	sensitive = True;
}
else {
	selectStart = selectEnd = 0;
	sensitive = False;
}

for (i = start, y = (i * fontht) + ascent + PAGE_T_MARGIN(ctx); 
     i <= end; 
     i++, y += fontht)
   {
   len = DT[i].used;
   p   = DT[i].p;

   if (p == NULL)
      {
      XClearArea(XtDisplay(ctx), XtWindow(ctx), PAGE_L_MARGIN(ctx), y - ascent, 
         PAGEWID(ctx), PAGE_B_MARGIN(ctx) - (y - ascent), False);
      break;
      }

   _StringOffsetAndPosition(p, 0, len, fs, tabs, -text-> xOffset, &x, &offset);
   _DrawWrapLine(PAGE_L_MARGIN(ctx) + x, PAGE_L_MARGIN(ctx),
                PAGE_R_MARGIN(ctx),
                p, offset, len, 
                fs, tabs, text-> wrapMode, XtDisplay(ctx), XtWindow(ctx), 
                normalgc, selectgc, y, ascent, fontht,
                wrappos + offset, selectStart, selectEnd,
                ctx-> core.background_pixel, ctx-> primitive.font_color,
		text-> xOffset, sensitive);
   wrappos += len;
   }
} else {
    int y = (start * fontht) + ascent + PAGE_T_MARGIN(ctx);
    XClearArea(XtDisplay(ctx), XtWindow(ctx), PAGE_L_MARGIN(ctx), y - ascent, 
	       PAGEWID(ctx), PAGE_B_MARGIN(ctx) - (y - ascent), False);
    
}
XSetClipMask(XtDisplay(ctx), normalgc, None);
XSetClipMask(XtDisplay(ctx), selectgc, None);

XtCallCallbacks((Widget)ctx, XtNmargin, &margin_call_data);
/* margin was here!! */

/* Draw text cursor only if you have to */
if (text->cursorLocation.line >= wrapTable->cur_start &&
    text->cursorLocation.line <= wrapTable->cur_end)
{
    (void) _DrawTextCursor
	(ctx, r, insline, text-> cursorLocation.offset, ACTIVE_CARET(ctx));
}

} /* end of _DisplayText */
/*
 * _ChangeTextCursor
 *
 */

extern void
_ChangeTextCursor(ctx)
	TextEditWidget ctx;
{
TextEditPart * text      = &ctx-> textedit;

#if (1)
TextCursor *   tcp  = text-> CursorP;
if (text-> cursor_state == OlCursorOn || text-> cursor_state == OlCursorBlinkOff)
   {
   if (ACTIVE_CARET(ctx))
      {
#ifdef DEBUG_CURSOR
fprintf(stderr,"%s %d %s %d\n", __FILE__, __LINE__, "in to out", text-> cursor_state);
#endif
      if (text-> cursor_state == OlCursorOn)
      XCopyArea(XtDisplay(ctx), text-> CursorOut, XtWindow(ctx), text-> insgc,
         0, 0, tcp-> width, tcp-> height, 
         text-> cursor_x - tcp-> xoffset, text-> cursor_y - tcp-> baseline);
      XCopyArea(XtDisplay(ctx), text-> CursorIn, XtWindow(ctx), text-> insgc,
         0, 0, tcp-> width, tcp-> height, 
         text-> cursor_x - tcp-> xoffset, text-> cursor_y - tcp-> baseline);
      }
   else
      {
#ifdef DEBUG_CURSOR
fprintf(stderr,"%s %d %s %d\n", __FILE__, __LINE__, "out to in", text-> cursor_state);
#endif
      if (text-> cursor_state == OlCursorOn)
      XCopyArea(XtDisplay(ctx), text-> CursorIn, XtWindow(ctx), text-> insgc,
         0, 0, tcp-> width, tcp-> height, 
         text-> cursor_x - tcp-> xoffset, text-> cursor_y - tcp-> baseline);
      XCopyArea(XtDisplay(ctx), text-> CursorOut, XtWindow(ctx), text-> insgc,
         0, 0, tcp-> width, tcp-> height, 
         text-> cursor_x - tcp-> xoffset, text-> cursor_y - tcp-> baseline);
      }
   text-> cursor_state = OlCursorOn;
   }
#else
WrapTable *    wrapTable = text-> wrapTable;
TextLocation   currentIP;
TextLocation   currentDP;
TextLocation   wrapline;
TextLocation   insline;
int            r;

currentIP = text-> cursorLocation;
currentDP = text-> displayLocation;

wrapline = _WrapLocationOfLocation(wrapTable, currentDP);
insline  = _WrapLocationOfLocation(wrapTable, currentIP);
(void) _MoveToWrapLocation(wrapTable, wrapline, insline, &r);

(void) _DrawTextCursor(ctx, r, insline, currentIP.offset, ACTIVE_CARET(ctx));
(void) _DrawTextCursor(ctx, r, insline, currentIP.offset, !ACTIVE_CARET(ctx));
#endif

if (text-> blink_timer != NULL)
   {
   XtRemoveTimeOut(text-> blink_timer);
   text-> blink_timer = NULL;
   }
if (text-> blinkRate != 0L)
   if (ACTIVE_CARET(ctx) /* && text-> cursor_state == OlCursorOn */)
      text-> blink_timer = XtAppAddTimeOut(
				XtWidgetToApplicationContext((Widget)ctx),
				text-> blinkRate, _BlinkCursor, ctx);

} /* end of _ChangeTextCursor */
/*
 * _BlinkCursor
 *
 */

static void
_BlinkCursor(client_data, id)
	XtPointer        client_data;
	XtIntervalId * id;
{
TextEditWidget ctx     = (TextEditWidget)client_data;
TextEditPart * text    = &ctx-> textedit;
TextCursor *   tcp     = text-> CursorP;
int x                  = text-> cursor_x;
int y                  = text-> cursor_y;
Display *      display = XtDisplay(ctx);
Window         window  = XtWindow(ctx);
long           rate    = text-> blinkRate;
XEvent         expose_event;

if (XCheckWindowEvent(display, window, ExposureMask, &expose_event))
   XPutBackEvent(display, &expose_event);
else
   {
   if (text-> cursor_state == OlCursorOn &&
       PAGE_L_MARGIN(ctx) <= x && x <= PAGE_R_MARGIN(ctx) &&
       text-> shouldBlink == TRUE)
      {
#ifdef DEBUG_CURSOR
fprintf(stderr,"%s %d %s\n", __FILE__, __LINE__, "blink off");
#endif
      XCopyArea(display, text-> CursorIn, window, text-> insgc, 
         0, 0, tcp-> width, tcp-> height, 
         x - tcp-> xoffset, y - tcp-> baseline);
      text-> cursor_state = OlCursorBlinkOff;
      XFlush(display);
      }
   else
      if (text-> cursor_state == OlCursorBlinkOff &&
          PAGE_L_MARGIN(ctx) <= x && x <= PAGE_R_MARGIN(ctx) &&
          text-> shouldBlink == TRUE)
         {
#ifdef DEBUG_CURSOR
fprintf(stderr,"%s %d %s\n", __FILE__, __LINE__, "blink on");
#endif
         XCopyArea(display, text-> CursorIn, window, text-> insgc, 
            0, 0, tcp-> width, tcp-> height, 
            x - tcp-> xoffset, y - tcp-> baseline);
         text-> cursor_state = OlCursorOn;
         XFlush(display);
         rate = rate / 2;
         }
   }

text-> blink_timer = XtAppAddTimeOut(XtWidgetToApplicationContext((Widget)ctx),
				     rate, _BlinkCursor, (XtPointer)ctx);

} /* end of _BlinkCursor */
/*
 * _DrawTextCursor
 *
 */

extern int
_DrawTextCursor(ctx, r, line, offset, flag)
	TextEditWidget ctx;
	int            r;
	TextLocation   line;
	TextPosition   offset;
	int            flag;
{
TextEditPart * text          = &(ctx-> textedit);
XFontStruct *  fs            = ctx->primitive.font;
WrapTable *    wrapTable     = text-> wrapTable;
TextBuffer *   textBuffer    = text-> textBuffer;
int            fontht        = text-> lineHeight;
TabTable       tabs          = text-> tabs;
TextCursor *   tcp           = text-> CursorP;
int            x;
int            y;
char *         p;
int            retval        = 0;

if (r >= 0 && r < LINES_VISIBLE(ctx))
   {
   y = PAGE_T_MARGIN(ctx) + ASCENT(ctx) + r * fontht;
   p = GetTextBufferLocation(textBuffer, line.line, NULL);
   x = _StringWidth(0, p, _WrapLineOffset(wrapTable, line), offset - 1, fs, tabs)
       + PAGE_L_MARGIN(ctx) + text-> xOffset;

   if (text-> updateState && 
       text-> selectMode != 6 	&&
       text-> selectMode != 8 	&&
       text-> selectMode != 9 	&&
       text-> selectMode != 65 	&&
       text-> selectMode != 85 	&&
       text-> selectMode != 95 	&&
       text-> cursor_visible &&
       (x >= (int)PAGE_L_MARGIN(ctx)) && (x <= PAGE_R_MARGIN(ctx)))
      {
#ifdef DEBUG_CURSOR
fprintf(stderr,"%s %d %s\n", __FILE__, __LINE__, "draw it");
#endif
      if (flag)
         XCopyArea(XtDisplay(ctx), text-> CursorIn, XtWindow(ctx), 
                   text-> insgc, 0, 0, tcp-> width, tcp-> height, 
                   x - tcp-> xoffset, y - tcp-> baseline);
      else
         XCopyArea(XtDisplay(ctx), text-> CursorOut, XtWindow(ctx), 
                   text-> insgc, 0, 0, tcp-> width, tcp-> height, 
                   x - tcp-> xoffset, y - tcp-> baseline);
      text-> cursor_state = OlCursorOn;
      }
   else
      text-> cursor_state = OlCursorOff;
   text-> cursor_x = x;
   text-> cursor_y = y;
   retval = 1;
   }
else
   text-> cursor_state = OlCursorOff;

#if (0)
if (text-> blink_timer != NULL)
   {
   XtRemoveTimeOut(text-> blink_timer);
   text-> blink_timer = NULL;
   }
if (text-> blinkRate != 0L)
   if (flag && text-> cursor_state == OlCursorOn)
      text-> blink_timer = XtAppAddTimeOut(
				XtWidgetToApplicationContext((Widget)ctx),
					text-> blinkRate, _BlinkCursor, ctx);
#endif

return (retval);

} /* end of _DrawTextCursor */
/*
 * _TurnTextCursorOff
 *
 */

extern void
_TurnTextCursorOff(ctx)
	TextEditWidget ctx;
{
TextEditPart * text = &ctx-> textedit;
TextCursor *   tcp  = text-> CursorP;

if (text-> updateState && text-> cursor_state == OlCursorOn)
   {
#ifdef DEBUG_CURSOR
fprintf(stderr,"%s %d %s\n", __FILE__, __LINE__, "turn off");
#endif
   if (ACTIVE_CARET(ctx))
      XCopyArea(XtDisplay(ctx), text-> CursorIn, XtWindow(ctx), text-> insgc,
         0, 0, tcp-> width, tcp-> height, 
         text-> cursor_x - tcp-> xoffset, text-> cursor_y - tcp-> baseline);
   else
      XCopyArea(XtDisplay(ctx), text-> CursorOut, XtWindow(ctx), text-> insgc,
         0, 0, tcp-> width, tcp-> height, 
         text-> cursor_x - tcp-> xoffset, text-> cursor_y - tcp-> baseline);
   text-> cursor_state = OlCursorOff;
   }

#if (0)
if (text-> blink_timer != NULL)
   {
   XtRemoveTimeOut(text-> blink_timer);
   text-> blink_timer = NULL;
   }
#endif

} /* end of _TurnTextCursorOff */
/*
 * _CreateTextCursors
 *
 */

extern void
_CreateTextCursors(ctx)
	TextEditWidget ctx;
{
TextEditPart * text   = &ctx-> textedit;
int            fontht = FONTHT(ctx);
TextCursor *   tcp;
register int   i;
#define char _OlReadOnlyBitmapType
#include <smallIn.h>
#include <smallOut.h>
#include <mediumIn.h>
#include <mediumOut.h>
#include <largeIn.h>
#include <largeOut.h>
#include <hugeIn.h>
#include <hugeOut.h>
#undef char

static TextCursor TextCursors[] =
   {
   { 8,  
     smallIn_width,  smallIn_height, smallIn_x_hot, smallIn_y_hot, 
     smallIn_bits, smallOut_bits },
   { 18,  
     mediumIn_width,  mediumIn_height, mediumIn_x_hot, mediumIn_y_hot, 
     mediumIn_bits, mediumOut_bits },
   { 24, 
     largeIn_width,  largeIn_height, largeIn_x_hot, largeIn_y_hot, 
     largeIn_bits, largeOut_bits },
   {  0,
     hugeIn_width,  hugeIn_height, hugeIn_x_hot, hugeIn_y_hot, 
     hugeIn_bits, hugeOut_bits },
   };

if (text-> CursorIn != (Pixmap)0)
   {
   XFreePixmap(XtDisplay(ctx), text-> CursorIn);
   XFreePixmap(XtDisplay(ctx), text-> CursorOut);
   }

for (i = 0; TextCursors[i].limit != 0; i++)
   if (fontht <= TextCursors[i].limit)
      break;

tcp = text-> CursorP = &TextCursors[i];

text-> CursorIn  = XCreatePixmapFromBitmapData(XtDisplay(ctx),
                 RootWindowOfScreen(XtScreen(ctx)),
                 (char *)tcp-> inbits, tcp-> width, tcp-> height, 
                 ctx->primitive.input_focus_color ^ ctx-> core.background_pixel, (Pixel)0, 
                 ctx-> core.depth);
text-> CursorOut = XCreatePixmapFromBitmapData(XtDisplay(ctx),
                 RootWindowOfScreen(XtScreen(ctx)),
                 (char *)tcp-> outbits, tcp-> width, tcp-> height, 
                 ctx->primitive.input_focus_color ^ ctx-> core.background_pixel, (Pixel)0, 
                 ctx-> core.depth);

} /* end of _CreateTextCursors */

void _MakeTextCursorVisible(TextEditWidget ctx)
{
TextEditPart * text = &ctx-> textedit;
TextCursor *   tcp  = text-> CursorP;
 
	if(text->cursor_state != OlCursorOff)
                return;
 
	if(ACTIVE_CARET(ctx))
        	XCopyArea(XtDisplay(ctx), text-> CursorIn,
                                XtWindow(ctx), text-> insgc,
                                0, 0, tcp-> width, tcp-> height,
                                text-> cursor_x - tcp-> xoffset,
                                text-> cursor_y - tcp-> baseline);
	else
        	XCopyArea(XtDisplay(ctx), text-> CursorOut,
                                XtWindow(ctx), text-> insgc,
                                0, 0, tcp-> width, tcp-> height,
                                text-> cursor_x - tcp-> xoffset,
                                text-> cursor_y - tcp-> baseline);

        if (text-> blink_timer != NULL) {
                XtRemoveTimeOut(text-> blink_timer);
                text-> blink_timer = NULL;
        }

	if(ACTIVE_CARET(ctx))
        	if (text-> blinkRate != 0L)
               	 text-> blink_timer = XtAppAddTimeOut(
                                XtWidgetToApplicationContext((Widget)ctx),
                                text-> blinkRate, _BlinkCursor, ctx);

        text->cursor_visible = True;
        text->cursor_state = OlCursorOn;
}

void _TurnCursorBlinkOn(TextEditWidget ctx)
 {
 TextEditPart * text = &ctx-> textedit;
 TextCursor *   tcp  = text->CursorP;
 
         if (text->blink_timer != NULL) {
                 XtRemoveTimeOut(text->blink_timer);
                 text->blink_timer = NULL;
         }
 
 	if(ACTIVE_CARET(ctx))
         	if (text->blinkRate != 0L)
                	 text->blink_timer = XtAppAddTimeOut(
                                 XtWidgetToApplicationContext((Widget)ctx),
                                 text->blinkRate, _BlinkCursor, ctx);
}
