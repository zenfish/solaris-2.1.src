#pragma ident	"@(#)TextWrap.c	3.14	92/08/19 lib/libXol SMI"	/* textedit:TextWrap.c 1.6	*/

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

#include <values.h>

#include <Xol/Dynamic.h>
#include <Xol/OpenLookP.h>
#include <Xol/Scrollbar.h>
#include <Xol/TextEdit.h>
#include <Xol/TextEditP.h>
#include <Xol/TextWrap.h>
#include <Xol/Util.h>
#include <Xol/buffutil.h>
#include <Xol/textbuff.h>

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>


static int		is_non_printable_char(int rc);
static _OlNonPrintableCharFunc IsNonPrintableChar = is_non_printable_char;


/*
 * _FirstWrapLine
 *
 * The \fI_FirstWrapLine\fR function returns the first valid wrap location
 * for the given \fIwrapTable\fR.
 *
 * See also:
 *
 * _LastWrapLine(3), _LastDisplayedWrapLine(3)
 *
 * Synopsis:
 *#include <TextWrap.h>
 * ...
 */
extern TextLocation
_FirstWrapLine(wrapTable)
WrapTable * wrapTable;
{
static TextLocation location;
			/* initialized by compiler to zero */
location.line = wrapTable->cur_start;
return (location);
} /* end of _FirstWrapLine */

/*
 * _LastDisplayedWrapLine
 *
 * The \fI_LastDisplayedWrapLine\fR function returns the wrap location
 * corresponding to the first displayed line on the last pane of display
 * given the pane size \fIpage\fR for \fIwrapTable\fR.  
 *
 * See also:
 *
 * _FirstWrapLine(3), _LastWrapLine(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextLocation
_LastDisplayedWrapLine(wrapTable, page)
WrapTable * wrapTable;
int page;
{

return
   (_IncrementWrapLocation(wrapTable, _LastWrapLine(wrapTable), 
                           -(page - 1), _FirstWrapLine(wrapTable), NULL));

} /* end of _LastDisplayedWrapLine */
/*
 * _LastWrapLine
 *
 *
 * The \fI_LastWrapLine\fR function returns the last valid wrap location
 * in \fIwrapTable\fR
 *
 * See also:
 * 
 * _FirstWrapLine(3), _LastDisplayedWrapLine(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextLocation
_LastWrapLine(wrapTable)
WrapTable * wrapTable;
{
static TextLocation location;
WrapContents *      wrc = wrapTable->contents;


location.line   = wrapTable->cur_end;
location.offset = wrc->p[location.line]->used - 1;

return (location);

} /* end of _LastWrapLine */
/*
 * _LineNumberOfWrapLocation
 *
 * The \fI_LineNumberOfWrapLocation\fR function is used to calculate
 * the number of display lines between the first wrap location and
 * the wrap \fIlocation\fR in \fIwrapTable\fR.
 *
 * See also:
 *
 * _NumberOfWrapLines(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern int
_LineNumberOfWrapLocation(wrapTable, location)
WrapTable * wrapTable;
TextLocation location;
{
register int i;
register int cnt = location.offset;
WrapContents *      wrc = wrapTable->contents;

for (i = 0; i < wrapTable->cur_end && i < location.line; i++)
   cnt += wrc->p[i]->used;

return (cnt);

} /* end of _LineNumberOfWrapLocation */
/*
 * _NumberOfWrapLines
 *
 * The \fI_NumberOfWrapLines\fR function is used to calculate the number
 * of display lines in \fIwrapTable\fR.
 *
 * See also:
 *
 * _LineNumberOfWrapLocation(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern int
_NumberOfWrapLines(wrapTable)
WrapTable * wrapTable;
{
register int i;
register int cnt = 0;
WrapContents *      wrc = wrapTable->contents;

for (i = wrapTable->cur_start; i <= wrapTable->cur_end; i++)
   cnt += wrc->p[i]->used;

return (cnt);

} /* end of _NumberOfWrapLines */
/*
 * _UpdateWrapTable
 *
 * The \fI_UpdateWrapTable\fR procedure is used to update the wrap table
 * associated with the TextEdit widget \fIctx\fR for the real lines
 * between \fIstart\fR and \fIend\fR inclusive.
 *
 * See also:
 *
 * _BuildWrapTable(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern void
_UpdateWrapTable(ctx, start, end)
TextEditWidget ctx;
TextLine       start;
TextLine       end;
{
TextEditPart * text       = &ctx-> textedit;
WrapTable *    wrapTable  = text-> wrapTable;
WrapContents * wrc        = wrapTable->contents;
TextBuffer *   textBuffer = text-> textBuffer;
XFontStruct *  fs         = ctx->primitive.font;
TabTable       tabs       = text-> tabs;
OlWrapMode     wrapMode   = text-> wrapMode;
TextLine       i;
TextPosition   j;
int            x          = HGAP(ctx) + PAGE_L_MARGIN(ctx);
int            maxx       = (wrapMode == OL_WRAP_OFF) ? 
                  (LinesInTextBuffer(textBuffer) == 1 ? 0 : text-> maxX) : 
                  PAGE_R_MARGIN(ctx);
int	       old_maxx	  = text->maxX;
char *         p;
TextPosition   pos;
TextPosition   nextpos;
int	       wrap_lns_added  = 0;

for (i = start; i <= end; i++)
   {
   wrc-> p[i] = (WrapLocation *) 
      AllocateBuffer(sizeof(wrc-> p[i]-> p[j]), 1);

   p = GetTextBufferLocation(textBuffer, i, (TextLocation *)NULL);

   if (wrapMode == OL_WRAP_OFF)
      {
      if (0 == wrc-> p[i]-> size)
         GrowBuffer((Buffer *) wrc-> p[i], 1);
      wrc-> p[i]-> p[0] = 0;
      wrc-> p[i]-> used = 1;
      x = _StringWidth(0, p, 0, strlen(p), fs, tabs);
      maxx = MAX(x, maxx);
      wrap_lns_added++;
      }
   else
      {
      for (j = 0, pos = 0; pos != EOF; pos = nextpos, j++)
         {
         if (j == wrc-> p[i]-> size)
            GrowBuffer((Buffer *) wrc-> p[i], 1);

         nextpos = _WrapLine(x, maxx, p, pos, fs, tabs, wrapMode);
         wrc-> p[i]-> p[j] = pos;
         if (nextpos == pos)
            nextpos++;
	 wrap_lns_added++;
         }
      wrc-> p[i]-> used = j;
      }
   }

text-> maxX = maxx;
text-> lineCount += wrap_lns_added; /* _NumberOfWrapLines(wrapTable); */

} /* end of _UpdateWrapTable */

