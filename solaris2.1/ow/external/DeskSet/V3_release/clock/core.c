#ifndef lint
static char sccsid[]="@(#)core.c	1.8 10 Dec 1991 Copyright 1988-1990 Sun Microsystem, Inc." ;
#endif

/*  The DeskSet clock     (core routines).
 *
 *  Copyright (c) 1988-1990  Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in posesion of this copy.
 *
 *  RESTRICTED RIGHTS LEGEND:  Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */

#include <stdio.h>
#include <sys/time.h>
#include <math.h>
#include "clock.h"
#include "xdefs.h"

extern char *hrstrs[] ;     /* Hours. */
extern Clock clk ;
extern Options options ;
extern ClockDisplay display ;
extern ClockXlib cX ;

Notify_value timer_expired P((Notify_value, int)) ;


void
paint_dig_seconds()
{
  char secs[3] ;
  int x ;

  if (display->y <= 0) return ;

  x = display->x + (5 * (MIN_FONT_WIDTH + MIN_FONT_SPACE) * display->scale) ;
  SPRINTF(secs, "%02d", clk->secs) ;
  if (SECONDS_ON(options))
    xtext(SFONT, x, display->y + display->fheight[(int) SFONT], secs) ;
  if (options->digtype == HOURS12)
    xtext(SFONT, x, display->y + (2 * display->fheight[(int) SFONT]),
          (clk->hours < 12) ? hrstrs[(int) H_AM] : hrstrs[(int) H_PM]) ;
}


void
paint_clock(ftype)
Face ftype ;
{
  if (options->schoice == CS_NONE) get_time() ;
  if (clk->tm->tm_min != clk->mins || clk->tm->tm_hour != clk->hours)
    {

/* If this is a new hour value, then run hourly command (if set). */

      if (clk->tm->tm_hour != clk->hours && !clk->tm->tm_min)
        if (options->hcmd != NULL) run_command(options->hcmd) ;

/*  If this is the alarm time, then run the alarm command (if set),
 *  depending upon the alarm setting and the presence of an alarm command.
 */

      if (options->ahrval != -1  && clk->tm->tm_hour == options->ahrval &&
          options->aminval != -1 && clk->tm->tm_min  == options->aminval)
        if (options->achoice != A_NONE)
          if (options->acmd != NULL)
            {
              run_command(options->acmd) ;
              if (options->achoice == A_ONCE)
                {
                  options->achoice = A_NONE ;    /* Turn off alarm. */
                  set_option_values() ;
                }
            }
          else beep() ;
 
      clk->mins  = clk->tm->tm_min ;
      clk->hours = clk->tm->tm_hour ;
      clk->secs  = clk->tm->tm_sec ;
      handle_repaint(ftype) ;
    }
  else if (SECONDS_ON(options))
    {
      clk->secs = clk->tm->tm_sec ;
      if (ftype == DIGITAL) paint_dig_seconds() ;
      else
        { 
          erase_second_hand() ;
          paint_second_hand() ;
        }
    }
}


void
handle_time(ftype)
Face ftype ;
{
       if (options->schoice == CS_NONE)  paint_clock(ftype) ;
  else if (options->schoice == CS_START) paint_stopwatch(ftype) ;
  else handle_repaint(ftype) ;
}


/*ARGSUSED*/
Notify_value
timer_expired(me, which)
Notify_value me ;
int which ;
{
  handle_time(options->face) ;
  return(NOTIFY_DONE) ;
}


void
xline(dtype, svtype, op, x1, y1, x2, y2)
enum drawing_type dtype ;
enum sv_type svtype ;
enum op_type op ;
int x1, y1, x2, y2 ;
{
  GC gc ;

       if (dtype == CLOCK_IMAGE) gc = cX->svlinegc ;
  else if (svtype == CLOCK_ICON) gc = cX->iconlinegc ;
  else                           gc = cX->linegc ;
  XSetFunction(cX->dpy, gc, cX->opvals[(int) op]) ;
  XDrawLine(cX->dpy, cX->xid[(int) svtype], gc, x1, y1, x2, y2) ;
}


