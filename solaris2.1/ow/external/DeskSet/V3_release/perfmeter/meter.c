#ifndef lint
static  char sccsid[] = "@(#)meter.c 2.22 92/10/28 Copyright (c) Sun Microsystems Inc." ;
#endif

/*  Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */

#include "meter.h"
#include <sys/time.h>
#include <rpc/rpc.h>
#include <rpcsvc/rstat.h>

#ifndef SVR4
#include <sys/dk.h>
#endif /*!SVR4*/

#include <sys/vmmeter.h>
#include "clockhands.h"
#include "xdefs.h"

#define  NOTIFY_SET_ITIMER_FUNC       (void) notify_set_itimer_func

extern char *mess[] ;          /* Messages. */
extern char *vstrs[] ;         /* Various strings. */

extern struct timeval TIMEOUT ;
extern Data d ;             /* Perfmeter static data. */
extern Vars v ;             /* Perfmeter variables and options. */
extern XVars X ;            /* XView/Xlib specific variables. */


int
getminutedata()
{
  return(SAVE_ACCESS(v->visible, v->saveptr)) ;
}


int
gethourdata()
{
  return(v->meters[v->visible].m_longave) ;
}


/* Get the metered data from the host via RPC and process it to compute the
 * actual values (rates) that perfmeter wants to see.
 */

int *
getdata_time()
{
  register int i, msecs, t, x ;
  enum clnt_stat clnt_stat ;
  int intrs, maxtfer, ppersec, pag, spag, sum, swtchs ;
 
  clnt_stat = clnt_call(d->client, RSTATPROC_STATS, xdr_void, 0,
                        xdr_statstime, (caddr_t)&d->stats_time, TIMEOUT) ;
  if (clnt_stat == RPC_TIMEDOUT) return(NULL) ;
  if (clnt_stat != RPC_SUCCESS)
    {
      if (!v->sick)
        {
          clnt_perror(d->client, vstrs[(int) V_CLNTERR]) ;
          v->sick = 1 ;
        }
      meter_paint() ;
      return(NULL) ;
    }
  if (d->oldtime == (int *) NULL)         /* Allocate memory for structures. */
    {
      d->cpustates = 4 ;                  /* Compatibility with version 3. */
      d->dk_ndrive = 4 ;
      d->oldtime   = (int *) calloc(1, (d->cpustates * sizeof(int))) ;
      d->xfer1     = (int *) calloc(1, (d->dk_ndrive * sizeof(int))) ;
      if ((d->oldtime == NULL) || (d->xfer1 == NULL))
        {
          FPRINTF(stderr, vstrs[(int) V_MALLOC]) ;
          exit(1) ;
        }
    }
  for (i = 0; i < d->cpustates; i++)
    {
      t = d->stats_time.cp_time[i] ;
      d->stats_time.cp_time[i] -= d->oldtime[i] ;
      d->oldtime[i] = t ;
    }

  /* bugid 1105770 - sum only kernel and user  */
  t = d->stats_time.cp_time[0]
    + d->stats_time.cp_time[2] ;
  x = d->stats_time.cp_time[0] 
    + d->stats_time.cp_time[1] 
      + d->stats_time.cp_time[2]
        + d->stats_time.cp_time[3] ;

  if (x <= 0)
    {
      t++ ;
      d->badcnt++ ;
      if (d->badcnt >= TRIES)
        {
          v->sick = 1 ;
          meter_paint() ;
        }
    }
  else if (v->sick)
    {
      d->badcnt = v->sick = 0 ;
      meter_paint() ;
    }
  else d->badcnt = 0 ;

  d->ans[(int) CPU] = (int) ((100 * (double) t) / x ) ;

  GETTIMEOFDAY(&d->tm, (struct timezone *) 0) ;
  msecs = (int) (1000 * ((double) d->tm.tv_sec  - d->oldtm.tv_sec) +
                  (d->tm.tv_usec - d->oldtm.tv_usec) / 1000) ;

/*  Bug #1013912 fix: in the rare occurence that msecs = 0,
 *  reset to msecs = 1 to ensure no "divide by zero" errors later.
 */

  if (msecs == 0) msecs = 1 ;

  sum      = d->stats_time.if_ipackets + d->stats_time.if_opackets ;
  ppersec  = (int) (1000 * ((double) sum - d->total) / msecs) ;
  d->total = sum ;
  d->ans[(int) PKTS] = ppersec ;

  d->ans[(int) COLL] = (int) (FSCALE *
         ((double) d->stats_time.if_collisions - d->totcoll) * 1000 / msecs) ;
  d->totcoll        = d->stats_time.if_collisions ;
  d->ans[(int) ERR] = (int) (FSCALE *
         ((double) d->stats_time.if_ierrors - d->toterr) * 1000 / msecs) ;
  d->toterr         = d->stats_time.if_ierrors ;

  if (!d->getdata_init_done)
    {
      pag    = 0 ;
      spag   = 0 ;
      intrs  = 0 ;
      swtchs = 0 ;
      d->getdata_init_done = 1 ;
    }
  else
    {
      pag    = d->stats_time.v_pgpgout + d->stats_time.v_pgpgin - d->oldp ;
      pag    = 1000 * pag / msecs ;
      spag   = d->stats_time.v_pswpout + d->stats_time.v_pswpin - d->oldsp ;
      spag   = 1000 * spag / msecs ;
      intrs  = d->stats_time.v_intr - d->oldi ;
      intrs  = 1000 * intrs / msecs ;
      swtchs = d->stats_time.v_swtch - d->olds ;
      swtchs = 1000 * swtchs / msecs ;
    }
  d->oldp             = d->stats_time.v_pgpgin + d->stats_time.v_pgpgout ;
  d->oldsp            = d->stats_time.v_pswpin + d->stats_time.v_pswpout ;
  d->oldi             = d->stats_time.v_intr ;
  d->olds             = d->stats_time.v_swtch ;
  d->ans[(int) PAGE]  = pag ;
  d->ans[(int) SWAP]  = spag ;
  d->ans[(int) INTR]  = intrs ;
  d->ans[(int) CNTXT] = swtchs ;
  d->ans[(int) LOAD]  = d->stats_time.avenrun[0] ;
  for (i = 0; i < d->dk_ndrive; i++)
    {
      t = d->stats_time.dk_xfer[i] ;
      d->stats_time.dk_xfer[i] -= d->xfer1[i] ;
      d->xfer1[i] = t ;
    }

/*  Bug #1028570 fix: old code commented out.
 *
 *  maxtfer = stats_time.dk_xfer[0] ;
 *  for (i = 1; i < dk_ndrive; i++)
 *    if (stats_time.dk_xfer[i] > maxtfer)
 *      maxtfer = stats_time.dk_xfer[i] ;
 */

  maxtfer = 0 ;
  for (i = 0; i < d->dk_ndrive; i++)
     maxtfer += d->stats_time.dk_xfer[i] ;

  maxtfer            = (int) (1000 * (double) maxtfer) / msecs ;
  d->ans[(int) DISK] = maxtfer ;
  d->oldtm           = d->tm ;
  return(d->ans) ;
}