extern Boolean
_UpdateWrapTableAbove(TextEditWidget 	ctx,
		      Boolean		do_double)
{
    TextEditPart * text       = &ctx-> textedit;
    WrapTable *    wrapTable  = text-> wrapTable;
    WrapContents * wrc	      = wrapTable->contents;
    int		   prev_start = wrapTable->cur_start;
    Boolean	   ret_val    = True;

    if (prev_start > 0) {
	int	   start;
	int	   end;

	if (do_double)
	    start = MAX(prev_start - text->linesVisible*2, 0);
	else
	    start = MAX(prev_start - text->linesVisible, 0);
	end   = prev_start - 1;
	wrapTable->cur_start  = start;
	_UpdateWrapTable(ctx, start, end);
	ret_val = False;
    }

    return(ret_val);
}

extern Boolean
_UpdateWrapTableBelow(TextEditWidget	ctx,
		      Boolean		do_double)
{
    TextEditPart * text       = &ctx-> textedit;
    WrapTable *    wrapTable  = text-> wrapTable;
    WrapContents * wrc	      = wrapTable->contents;
    int            num_lines  = wrc->used;
    int		   prev_end   = wrapTable->cur_end;
    Boolean	   ret_val    = True;

    if (prev_end+1 < num_lines) {
	int 	   start;
	int	   end;

	start = prev_end+1;
	if (do_double)
	    end   = MIN(prev_end + text->linesVisible*2, num_lines - 1);
	else
	    end   = MIN(prev_end + text->linesVisible, num_lines - 1);
	wrapTable->cur_end   = end;
	_UpdateWrapTable(ctx, start, end);
	ret_val = False;
    }
    return(ret_val);
}

static Boolean
_BackgroundUpdateWrapTable(XtPointer client_data)
{
    TextEditWidget ctx = (TextEditWidget) client_data;
    TextEditPart * text       = &ctx-> textedit;
    WrapTable *    wrapTable  = text-> wrapTable;
    WrapContents * wrc	      = wrapTable->contents;
    int            num_lines  = wrc->used;
    int		   prev_end   = wrapTable->cur_end;
    Boolean	   ret_val;

    ret_val  = _UpdateWrapTableAbove(ctx, !(prev_end+1 < num_lines));
    ret_val &= _UpdateWrapTableBelow(ctx, ret_val);
    if (ret_val == True)
	text->wrap_work_proc_id = (XtWorkProcId) NULL;
    return(ret_val);
}