void
xtext(ftype, x, y, str)
enum font_type ftype ;
int x, y ;
char *str ;
{
#ifdef OW_I18N
	XFontSet fontset;
	Xv_Font pf;
#endif
  cX->gc_mask = GCFunction | GCFont ;
  cX->gc_val.function = GXcopy ;
  cX->gc_val.font = cX->font[(int) ftype]->fid ;
  XChangeGC(cX->dpy, cX->gc, cX->gc_mask, &cX->gc_val) ;
#ifdef OW_I18N
  pf = (Xv_Font) xv_find(cX->frame, FONT,
		FONT_FAMILY, FONT_FAMILY_SANS_SERIF,
		FONT_SCALE, WIN_SCALE_SMALL,
		0);
  fontset = (XFontSet) xv_get(pf, FONT_SET_ID);
  XmbDrawImageString(cX->dpy, cX->xid[(int) CLOCK_WIN], fontset, cX->gc,
		x, y, str, strlen(str));
#else
  XDrawImageString(cX->dpy, cX->xid[(int) CLOCK_WIN], cX->gc,
                   x, y, str, strlen(str)) ;
#endif
}


void
get_time()       /* Get the current time, or increment if testing. */
{
  int clock ;

  if (options->testing)
    {
      if (clk->tm == NULL)
        {
          clock = time((time_t *) 0) ;    /* Get local time from kernel. */
          clk->tm = localtime((time_t *) &clock) ;
        }
      if (++(clk->tm->tm_min) > MAXMINVAL)      /* Increment local time. */
        {
          clk->tm->tm_min = 0 ;
          if (++(clk->tm->tm_hour) > MAXHRVAL) clk->tm->tm_hour = 0 ;
        }
    }    
  else
    { 
      clock = time((time_t *) 0) ;
      clk->tm = localtime((time_t *) &clock) ;
    }
}


int
rotx(x, y, r, th)                       /* th is in degrees */
int x, y ;
int r, th ;
{
  float th1 ;

  th1 = (th * 2.0 * PI) / 360.0 ;
  return((int) ((x - r) * cos(th1) - (y - r) * sin(th1) + r)) ;
}


int
roty(x, y, r, th)                       /* th is in degrees */
int x, y ;
int r, th ;
{
  float th1 ;

  th1 = (th * 2.0 * PI) / 360.0 ;
  return((int) ((x - r) * sin(th1) + (y - r) * cos(th1) + r)) ;
}


void
paint_second_hand()
{
  enum sv_type svtype ;
  int x, y, diameter, radius, fromrim, angle, height, width ;

  if (!SECONDS_ON(options)) return ;
  angle = clk->secs * 6 ;

  if (options->face == ICON_ANALOG)
    {
      if (!options->use_wincol) svtype = ICONHANDSPR ;
      else                      svtype = CLOCK_ICON ;
      width = height = diameter = 64 ;
    }
  else
    { 
      svtype   = CLOCK_WIN ;
      width    = clk->width ;
      height   = clk->cheight ;
      diameter = display->hands_width ;
    }
  radius  = diameter / 2 ;
  fromrim = (FROMRIM * diameter) / 128 ;
  x = rotx(radius, fromrim, radius, angle) ;
  y = roty(radius, fromrim, radius, angle) ;
 
/* Cache new second, then paint. */
 
  display->secondhand.lastSecX = width / 2 ;
  display->secondhand.lastSecY = height / 2 ;
  display->secondhand.lastSecX1 = display->centerX + x ;
  display->secondhand.lastSecY1 = display->centerY + y ;

  if (options->face == ICON_ANALOG && !options->use_wincol)
    {
      xline(CLOCK_IMAGE, svtype, GXOR, width / 2, height / 2,
            display->centerX + x, display->centerY + y) ;
      ximage(SURFACE, CLOCK_ICON, 0, 0, 64, 64, GSRC, ICONHANDSPR) ;
    }
  else
    xline(SURFACE, svtype, GXOR,
          width / 2, height / 2, display->centerX + x, display->centerY + y) ;
}


void
erase_second_hand()
{
  enum sv_type svtype ;
  int x1, y1, x2, y2 ;

  if (options->face == ICON_ANALOG)
    {
      if (!options->use_wincol) svtype = ICONHANDSPR ;
      else                      svtype = CLOCK_ICON ;
    }
  else svtype = CLOCK_WIN ;

/* Burn the last displayed second hand off */

  x1 = display->secondhand.lastSecX ;
  y1 = display->secondhand.lastSecY ;
  x2 = display->secondhand.lastSecX1 ;
  y2 = display->secondhand.lastSecY1 ;
  if (x1 != -1)
    xline((options->face == ICON_ANALOG &&
          !options->use_wincol) ? CLOCK_IMAGE : SURFACE,
            svtype, GXOR, x1, y1, x2, y2) ;
}