int *
getdata_var()
{
  register int i, msecs, t, x ;
  enum clnt_stat clnt_stat ;
  int intrs, maxtfer, pag, ppersec, spag, sum, swtchs ;

  if (d->oldtime == (int *) NULL)
    {
      d->stats_var.dk_xfer.dk_xfer_val = (int *) NULL ;
      d->stats_var.cp_time.cp_time_val = (int *) NULL ;
    }
  clnt_stat = clnt_call(d->client, RSTATPROC_STATS,
                        xdr_void, 0, xdr_statsvar, (caddr_t)&d->stats_var, TIMEOUT) ;
  if (clnt_stat == RPC_TIMEDOUT) return(NULL) ;
  if (clnt_stat != RPC_SUCCESS)
    {
      if (!v->sick)
        {
          clnt_perror(d->client, vstrs[(int) V_CLNTERR]) ;
          v->sick = 1 ;
        }
      meter_paint() ;
      return(NULL) ;
    }
  if (d->oldtime == (int * ) NULL)      /* Allocate memory for structures. */
    {
      d->cpustates = d->stats_var.cp_time.cp_time_len ;
      d->dk_ndrive = d->stats_var.dk_xfer.dk_xfer_len ;
      d->oldtime   = (int *) calloc(1, (d->cpustates * sizeof(int))) ;
      d->xfer1     = (int *) calloc(1, (d->dk_ndrive * sizeof(int))) ;
      if ((d->oldtime == NULL) || (d->xfer1 == NULL))
        {
          FPRINTF(stderr, vstrs[(int) V_MALLOC]) ;
          exit(1) ;
        }
    }

  for (i = 0; i < d->cpustates; i++)
    {
      t = d->stats_var.cp_time.cp_time_val[i] ;
      d->stats_var.cp_time.cp_time_val[i] -= d->oldtime[i] ;
      d->oldtime[i] = t ;
    }

  /* change for Mars -- only sum kernel and user.  See 1105770  */
  t = d->stats_var.cp_time.cp_time_val[0] 
    + d->stats_var.cp_time.cp_time_val[2] ;
  x = d->stats_var.cp_time.cp_time_val[0] 
    + d->stats_var.cp_time.cp_time_val[1] 
      + d->stats_var.cp_time.cp_time_val[2]
	+ d->stats_var.cp_time.cp_time_val[3] ;

  if ( x <= 0)
    {
      t++ ;
      d->badcnt++ ;
      if (d->badcnt >= TRIES)
        {
          v->sick = 1 ;
          meter_paint() ;
        }
    }
  else if (v->sick)
    {
      d->badcnt = v->sick = 0 ;
      meter_paint() ;
    }
  else d->badcnt = 0 ;

  d->ans[(int) CPU] = (int) ((100 * (double) t) / x) ;

  GETTIMEOFDAY(&d->tm, (struct timezone *) 0) ;
  msecs = (int) (1000 * ((double) d->tm.tv_sec - d->oldtm.tv_sec) +
                  (d->tm.tv_usec - d->oldtm.tv_usec) / 1000) ;

/*  Bug #1013912 fix: in the rare occurence that msecs = 0,
 *  reset to msecs = 1 to ensure no "divide by zero" errors later.
 */

  if (msecs == 0) msecs = 1 ;

  sum      = d->stats_var.if_ipackets + d->stats_var.if_opackets ;
  ppersec  = (int) (1000 * ((double) sum - d->total) / msecs) ;
  d->total = sum ;
  d->ans[(int) PKTS] = ppersec ;

  d->ans[(int) COLL] = (int) (FSCALE *
         ((double) d->stats_var.if_collisions - d->totcoll) * 1000 / msecs) ;
  d->totcoll         = d->stats_var.if_collisions ;
  d->ans[(int) ERR]  = (int) (FSCALE *
         ((double) d->stats_var.if_ierrors - d->toterr) * 1000 / msecs) ;
  d->toterr          = d->stats_var.if_ierrors ;

  if (!d->getdata_init_done)
    {
      pag    = 0 ;
      spag   = 0 ;
      intrs  = 0 ;
      swtchs = 0 ;
      d->getdata_init_done = 1 ;
    }
  else
    {
      pag    = d->stats_var.v_pgpgout + d->stats_var.v_pgpgin - d->oldp ;
      pag    = 1000 * pag / msecs ;
      spag   = d->stats_var.v_pswpout + d->stats_var.v_pswpin - d->oldsp ;
      spag   = 1000 * spag / msecs ;
      intrs  = d->stats_var.v_intr - d->oldi ;
      intrs  = 1000 * intrs / msecs ;
      swtchs = d->stats_var.v_swtch - d->olds ;
      swtchs = 1000 * swtchs / msecs ;
    }

  d->oldp             = d->stats_var.v_pgpgin + d->stats_var.v_pgpgout ;
  d->oldsp            = d->stats_var.v_pswpin + d->stats_var.v_pswpout ;
  d->oldi             = d->stats_var.v_intr ;
  d->olds             = d->stats_var.v_swtch ;
  d->ans[(int) PAGE]  = pag ;
  d->ans[(int) SWAP]  = spag ;
  d->ans[(int) INTR]  = intrs ;
  d->ans[(int) CNTXT] = swtchs ;
  d->ans[(int) LOAD]  = d->stats_var.avenrun[0] ;
  for (i = 0; i < d->dk_ndrive; i++)
    {
      t = d->stats_var.dk_xfer.dk_xfer_val[i] ;
      d->stats_var.dk_xfer.dk_xfer_val[i] -= d->xfer1[i] ;
      d->xfer1[i] = t ;
    }

/*  Bug #1028570 fix: old code commented out.
 *
 *  maxtfer = stats_var.dk_xfer.dk_xfer_val[0] ;
 *  for (i = 1; i < dk_ndrive; i++)
 *    if (stats_var.dk_xfer.dk_xfer_val[i] > maxtfer)
 *      maxtfer = stats_var.dk_xfer.dk_xfer_val[i] ;
 */

  maxtfer = d->stats_var.dk_xfer.dk_xfer_val[0] ;
  for (i = 0; i < d->dk_ndrive; i++)
    maxtfer += d->stats_var.dk_xfer.dk_xfer_val[i] ;

  maxtfer            = (int) ((1000 * (double) maxtfer) / msecs) ;
  d->ans[(int) DISK] = maxtfer ;
  d->oldtm           = d->tm ;
  return(d->ans) ;
}