/*
 * _BuildWrapTable
 *
 * The \fI_BuildWrapTable\fR procedure is used to totally construct the
 * wrap table for the TextEdit widget \fIctx\fR.
 *
 * See also:
 *
 * _UpdateWrapTable(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern void
_BuildWrapTable(ctx)
TextEditWidget ctx;
{
TextEditPart * text       = &ctx-> textedit;
WrapTable *    wrapTable  = text-> wrapTable;
TextBuffer *   textBuffer = text-> textBuffer;
WrapContents * wrc;
TextLine       i;
int            space_needed;
int            num_lines;

if (wrapTable != (WrapTable *)NULL)
    if (!wrapTable->build_wrap || text->prev_width == ctx->core.width)
	return;
num_lines = LinesInTextBuffer(textBuffer);

if (wrapTable != NULL)
   {
   wrc = wrapTable->contents;
   for (i = wrapTable->cur_start; i <= wrapTable->cur_end; i++)
       FreeBuffer((Buffer *) wrc->p[i]);
   space_needed = num_lines + 1 - wrc-> size;
   if (space_needed != 0)
      GrowBuffer((Buffer *) wrapTable->contents, space_needed);
   }
else
   {
   wrapTable = text->wrapTable = (WrapTable *)XtMalloc(sizeof(WrapTable));
   wrapTable->ctx = ctx;
   wrapTable->build_wrap = TRUE;
   wrc = text->wrapTable->contents = 
      (WrapContents *) AllocateBuffer(sizeof(wrc->p[0]), 
				      num_lines + 1);
   }

i = wrc->used = num_lines;
text-> maxX = 0;
text->linesVisible = PAGE_LINE_HT(ctx);
text->charsVisible = PAGEWID(ctx) / text->charWidth;
{
    int visline	= text->displayLocation.line;
    int start;
    int end;
	
    start = MAX(-text->linesVisible + visline, 0);
    end   = MIN(visline + text->linesVisible - 1, num_lines - 1);

    wrapTable->cur_start = start;
    wrapTable->cur_end   = end;
    text->lineCount      = 0;
    _UpdateWrapTable(ctx, start, end);
    if (text->wrap_work_proc_id != (XtWorkProcId) NULL)
	XtRemoveWorkProc(text->wrap_work_proc_id);
    text->wrap_work_proc_id = XtAppAddWorkProc(
					       XtWidgetToApplicationContext((Widget) ctx),
					       _BackgroundUpdateWrapTable, (XtPointer) ctx);
}
wrc-> p[i] = (WrapLocation *) AllocateBuffer(sizeof(wrc->p[i]->p[0]), 1);
wrc->p[i]->used = 0;
text->prev_width = ctx->core.width;
} /* end of _BuildWrapTable */
/*
 * _GetNextWrappedLine
 *
 * The \fI_GetNextWrappedLine\fR function is used to retrieve the string
 * stored in the TextBuffer \fItextBuffer\fR at the \fIlocation\fR of
 * the \fIwrapTable\fR.  The function returns the pointer to the string
 * and increments the wrap location for use in subsequent calls to
 * retrieve the next wrap line.
 *
 * Synopsis:
 * 
 *#include <TextWrap.h>
 * ...
 */

extern char *
_GetNextWrappedLine(textBuffer, wrapTable, location)
TextBuffer * textBuffer;
WrapTable * wrapTable;
TextLocation * location;
{
WrapContents*		wrc = wrapTable->contents;
char * p = GetTextBufferLocation(textBuffer, location-> line, NULL);

if (p != NULL)
   {
   p = &p[wrc-> p[location-> line]-> p[location-> offset]];
   if (++location-> offset == wrc-> p[location-> line]-> used)
      {
      location-> line++;
      location-> offset = 0;
      }
   }

return (p);

} /* end of GetNextWrappedLine */
/*
 * _IncrementWrapLocation
 *
 * The \fI_IncrementWrapLocation\fR function is used to calculate the
 * wrap location in the \fIwrapTable\fR which is offset \fIn\fR lines
 * from the \fIcurrent\fR wrap location.  This calculation is governed
 * by the \fIlimit\fR location.  The routine reports the actual number
 * of wrap lines between \fIcurrent\fR and the return location in
 * the \fIreallines\fR return value.
 *
 * See also:
 *
 * _MoveToWrapLocation(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextLocation
_IncrementWrapLocation(wrapTable, current, n, limit, reallines)
WrapTable *  wrapTable;
TextLocation current;
int          n;
TextLocation limit;
int *        reallines;
{
register int i;
Boolean      more_lines   = TRUE;
Boolean	     wrap_updated = FALSE;

if (n < 0)
   {
   TextLocation    top_line = _FirstWrapLine(wrapTable);
   
   if (current.line < top_line.line)
       if (top_line.line > 0) {
	   _UpdateWrapTableAbove(wrapTable->ctx, True);
	   top_line = _FirstWrapLine(wrapTable);
	   wrap_updated = TRUE;
       } else
	   more_lines = FALSE;

   if (more_lines)
       for (i = 0; !SameTextLocation(current, limit) && i > n; i--) {
	   if (--current.offset < 0)
	       {
		   if (--current.line < top_line.line)
		       if (top_line.line > 0) {
			   _UpdateWrapTableAbove(wrapTable->ctx, True);
			   top_line = _FirstWrapLine(wrapTable);
			   wrap_updated = TRUE;
		       } else {
			   current.line++;
			   current.offset++;
			   break;
		       }
		   current.offset = wrapTable->contents->p[current.line]
			                                       ->used-1;
	       }
       }
   }
else
   if (n > 0)
      {
	TextLocation    bot_line = _LastWrapLine(wrapTable);

	if (current.line > bot_line.line)
	    if (bot_line.line+1 < wrapTable->contents->used) {
		_UpdateWrapTableBelow(wrapTable->ctx, True);
		bot_line = _LastWrapLine(wrapTable);
		wrap_updated = TRUE;
	    } else
		more_lines = FALSE;

	if (more_lines)
	    for (i = 0; !SameTextLocation(current, limit) && i < n; i++) {
		if (++current.offset >
		    wrapTable->contents->p[current.line]-> used - 1)
	        {
		    if (++current.line > bot_line.line)
			if (bot_line.line+1 < wrapTable->contents->used) {
			    _UpdateWrapTableBelow(wrapTable->ctx, True);
			    bot_line = _LastWrapLine(wrapTable);
			    wrap_updated = TRUE;
			} else {
			    current.line--;
			    current.offset--;
			    break;
			}
		    current.offset = 0;
		}
	    }
      }
   else
      i = 0;

if (reallines != NULL)
   *reallines = i;
if (wrap_updated)
    (void) _BGDisplayChange(wrapTable->ctx);

return (current);

} /* end of _IncrementWrapLocation */
/*
 * _MoveToWrapLocation
 *
 * The \fI_MoveToWrapLocation\fR function is used to calculate the number
 * of display lines between \fIcurrent\fR and \fIlimit\fR in the
 * \fIwrapTable\fR.  This value is returned in the \fIreallines\fR
 * return parameter.
 *
 * See also:
 *
 * _IncrementWrapLocation(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */
 
extern TextLocation
_MoveToWrapLocation(wrapTable, current, limit, reallines)
WrapTable *  wrapTable;
TextLocation current;
TextLocation limit;
int *        reallines;
{
register int	i;
Boolean		more_lines = TRUE;
Boolean		wrap_updated = FALSE;

if (current.line == limit.line)
   if (current.offset == limit.offset)
      i = 0;
   else
      i = limit.offset - current.offset;
else
   if (current.line < limit.line)
      {
      TextLocation    bot_line = _LastWrapLine(wrapTable);

      if (current.line > bot_line.line)
	  if (bot_line.line+1 < wrapTable->contents->used) {
	      _UpdateWrapTableBelow(wrapTable->ctx, True);
	      bot_line = _LastWrapLine(wrapTable);
	      wrap_updated = TRUE;
	  } else
	      more_lines = FALSE;
      if (more_lines)
	  for (i = 0; !SameTextLocation(current, limit); i++) {
	      if (++current.offset > wrapTable->contents->p[current.line]-> used - 1)
	      {
		  if (++current.line > bot_line.line)
		      if (bot_line.line+1 < wrapTable->contents->used) {
			  _UpdateWrapTableBelow(wrapTable->ctx, True);
			  bot_line = _LastWrapLine(wrapTable);
			  wrap_updated = TRUE;
		      } else {
			  current.line--;
			  current.offset--;
			  break;
		      }
		  current.offset = 0;
	      }
	  }
      }
   else
      {
      TextLocation    top_line = _FirstWrapLine(wrapTable);
	
      if (current.line < top_line.line)
	  if (top_line.line > 0) {
	      _UpdateWrapTableAbove(wrapTable->ctx, True);
	      top_line = _FirstWrapLine(wrapTable);
	      wrap_updated = TRUE;
	  } else
	      more_lines = FALSE;
      if (more_lines)
	  for (i = 0; !SameTextLocation(current, limit); i--) {
	      if (--current.offset < 0)
              {
		  if (--current.offset < 0) {
		      if (--current.line < top_line.line)
			  if (top_line.line > 0) {
			      _UpdateWrapTableAbove(wrapTable->ctx, True);
			      top_line = _FirstWrapLine(wrapTable);
			      wrap_updated = TRUE;
			  } else {
			      current.line++;
			      current.offset++;
			      break;
			  }
		      current.offset = wrapTable->contents->p[current.line]-> used - 1;
		  }
	      }
	  }
  }


if (reallines != NULL)
   *reallines = i;
if (wrap_updated)
    (void) _BGDisplayChange(wrapTable->ctx);

return (current);

} /* end of _MoveToWrapLocation */
/*
 * _PositionOfWrapLocation
 *
 * The \fI_PositionOfWrapLocation\fR function is used to convert a
 * \fIlocation\fR in \fIwrapTable\fR to a TextPosition in \fItextBuffer\fR.
 *
 * See also:
 *
 * _LocationOfWrapLocation(3), _WrapLocationOfPosition(3), et al
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextPosition
_PositionOfWrapLocation(textBuffer, wrapTable, location)
TextBuffer * textBuffer;
WrapTable *  wrapTable;
TextLocation location;
{

location = _LocationOfWrapLocation(wrapTable, location);

return (PositionOfLocation(textBuffer, location));

} /* end of _PositionOfWrapLocation */
/*
 * _LocationOfWrapLocation
 *
 * The \fI_LocationOfWrapLocation\fR function is used to convert a
 * \fIlocation\fR in \fIwrapTable\fR to a Location.
 *
 * See also:
 *
 * _PositionOfWrapLocation(3), et al
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextLocation
_LocationOfWrapLocation(wrapTable, location)
WrapTable *  wrapTable;
TextLocation location;
{

location.offset = wrapTable->contents->p[location.line]-> p[location.offset];

return(location);

} /* end of _LocationOfWrapLocation */
/*
 * _WrapLocationOfPosition
 *
 * The \fI_WrapLocationOfPosition\fR function is used to convert a
 * \fIposition\fR in \fItextBuffer\fR to a wrap location in \fIwrapTable\fR.
 *
 * See also:
 *
 * _LocationOfWrapLocation(3), _PositionOfWrapLocation(3), et al
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextLocation
_WrapLocationOfPosition(textBuffer, wrapTable, position)
TextBuffer * textBuffer;
WrapTable *  wrapTable;
TextPosition position;
{

return
   (_WrapLocationOfLocation(wrapTable, LocationOfPosition(textBuffer, position)));

} /* end of _WrapLocationOfPosition */
/*
 * _WrapLocationOfLocation
 *
 * The \fI_WrapLocationOfLocation\fR function is used to convert a
 * \fIlocation\fR to a wrap location in \fIwrapTable\fR.
 *
 * See also:
 *
 * _LocationOfWrapLocation(3), _PositionOfWrapLocation(3), et al
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextLocation
_WrapLocationOfLocation(wrapTable, location)
WrapTable *  wrapTable;
TextLocation location;
{
register int i;

for (i = 0; i < wrapTable->contents->p[location.line]-> used; i++)
   if (wrapTable->contents->p[location.line]-> p[i] > location.offset)
      break;

location.offset = i - 1;

return (location);

} /* end of _WrapLocationOfLocation */
/*
 * _WrapLineOffset
 *
 * The \fI_WrapLineOffset\fR function decodes the TextPosition of a 
 * line in \fIwrapTable\fR at \fIlocation\fR.
 *
 * See also:
 *
 * _WrapLineLength(3), _WrapLineEnd(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 *
 */