/* Convert raw data into properly scaled and averaged data and save it for
 * later redisplay.
 */

void
updatedata()
{
  int i, *dp, old, tmp ;
  struct meter *mp ;

  if (v->dead) return ;
  if (v->vers == RSTATVERS_VAR) dp = getdata_var() ;
  else                          dp = getdata_time() ;

  if (dp == NULL)
    {
      v->dead = 1 ;
      v->sick = 0 ;
      meter_paint() ;
      keeptrying() ;
      return ;
    }

/*  Don't have to worry about save[old] being -1 the very first time thru,
 *  because we are called before save is initialized to -1.
 */

  old = v->saveptr ;
  if (++v->saveptr == v->maxsave) v->saveptr = 0 ;
  for (i = 0, mp = v->meters ; i < v->length ; i++, mp++, dp++)
    {
      if (*dp < 0)          /* Should print out warning if this happens */
        *dp = 0 ;
      tmp = (v->longexp * SAVE_ACCESS(i, old) +
            (*dp * FSCALE)/mp->m_scale * (FSCALE - v->longexp)) >> FSHIFT ;
      if (tmp < 0)          /* Check for wraparound */
        tmp = mp->m_curmax * FSCALE ;
      SAVE_ACCESS(i, v->saveptr) = tmp ;
      tmp = (v->shortexp * mp->m_longave +
            (*dp * FSCALE/mp->m_scale) * (FSCALE - v->shortexp)) >> FSHIFT ;
      if (tmp < 0)          /* Check for wraparound */
        tmp = mp->m_curmax * FSCALE ;
      mp->m_longave = tmp ;
    }
}