extern TextPosition
_WrapLineOffset(wrapTable, location)
WrapTable *  wrapTable;
TextLocation location;
{

return (wrapTable->contents->p[location.line]-> p[location.offset]);

} /* end of _WrapLineOffset */
/*
 * _WrapLineLength
 *
 * The \fI_WrapLineLength\fR function calculates the length of a 
 * \fItextBuffer\fR line in \fIwrapTable\fR at \fIlocation\fR.
 *
 * See also:
 *
 * _WrapLineOffset(3), _WrapLineEnd(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextPosition
_WrapLineLength(textBuffer, wrapTable, location)
TextBuffer * textBuffer;
WrapTable *  wrapTable;
TextLocation location;
{

return (1 + 
        _WrapLineEnd(textBuffer, wrapTable, location) - 
        _WrapLineOffset(wrapTable, location));

} /* end of _WrapLineLength */
/*
 * _WrapLineEnd
 *
 * The \fI_WrapLineEnd\fR function calculates the last TextPosition in a 
 * \fItextBuffer\fRline in \fIwrapTable\fR at \fIlocation\fR.
 *
 * See also:
 *
 * _WrapLineOffset(3), _WrapLineLength(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextPosition
_WrapLineEnd(textBuffer, wrapTable, location)
TextBuffer * textBuffer;
WrapTable *  wrapTable;
TextLocation location;
{

return (((wrapTable->contents->p[location.line]-> used - 1) == location.offset) ?
     LastCharacterInTextBufferLine(textBuffer, location.line) :
     wrapTable->contents->p[location.line]-> p[location.offset + 1] - 1);

} /* end of _WrapLineEnd */
/*
 * _StringOffsetAndPosition
 *
 * The \fI_StringOffsetAndPosition\fR procedure is used to calculate the
 * character offset and x location ...
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern void
_StringOffsetAndPosition(s, start, end, fs, tabs, minx, retx, reti)
char *         s;
TextPosition   start;
TextPosition   end;
XFontStruct *  fs;
TabTable       tabs;
int            minx;
int *          retx;
TextPosition * reti;
{
int            x;
char *         p;
char *         q;
int            min      = fs-> min_char_or_byte2;
int            max      = fs-> max_char_or_byte2;
XCharStruct *  per_char = fs-> per_char;
int            maxwidth = fs-> max_bounds.width;
int            c;

for (x = 0, p = &s[start], q = &s[end]; x < minx && p < q; p++)
   x += ((c = *p) == '\t') ? 
      _NextTabFrom(x, fs, tabs, maxwidth) : 
      _CharWidth(c, fs, per_char, min, max, maxwidth);
   
*retx = x - minx;
*reti = start + p - s;

} /* end of _StringOffsetAndPosition */
/*
 * _StringWidth
 *
 * The \fI_StringWidth\fR function calculates the length in pixels
 * of the string \fIs\fR between \fIstart\fR end \fIend\fR using the
 * XFontstruct pointer \fIfs\fR and TabTable \fItabs\fR.
 *
 * See also:
 * 
 * _CharWidth(3), _NextTabFrom(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern int
_StringWidth(x, s, start, end, fs, tabs)
int           x;
char *        s;
TextPosition  start;
TextPosition  end;
XFontStruct * fs;
TabTable      tabs;
{
char *        p;
char *        q;
int           min      = fs-> min_char_or_byte2;
int           max      = fs-> max_char_or_byte2;
XCharStruct * per_char = fs-> per_char;
int           maxwidth = fs-> max_bounds.width;
int           c;

for (p = &s[start], q = &s[end]; p <= q; p++)
   x += ((c = *p) == '\t') ? 
      _NextTabFrom(x, fs, tabs, maxwidth) : 
      _CharWidth(c, fs, per_char, min, max, maxwidth);

return (x);

} /* end of _StringWidth */
/*
 * _CharWidth
 *
 * The \fI_CharWidth\fR function is used to calculate the width of the
 * character \fIc\fR using the XFontStruct information pointed to by \fIfs\fR,
 * \fIper_char\fR, \fImin\fR, \fImax\fR, and \fImaxwidth\fR metrics.
 *
 * See also:
 *
 * _StringWidth(3), _NextTabFrom(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern int
_CharWidth(ic, fs, per_char, min, max, maxwidth)
int           ic;
XFontStruct * fs;
XCharStruct * per_char;
int           min;
int           max;
int           maxwidth;
{
int           nonPrintable;
int           width;
unsigned char c = (unsigned char)ic;

#define NULL_IS_ZERO_WIDTH
if (c == '\0') 
#ifdef NULL_IS_ZERO_WIDTH
   return (0);
#else
   c = ' ';
#endif

nonPrintable = (*IsNonPrintableChar)(c);   
if (nonPrintable)
   c += '@';

if (per_char && min <= (unsigned int)c && (unsigned int)c <= max)
   width = per_char[c - min].width;
else
   width = maxwidth;

if (nonPrintable) {
    unsigned char hat;

    hat = '^';
    if (per_char && min <= (unsigned int)hat && (unsigned int)hat <= max)
       width += per_char[hat - min].width;
    else
       width += maxwidth;
}

return (width);

} /* end of _CharWidth */
/*
 * _NextTabFrom
 *
 * The \fI_NextTabFrom\fR function is used to calculate the position of the
 * next tab from a gixen \fIx\fR pixel using the XFontStruct pointer \fIfs\fR
 * and TabTable \fItabs\fR.
 *
 * See also:
 *
 * _StringWidth(3), _CharWidth(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern int
_NextTabFrom(x, fs, tabs, maxwidth)
int           x;
XFontStruct * fs;
TabTable      tabs;
int           maxwidth;
{
while(tabs != NULL && *tabs != 0 && (int)(*tabs) <= x)
   tabs++;

if (tabs == NULL || *tabs == 0)
   x = ((x / (8 * maxwidth) + 1) * 8 * maxwidth) - x;
else
   x = *tabs - x;

return (x);

} /* end of _NextTabFrom */
/*
 * _DrawWrapLine
 *
 * The \fI_DrawWrapLine\fR function performs the actual drawing of the text.
 *
 * See also:
 *
 * _WrapLine(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern void
_DrawWrapLine(
	      int           x,
	      int           startx,
	      int           maxx,
	      char *        p,
	      TextPosition  offset,
	      TextPosition  len,
	      XFontStruct * fs,
	      TabTable      tabs,
	      OlWrapMode    mode,
	      Display *     dpy,
	      Window        win,
	      GC            normal,
	      GC            select,
	      int           y,
	      int           ascent,
	      int           fontht,
	      TextPosition  current,
	      TextPosition  start,
	      TextPosition  end,
	      Pixel         bg,
	      Pixel         fg,
	      int           xoffset,
	      Boolean	      sensitive)
{
/* }page break{ */
char *        wordstart  = &p[offset];
char *        wordend    = wordstart - 1;
char *        maxp       = &p[len - 1];
int           wordstartx = x;
int           width      = 0;
int           gctype     = (start != end && start < current && current <= end);
int           recttop    = y - ascent;
int           min        = fs-> min_char_or_byte2;
int           max        = fs-> max_char_or_byte2;
XCharStruct * per_char   = fs-> per_char;
int           maxwidth   = fs-> max_bounds.width;
int           c;
int           (*drawFunc)();

drawFunc = (sensitive ? XDrawImageString : XDrawString);

if (wordstartx > startx)
   {
   width = wordstartx - startx;
   if (gctype)
      XFillRectangle(dpy, win, normal, startx, recttop, width, fontht);
   else
      XFillRectangle(dpy, win, select, startx, recttop, width, fontht);
   width = 0;
   }

for (p = wordstart; p <= maxp && x < maxx; wordend = p++, current++)
   {
   if (start != end && (start == current || current == end))
      {
      if (start == current)
         start = -1;
      else
         end = -1;
      if (wordend >= wordstart)
         (*drawFunc)(dpy, win, gctype ? select:normal, wordstartx, y, 
                          wordstart, wordend - wordstart + 1);
      wordstartx = x;
      wordstart = p;
      gctype = (end != -1);
      p--; 
      current--;
      }
   else
      {
      switch(*p)
         {
         case '\t':
            width = _NextTabFrom(x - startx - xoffset, fs, tabs, maxwidth);
            if (wordend >= wordstart)
               (*drawFunc)(dpy, win, gctype ? select:normal, wordstartx, y,
                                wordstart, wordend - wordstart + 1);
            XFillRectangle
               (dpy, win, gctype ? normal:select, x, recttop, width, fontht);
            wordstartx = x + width;
            wordstart = p + 1;
            break;
         case '\0':
            width = maxx;
            break;
         default:
            width = _CharWidth(*p, fs, per_char, min, max, maxwidth);
	    if ((*IsNonPrintableChar)(*p))
               {
               char buffer[2];
               buffer[0] = '^';
               buffer[1] = *p + '@';
              
               if (wordend >= wordstart)
                  (*drawFunc)(dpy, win, gctype ? select:normal, 
                     wordstartx, y, wordstart, wordend - wordstart + 1);
               (*drawFunc)(dpy, win, gctype ? select:normal, 
                  x, y, buffer, 2);
               wordstartx = x + width;
               wordstart = p + 1;
               }
         }
      x += width;
      }
   }