void
meter_update()               /* Update display with current date points. */
{
  v->offset = -1 ;
  if (v->dlen > 1)
    {
      for (v->visible = 0 ; v->visible < MAXMETERS ; v->visible++)
        if (v->meters[v->visible].m_showing)
          {
            v->offset++ ;
            do_update() ;
          }
    }
  else
    { 
      v->offset++ ;
      do_update() ;
    }
  if (v->save_log == TRUE)
    {
      if ((v->scount % v->pagelength) == 0) write_sample_header() ;
      write_sample() ;
      v->scount++ ;
    }
}


int
XOFF()    /* Determine X value based on direction and current offset. */
{
       if (v->direction == VERTICAL) return(0) ;
  else if (v->dtype == DIAL) return(ICONWIDTH * v->offset) ;
  else                       return((v->width + GRAPHGAP) * v->offset) ;
}
 
 
int
YOFF()    /* Determine Y value based on direction and current offset. */
{
       if (v->direction == HORIZONTAL) return(0) ;
  else if (v->dtype == DIAL) return((ICONHEIGHT + v->charheight) * v->offset) ;
  else                       return((v->height + v->charheight) * v->offset) ;
}


void
dead_or_sick(x, y, width, height, color, image)
int x, y, width, height ;
enum col_type color ;
enum image_type image ;
{
  if (v->iscolor) clear_area(x, y, width, height) ;
  draw_image(x, y, width, height, color, (v->iscolor ? GSRC : GOR), image) ;
}


/* Update the display with the current data points.
 * If displaying dials, paint in a new set of hands, otherwise
 * scroll the graph to the left and add the new data point.
 */
  