if (x > maxx)
   {
   x -= width;
   wordend--;
   }

if ((width = wordend - wordstart + 1) > 0)
   (*drawFunc)
      (dpy, win, gctype ? select:normal, wordstartx, y, wordstart, width);

if ((width = maxx - (x = MAX(x, startx))) > 0)
   if (gctype)
      {
      XSetTSOrigin(dpy, normal, xoffset, 0);
      XSetFillStyle(dpy, normal, FillStippled);
      XFillRectangle(dpy, win, normal, x, recttop, width, fontht);
      XSetFillStyle(dpy, normal, FillSolid);
      }
   else
      {
      XFillRectangle(dpy, win, select, x, recttop, width, fontht);
      }

} /* end of DrawWrapLine */
/*
 * _WrapLine
 *
 * The \fI_WrapLine\fR function calculates the next wrap position offset 
 * in the string \fIp\fR from the given \fIoffset\fR.  The calculation
 * begins from the \fIx\fR pixel through the \fImaxx\fR pixel and uses
 * the XFontstruct pointer \fIfs\fR and TabTable \fItabs\fR.  The type
 * of wrap to be performed is specified in \fImode\fR.
 *
 * See also:
 *
 * _DrawWrapLine(3)
 *
 * Synopsis:
 *
 *#include <TextWrap.h>
 * ...
 */

extern TextPosition
_WrapLine(x, maxx, p , offset, fs, tabs, mode)
int           x;
int           maxx;
char *        p;
TextPosition  offset;
XFontStruct * fs;
TabTable      tabs; 
OlWrapMode    mode;
{
int           startx    = x;
char *        wordend   = &p[offset];
char *        savep;
int           min       = fs-> min_char_or_byte2;
int           max       = fs-> max_char_or_byte2;
XCharStruct * per_char  = fs-> per_char;
int           maxwidth  = fs-> max_bounds.width;
int           c;

for (savep = p = wordend; x <= maxx && *p; p++)
   {
   switch(*p)
      {
      case '\t':
         wordend = p;
         x += _NextTabFrom(x - startx, fs, tabs, maxwidth);
         break;
      case ' ':
         wordend = p;
      default:
         x += _CharWidth(*p, fs, per_char, min, max, maxwidth);
         break;
      }
   }

if (x > maxx || *p)
   if (mode == OL_WRAP_WHITE_SPACE && wordend != savep)
      offset += ((wordend - savep) + 1);
   else
      offset += (p - savep - 1);
else
   offset = -1;

return(offset);

} /* end of _WrapLine */

/*
 * OlTextEditSetNonPrintableCharFunc
 *
 * The \fIOlTextEditSetNonPrintableCharFunc\fR procedure provides the 
 * capability to replace the non_printable char definition function used by the 
 * TextEdit Utilities.  This function is called as:~
 *
 * .so CWstart
 * 	(*non_printable_char_definition)(c);
 * .so CWend
 *
 * The function is responsible for returning non-zero if the character
 * c is considered a non_printable character and zero
 * otherwise.
 *
 * Calling this function with NULL reinstates the default non_printable
 * character definition
 * which allows the ISO-Latin definition of non-printable.
 *
 * Synopsis:
 *
 * #include <TextEdit.h>
 *  ...
 */
void
OlTextEditSetNonPrintableCharFunc(non_printable_char_func)
_OlNonPrintableCharFunc non_printable_char_func;
{

	IsNonPrintableChar = non_printable_char_func ?
		non_printable_char_func : is_non_printable_char;

} /* end of OlTextEditSetNonPrintableCharFunc */