void
do_update()
{ 
  int minutedata, hourdata, xoff, yoff ;
  struct meter *mp = &(v->meters[v->visible]) ;
  int curmax = mp->m_curmax ;
  
  xoff       = XOFF() ;
  yoff       = YOFF() ;
  minutedata = getminutedata() ;
  hourdata   = gethourdata() ;
  mp->m_val  = curmax * ((double) minutedata / (curmax * FSCALE)) ;
  
/* If data is off scale, increase max, up to limit of maxmax. */
  
  if (!mp->m_resizing)
    {
      if (minutedata > curmax * FSCALE)
        {
          while (curmax * FSCALE < minutedata && 2*curmax <= mp->m_maxmax)
            curmax *= 2 ;
          mp->m_curmax = curmax ;
          mp->m_resizing = 1 ;
          do_paint() ;
          mp->m_resizing = 0 ;
          return ;
        }
    }    

/*  If all data on graph is under 1/3 of max, decrease max, to limit
 *  of minmax.
 */

  if (!mp->m_resizing)
    {
      if (minutedata < curmax * FSCALE / 3) mp->m_undercnt++ ;
      else                                  mp->m_undercnt = 0 ;
      if (mp->m_undercnt >= v->width)
        {
          if (curmax / 2 >= mp->m_minmax)
            {
              mp->m_undercnt = 0 ;
              mp->m_curmax /= 2 ;
              mp->m_resizing = 1 ;
              do_paint() ;
              mp->m_resizing = 0 ;
              return ;
            }
        }    
    }    

  if (v->dtype == DIAL)
    {
      struct hands *hand ;
      int trunc, datatometer ;

      draw_image(xoff, yoff, ICONWIDTH, ICONHEIGHT,
                 (enum col_type) v->visible, GSRC, RSPEEDO) ;
      datatometer = curmax * FSCALE / 30 ;

/* Short hand displays short average */

      trunc = ((hourdata > curmax * FSCALE) ? curmax * FSCALE : hourdata) ;
      hand = &hand_points[(trunc / datatometer + 45) % 60] ;
      draw_line(xoff + hand->x1,     yoff + hand->y1,
                xoff + hand->hour_x, yoff + hand->hour_y,
                set_dial_col(v->visible)) ;
      draw_line(xoff + hand->x2,     yoff + hand->y2,
                xoff + hand->hour_x, yoff + hand->hour_y,
                set_dial_col(v->visible)) ;

/* Long hand displays long average */

      trunc = ((minutedata > curmax*FSCALE) ? curmax*FSCALE : minutedata) ;
      hand = &hand_points[(trunc / datatometer + 45) % 60] ;
      draw_line(xoff + hand->x1,    yoff + hand->y1,
                xoff + hand->min_x, yoff + hand->min_y,
                set_dial_col(v->visible)) ;
      draw_line(xoff + hand->x2,    yoff + hand->y2,
                xoff + hand->min_x, yoff + hand->min_y,
                set_dial_col(v->visible)) ;

      if (v->dead)
        dead_or_sick(xoff, yoff, ICONWIDTH, ICONHEIGHT,
                     (enum col_type) v->visible, DEAD) ;

      if (v->sick)
        dead_or_sick(xoff, yoff, ICONWIDTH, ICONHEIGHT,
                     (enum col_type) v->visible, SICK) ;
    }
  else
    { 
      enum col_type color ;
      int graphdata, val ;

      if (v->dead || v->sick) return ;
      if (!v->width && !v->height) return ;

      graphdata = scaletograph(minutedata) ;
      if (mp->m_lastval == -1) mp->m_lastval = graphdata ;
      shift_left(xoff + BORDER, yoff + BORDER, v->width, v->height) ;
      clear_area(xoff + v->width - 1 + BORDER, yoff + BORDER, 1, v->height) ;
      if (v->solid_graph == LINED)
        draw_line(xoff + v->width - 2 + BORDER, yoff + BORDER + mp->m_lastval,
                  xoff + v->width - 1 + BORDER, yoff + graphdata + BORDER,
                  set_graph_col(v->visible, graphdata)) ;
      else
        { 
          color = set_graph_col(v->visible, graphdata) ;
          draw_line(xoff + v->width - 1 + BORDER, yoff + BORDER + graphdata,
                    xoff + v->width - 1 + BORDER, yoff + BORDER + v->height - 1,                    color) ;
          if (!v->ceiling_solid && color == C_CEILING)
            {
              val = (v->height-1) - ((v->height-1) * mp->m_ceiling) /
                    mp->m_curmax ;
              draw_line(xoff + v->width - 1 + BORDER, yoff + BORDER + val,
                        xoff + v->width - 1 + BORDER,
                        yoff + BORDER + v->height - 1,
                        (enum col_type) v->visible) ;
            }
        }    
      mp->m_lastval = graphdata ;
    }
}


/* Scale data value to graph value. */