/*
 * is_non_printable_char
 */
static int
is_non_printable_char(int rc)
{
	unsigned char		c = (unsigned char) rc;
	int			retval = (0 < c && c < 040 || 0177 < c && 
					c < 0240);

	return (retval);

} /* end of is_non_printable_char */

/*
 * Function to increment/decrement wrap location using text position
 * offset instead of number of wrap lines. This has been added for uniform
 * scrolling even when wrapTable is partially computed.
 */
extern TextLocation
_IncrementWrapLocByTextDelta(TextEditWidget	ctx,
			     TextLocation	current,
			     int *		text_delta,
			     int *		reallines,
			     Boolean		atleast_1line)
{
    TextEditPart * text            = &ctx->textedit;
    WrapTable *    wrapTable       = text->wrapTable;
    WrapContents * wrc             = wrapTable->contents;
    TextBuffer *   textBuffer      = text->textBuffer;
    int		   n		   = 0;
    int		   line_chars;
    int		   i		   = 0;
    Boolean	   more_lines	   = TRUE;
    Boolean	   wrap_updated    = FALSE;

#ifdef DEBUG    
    fprintf(stderr, "Input delta: %d\n", *text_delta);
#endif	/* DEBUG */
    
    if (*text_delta < 0) {
	TextLocation	top_line = _FirstWrapLine(wrapTable);
	int		chars_decr;

	if (current.line < top_line.line)
	    if (top_line.line > 0) {
		_UpdateWrapTableAbove(ctx, True);
		top_line = _FirstWrapLine(wrapTable);
		wrap_updated = TRUE;
	    } else
		more_lines = FALSE;
	if (more_lines)
	    do {
		line_chars = wrc->p[current.line]->p[current.offset];
		if (--current.offset < 0) {
		    if (!atleast_1line && (n-line_chars) < *text_delta) {
			current.offset++;
			break;
		    }
		    n             -= line_chars;
		    if (--current.line < top_line.line)
			if (top_line.line > 0) {
			    _UpdateWrapTableAbove(ctx, True);
			    top_line = _FirstWrapLine(wrapTable);
			    wrap_updated = TRUE;
			} else {
			    current.line++;
			    current.offset++;
			    break;
			}
		    current.offset = wrc->p[current.line]->used - 1;
		    line_chars = LastCharacterInTextBufferLine(textBuffer,
					   current.line) + 1;
		}
		chars_decr  = line_chars -
		    wrc->p[current.line]->p[current.offset];
		if (!atleast_1line && (n - chars_decr) < *text_delta) {
		    break;
		}
		n          -= chars_decr;
		line_chars  = wrc->p[current.line]->p[current.offset];
		i--;
	    } while (n > *text_delta);

    } else if (*text_delta > 0) {
	TextLocation	bot_line = _LastWrapLine(wrapTable);
	int		old_offs = 0;
	int		chars_incr;
	
	if (current.line > bot_line.line)
	    if (bot_line.line+1 < wrc->used) {
		_UpdateWrapTableBelow(ctx, True);
		bot_line = _LastWrapLine(wrapTable);
		wrap_updated = TRUE;
	    } else
		more_lines = FALSE;
	if (more_lines) {
	    line_chars = LastCharacterInTextBufferLine(textBuffer,
					   current.line) + 1;
	    if (current.offset > 0) {
		line_chars -= wrc->p[current.line]->p[current.offset];
		old_offs    = wrc->p[current.line]->p[current.offset];
	    }
	    do {
		if (++current.offset >
		    wrapTable->contents->p[current.line]->used - 1)
		{
		    if (!atleast_1line && (n + line_chars) > *text_delta) {
			current.offset--;
			break;
		    }
		    old_offs       = 0;
		    n             += line_chars;
		    if (++current.line > bot_line.line)
			if (bot_line.line+1 < wrc->used) {
			    _UpdateWrapTableBelow(ctx, True);
			    bot_line = _LastWrapLine(wrapTable);
			    wrap_updated = TRUE;
			} else {
			    current.line--;
			    current.offset--;
			    break;
			}
		    current.offset = 0;
		    line_chars = LastCharacterInTextBufferLine(textBuffer,
						   current.line) + 1;
		} else {
		    chars_incr  = wrc->p[current.line]->p[current.offset]
			- old_offs;
		    old_offs    = wrc->p[current.line]->p[current.offset];
		    if (!atleast_1line && n + (chars_incr) > *text_delta) {
			current.offset--;
			break;
		    }
		    n          += chars_incr;
		    line_chars -= chars_incr;
		}
		i++;
	    } while (n < *text_delta);
	}
    }
    *text_delta = n;
    if (reallines != (int *) NULL)
	*reallines = i;
    if (wrap_updated)
	(void) _BGDisplayChange(ctx);
#ifdef DEBUG
    fprintf(stderr, "Output delta: %d\n", *text_delta);
#endif	/* DEBUG */
    return(current);
}