int
scaletograph(x)
int x ;
{

  if (x == -1) return(-1) ;        /* To detect end of data */
  if (x > v->meters[v->visible].m_curmax*FSCALE) return(0) ;
  else                              /* Should round */
    return((v->height-1) - (x*(v->height-1)) /
           (FSCALE * v->meters[v->visible].m_curmax)) ;
}


enum col_type
set_graph_col(n, data)
int n, data ;
{
  double val ;

  if (v->meters[n].m_ceiling == -1) return((enum col_type) n) ;
  val = ((double) (v->height-1) - data) *
        v->meters[n].m_curmax / (v->height-1) ;
  if (val > (double) v->meters[n].m_ceiling) return(C_CEILING) ;
  return((enum col_type) n) ;
}


enum col_type
set_dial_col(n)
int n ;
{
  if (v->meters[n].m_ceiling == -1) return((enum col_type) n) ;
  if (v->meters[n].m_val > (double) v->meters[n].m_ceiling) return(C_CEILING) ;
  return((enum col_type) n) ;
}


void
clear_area(x, y, width, height)
int x, y, width, height ;
{
  if (!X->started) return ;
  X->gc_val.foreground = X->backgnd ;
  X->gc_val.function = GXcopy ;
  XChangeGC(X->dpy, X->gc, GCForeground | GCFunction, &X->gc_val) ;
  XFillRectangle(X->dpy, X->wid, X->gc, x, y, width, height) ;
}


void
draw_line(x1, y1, x2, y2, color)
int x1, y1, x2, y2;
enum col_type color ;
{  
  if (!X->started) return ;
  if (v->iscolor == FALSE || color == C_FOREGND)
    X->gc_val.foreground = X->foregnd ;
  else X->gc_val.foreground = X->palette[(int) color] ;

  X->gc_val.function = GXcopy ;
  XChangeGC(X->dpy, X->gc, GCForeground | GCFunction, &X->gc_val) ;
  XDrawLine(X->dpy, X->wid, X->gc, x1, y1, x2, y2) ;
}


/*ARGSUSED*/
Notify_value
meter_itimer_expired(meter, which)
Notify_client meter ;
int which ;
{
  updatedata() ;
  meter_update() ;
  set_timer(v->sampletime) ;
  return(NOTIFY_DONE) ;
}


void
set_timer(n)
int n ;
{
  struct itimerval itimer ;

  itimer = NOTIFY_NO_ITIMER ;
  itimer.it_value.tv_sec = n ;
  NOTIFY_SET_ITIMER_FUNC((Notify_client) &X->meter_client,
                         n > 0 ? (Notify_func) meter_itimer_expired :
                                 NOTIFY_FUNC_NULL,
                         ITIMER_REAL, &itimer, (struct itimerval *) 0) ;
}


void
shift_left(x, y, width, height)   /* Shift window display one pixel left. */
int x, y, width, height ;
{
  if (!X->started) return ;
  XCopyArea(X->dpy, X->wid, X->wid, X->gc, x+1, y, width, height, x, y) ;
}


void
draw_image(x, y, width, height, color, op, image)
int x, y, width, height ;
enum col_type color ;
enum op_type op ;
enum image_type image ;
{
  if (!X->started) return ;
  X->gc_mask = GCFunction | GCStipple | GCForeground |
               GCTileStipXOrigin | GCTileStipYOrigin ;

/*  If this is the DEAD or SICK image, then we only want to display it once,
 *  centralised in the available area.
 */

  if (image == DEAD || image == SICK)
    {
      if (width > ICONWIDTH)
        {
          x     += (width - ICONWIDTH) / 2 ;
          width  = ICONWIDTH ;
        }
      if (height > ICONHEIGHT)
        {
          y     += (height - ICONHEIGHT) / 2 ;
          height = ICONHEIGHT ;
        }
    }

  if (v->iscolor == FALSE || color == C_FOREGND)
    X->gc_val.foreground = X->foregnd ;
  else X->gc_val.foreground = X->palette[(int) color] ;

  X->gc_val.function    = X->opvals[(int) op] ;
  X->gc_val.stipple     = X->images[(int) image] ;
  X->gc_val.ts_x_origin = x ;
  X->gc_val.ts_y_origin = y ;
  XChangeGC(X->dpy, X->ropgc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->wid, X->ropgc, x, y, width, height) ;
}
