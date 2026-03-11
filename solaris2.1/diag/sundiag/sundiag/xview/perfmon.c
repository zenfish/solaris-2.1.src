#ifndef lint
static  char sccsid[] = "@(#)perfmon.c 1.20 92/10/23 Copyright Sun Micro";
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

static char *ident[] = {
"@(#) Copyright (c) 1987, 1988, Sun Microsystems, Inc. All Rights Reserved.\n", 
"Sun considers its source code as an unpublished, proprietary\n",
"trade secret, and it is available only under strict license\n",
"provisions.  This copyright notice is placed here only to protect\n",
"Sun in the event the source is deemed a published work.  Dissassembly,\n",
"decompilation, or other means of reducing the object code to human\n",
"readable form is prohibited by the license agreement under which\n",
"this code is provided to the user or company in possession of this copy.\n",
"\n",
"RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the \n",
"Government is subject to restrictions as set forth in subparagraph \n",
"(c)(1)(ii) of the Rights in Technical Data and Computer Software \n",
"clause at DFARS 52.227-7013 and in similar clauses in the FAR and \n",
"NASA FAR Supplement.\n",
} ;
/*  This code was lifted from the DeskSet perfmeter and then modified to
 *  run on a canvas subwindow in SunDiag.
 */
#include <stdio.h>
#ifdef   SVR4
#include <string.h>
#include <signal.h>
#else
#include <strings.h>
#endif   SVR4
#include <sys/time.h>
#include <sys/param.h>
#include <rpc/rpc.h>
#include <rpcsvc/rstat.h>
#include <sys/socket.h>
#ifdef SVR4
#include <netinet/in.h>
#else  SVR4
#include <sys/dk.h>
#endif SVR4
#include <sys/resource.h>
#include <netdb.h>
#include <sys/vmmeter.h>
#include <sys/wait.h>

#include <xview/xview.h>
#include <xview/cms.h>
#include <X11/Xlib.h>
#include "perfmon_meter.h"
#include "sundiag.h"

#undef WEXITSTATUS 		/* 2.0 Notifier already defines this */
#undef WTERMSIG 		/* 2.0 Notifier already defines this */
#undef WSTOPSIG 		/* 2.0 Notifier already defines this */

#define  NOTIFY_INTERPOSE_EVENT_FUNC  (void) notify_interpose_event_func
#define  NOTIFY_SET_ITIMER_FUNC       (void) notify_set_itimer_func
#define  WIN_GETSIZE                  (void) win_getsize
#define  XV_SET                       (void) xv_set

#define  DEFFONT  "fixed"         /* Default font name. */
#ifdef SVR4
#ifdef  min
#undef  min
#endif  min
#define min(a, b)       ((a) < (b) ? (a) : (b))
#define	UDPMSGSIZE	8800	/* rpc imposed limit on udp msg size */
#endif SVR4

struct timeval TIMEOUT = { 120, 0 } ;

struct meter meters_init[] = {
/* name    maxmax  minmax  curmax  scale  lastval showing resizing */
{ "cpu",     100,    100,    100,    1,      -1,     0,      0 },
{ "pkts",  MAXINT,    32,     32,    1,      -1,     0,      0 },
{ "page",  MAXINT,    16,     16,    1,      -1,     0,      0 },
{ "swap",  MAXINT,     4,      4,    1,      -1,     0,      0 },
{ "intr",  MAXINT,   100,    100,    1,      -1,     0,      0 },
{ "disk",  MAXINT,    40,     40,    1,      -1,     0,      0 },
{ "cntxt", MAXINT,    64,     64,    1,      -1,     0,      0 },
{ "load",  MAXINT,     4,      4, FSCALE,    -1,     0,      0 },
{ "colls", MAXINT,     4,      4, FSCALE,    -1,     0,      0 },
{ "errs",  MAXINT,     4,      4, FSCALE,    -1,     0,      0 },
} ;

struct meter *meters ;      /* [MAXMETERS] */

int *getdata_swtch();
int *getdata_var();

int child_pid ;
int *save ;                       /* Saved values for redisplay; dynamically */
                                  /* allocated to be [MAXMETERS][MAXSAVE] */
int saveptr ;                     /* Where I am in save+(visible*MAXMETERS) */
int dead ;                        /* Is remote machine dead? */
int dlen ;                        /* Number of meters to display */
int visible ;                     /* Which quantity is visible*/
int offset ;                      /* Display offset for current meter */
#define VER_NONE -1
int vers = VER_NONE ;             /* RPC version number. */
int oldsocket ;
int length = sizeof (meters_init) / sizeof (meters_init[0]) ;
int width ;                       /* Current width of each graph area */
int height ;                      /* Current height of each graph area */
char *hostname ;                  /* Name of host being metered */
int sampletime ;                  /* Sample seconds */
int minutehandintv ;              /* Average this second interval */
int hourhandintv ;                /* Long average over this seconds */
int shortexp, longexp ;
int meter_client ;
int solid_graph = 0 ;             /* Graph type (line or solid). */
int winheight ;                   /* Full open window height. */
int winwidth ;                    /* Full open window width. */

Cms cms ;
Notify_value meter_event() ;

Display *dpy ;                    /* Display ids of perfmon frames. */
Drawable xid ;                    /* Xid for perfmon open window. */
GC gc ;                           /* Main drawing graphics context. */
GC ropgc ;                        /* Graphics context for rops. */
XFontStruct *font ;               /* Xlib handle to the font. */
XGCValues gc_val ;                /* Used to setup graphics context values. */
int meter_client ;
int opvals[2] ;                   /* Rasterop values used. */
int screen ;                      /* Default graphics display screen. */
unsigned long backgnd ;           /* Default background color. */
unsigned long foregnd ;           /* Default foreground color. */
unsigned long gc_mask ;           /* Mask for graphics context values. */


enum area_type dtype = GRAPH ;             /* Display type (graphs). */
enum direction_type direction = VERTICAL ; /* Direction for graphs. */

static CLIENT *client, *oldclient ;

/* Static data used only by getdata() */
static struct statsvar  stats_var;
#ifndef SVR4
static struct statsswtch  p_statsswtch;
#endif SVR4

static int cpustates ;
static int dk_ndrive ;
static int *oldtime ;
static int total ;                    /* Default to zero */
static int toterr ;                   /* Default to zero */
static int totcoll ;                  /* Default to zero */
static struct timeval tm, oldtm ;
static int *xfer1 ;
static int badcnt ;                   /* Default to zero */
static int ans[MAXMETERS] ;
static int oldi, olds, oldp, oldsp ;
static int getdata_init_done ;        /* Default to zero */


perfmon_main()
{
  int i, j ;
  struct meter *mp ;
  char *cmdname ;

/* Dynamically allocate save */
  save = (int *)
         LINT_CAST(malloc((unsigned) (sizeof(int) * MAXMETERS * MAXSAVE))) ;

/* Dynamically allocate and initialize meters */
  meters = (struct meter *)
           LINT_CAST( malloc((unsigned) (sizeof(meters_init)))) ;
  for (i = 0; i < MAXMETERS; i++) meters[i] = meters_init[i] ;
  dlen = 0 ;
  sampletime = 4 ;
  minutehandintv = 2 ;
  hourhandintv = 20 ;
  oldsocket = -1 ;

  for (i = 0 ; i < MAXMETERS ; i++)
      meters[i].m_showing = 1 ;
  dlen = MAXMETERS ;

  shortexp = (1 -
              ((double) sampletime / max(hourhandintv, sampletime))) * FSCALE ;
  longexp = (1 -
            ((double) sampletime / max(minutehandintv, sampletime))) * FSCALE ;

  start_events() ;              /* Assign event handlers. */
  make_xlib_stuff() ;           /* Create Xlib objects for doing graphics. */

  if (setup() < 0)              /* Setup timer. */
    {
      dead = 1 ;
      do_paint() ;
    }

  updatedata() ;                      /* Get first set of data. */
  for (i = 0 ; i < length ; i++)      /* Initialise arrays. */
    for (j = 1 ; j < MAXSAVE ; j++)
      SAVE_ACCESS(i, j) = -1 ;

/*NOTREACHED*/
}


meter_paint()                     /* Paint appropriate meters. */
{
  int w, h ;

  clear_area(0, 0, winwidth, winheight) ;

  offset = -1 ;
  if (dlen > 1)
    {
      for (visible = 0 ; visible < MAXMETERS ; visible++)
        if (meters[visible].m_showing)
          {
            offset++ ;
            do_paint() ;
          }
    }
  else
    {
      offset++ ;
      do_paint() ;
    }
}


meter_update()               /* Update display with current date points. */
{
  offset = -1 ;
  if (dlen > 1)
    {
      for (visible = 0 ; visible < MAXMETERS ; visible++)
        if (meters[visible].m_showing)
          {
            offset++ ;
            do_update() ;
          }
    }
  else
    {
      offset++ ;
      do_update() ;
    }
}


/* Convert raw data into properly scaled and averaged data and save it for
 * later redisplay.
 */

updatedata()
{
  int i, *dp, old, tmp ;
  struct meter *mp ;
  
  if (vers == RSTATVERS_VAR) dp = getdata_var() ;
#ifndef SVR4
  else                       dp = getdata_swtch() ;
#endif SVR4

  if (dp == NULL)
    {
      dead = 1 ;
      meter_paint() ;
      return ;
    }

/*  Don't have to worry about save[old] being -1 the very first time thru,
 *  because we are called before save is initialized to -1.
 */

  if (!dead)
  {
    old = saveptr ;
    if (++saveptr == MAXSAVE) saveptr = 0 ;
     for (i = 0, mp = meters ; i < length ; i++, mp++, dp++)
     {
      if (*dp < 0)          /* Should print out warning if this happens */
        *dp = 0 ;
      tmp = (longexp * SAVE_ACCESS(i, old) +
            (*dp * FSCALE)/mp->m_scale * (FSCALE - longexp)) >> FSHIFT ;
      if (tmp < 0)          /* Check for wraparound */
        tmp = mp->m_curmax * FSCALE ;
      SAVE_ACCESS(i, saveptr) = tmp ;
      tmp = (shortexp * mp->m_longave +
            (*dp * FSCALE/mp->m_scale) * (FSCALE - shortexp)) >> FSHIFT ;
      if (tmp < 0)          /* Check for wraparound */
        tmp = mp->m_curmax * FSCALE ;
      mp->m_longave = tmp ;
     }
   }
}


getminutedata()
{
  return(SAVE_ACCESS(visible, saveptr)) ;
}


gethourdata()
{
  return(meters[visible].m_longave) ;
}

setup()         /* Initialize the connection to the metered host. */
{
        enum clnt_stat clnt_stat;
        struct hostent          *hp;
        struct timeval          timeout;
        struct sockaddr_in      serveradr;
        int                     snum = RPC_ANYSOCK;

  bzero((char *) &serveradr, sizeof(serveradr)) ;
  if (hostname)
    {
      if ((hp = gethostbyname(hostname)) == NULL)
        {
          FPRINTF(stderr, "Sorry, host %s not in hosts database\n", hostname) ;
          exit(-1) ;
        }
      bcopy(hp->h_addr, (char *) &serveradr.sin_addr, hp->h_length) ;
    }
  else
    {
      if (hp = gethostbyname("localhost"))
        bcopy(hp->h_addr, (char *)&serveradr.sin_addr, hp->h_length) ;
      else
        serveradr.sin_addr.s_addr = inet_addr("127.0.0.1") ;
    }
  serveradr.sin_family = AF_INET;
  serveradr.sin_port = 0;
  timeout.tv_sec = 5;
  timeout.tv_usec = 0;
  if ((vers == VER_NONE) || (vers == RSTATVERS_VAR)) {
	if ((client = (CLIENT *)clntudp_bufcreate(&serveradr, RSTATPROG,
			RSTATVERS_VAR, timeout, &snum,
			sizeof(struct rpc_msg), UDPMSGSIZE)) == NULL)
		return (-1);

        clnt_stat = clnt_call(client, NULLPROC, xdr_void, 0,xdr_void,
                                        0, TIMEOUT);
        if (clnt_stat == RPC_SUCCESS) {
                vers = RSTATVERS_VAR;
        } else if (clnt_stat != RPC_PROGVERSMISMATCH) {
                clnt_destroy(client);
                return(-1);
        } else {                /* version mismatch */
               clnt_destroy(client);
#ifndef SVR4
               vers = RSTATVERS_SWTCH;
#endif SVR4
        }
  }

#ifndef SVR4
  if ((vers == VER_NONE) || (vers == RSTATVERS_SWTCH)) {
	snum = RPC_ANYSOCK;
       	if ((client = (CLIENT *)clntudp_bufcreate(&serveradr, RSTATPROG,
          	RSTATVERS_SWTCH, timeout, &snum, 
		sizeof(struct rpc_msg), sizeof(struct rpc_msg) + 
		sizeof(struct statsswtch))) == NULL) 
                return(-1);
        clnt_stat = clnt_call(client, NULLPROC, xdr_void, 0,
                                      xdr_void, 0, TIMEOUT);
        if (clnt_stat == RPC_SUCCESS) {
                vers = RSTATVERS_SWTCH;
        } else {
                clnt_destroy(client);
                return (-1);
        }
  }
#endif SVR4
  if (oldsocket >= 0)
    (void)close(oldsocket);
  oldsocket = snum;
  if (oldclient)
    clnt_destroy(oldclient);
  oldclient = client;
  return(0);
}


/* Get the metered data from the host via RPC and process it to compute the
 * actual values (rates) that perfmon wants to see.
 */
#ifndef SVR4
int *
getdata_swtch()
{
  int i, maxtfer, msecs, t ;
  enum clnt_stat clnt_stat ;
  int intrs, ppersec, swtchs, pag, spag, sum ;

  if (dead) return ;

  /* this ifdef SVR4 is required since the function xdr_statswtch is not longer
   * included in librcpsvc for SVR4.
   */
  clnt_stat = clnt_call(client, RSTATPROC_STATS, xdr_void, 0,
		xdr_statsswtch,  &p_statsswtch, TIMEOUT);
  if (clnt_stat == RPC_TIMEDOUT) return(NULL) ;    
  if (clnt_stat != RPC_SUCCESS)
    {
      clnt_perror(client, "cpugetdata") ;
      hostname[0] = '\0' ;
      return(NULL) ;
    }

  if (oldtime == (int *) NULL)         /* Allocate memory for structures. */
    {
      cpustates = 4 ;                  /* Compatibility with version 3. */
      dk_ndrive = 4 ;
      oldtime   = (int *) calloc(1, (cpustates * sizeof(int))) ;
      xfer1     = (int *) calloc(1, (dk_ndrive * sizeof(int))) ;
      if ((oldtime == NULL) || (xfer1 == NULL))
        {
          FPRINTF(stderr, "Couldn't calloc enough space\n") ;
          exit(-1) ;
        }
    }
  for (i = 0 ; i < cpustates ; i++)
    {
      t = p_statsswtch.cp_time[i] ;
      p_statsswtch.cp_time[i] -= oldtime[i] ;
      oldtime[i] = t ;
    }
  t = 0 ;
  for (i = 0 ; i < (cpustates-1) ; i++)       /* Assume IDLE is last */
    t += p_statsswtch.cp_time[i] ;
  if (p_statsswtch.cp_time[cpustates-1] + t <= 0)
    {
      t++ ;
      badcnt++ ;
      if (badcnt >= TRIES)
        {
          FPRINTF(stderr, "perfmon: rstatd on %s returned bad data\n",
                          hostname) ;
          exit(-1) ;
        }
    }
  else badcnt = 0 ;

  ans[(int) CPU] = (100 * t) / (p_statsswtch.cp_time[cpustates-1] + t) ;
  GETTIMEOFDAY(&tm, (struct timezone *)0) ;
  msecs = (1000 * (tm.tv_sec - oldtm.tv_sec) +
                  (tm.tv_usec - oldtm.tv_usec) / 1000) ;

/*  This is a hack. The problem is that this routine could be called without
 *  an intervening clock tick. If so, then msecs is 0, and dividing by it
 *  causes an FPE. In this rare start up case, we just increment the value by
 *  one.
 */

  if (!msecs) msecs++ ;

  sum = p_statsswtch.if_ipackets + p_statsswtch.if_opackets ;
  ppersec = 1000*(sum - total) / msecs ;
  total = sum ;
  ans[(int) PKTS] = ppersec ;

  ans[(int) COLL] = FSCALE *
                    (p_statsswtch.if_collisions - totcoll) * 1000 / msecs ;
  totcoll = p_statsswtch.if_collisions ;
  ans[(int) ERR] = FSCALE * (p_statsswtch.if_ierrors - toterr) * 1000 / msecs ;
  toterr = p_statsswtch.if_ierrors ;

  if (!getdata_init_done)
    {
      pag = 0 ;
      spag = 0 ;
      intrs = 0 ;
      swtchs = 0 ;
      getdata_init_done = 1 ;
    }
  else
    {
      pag = p_statsswtch.v_pgpgout + p_statsswtch.v_pgpgin - oldp ;
      pag = 1000 * pag / msecs ;
      spag = p_statsswtch.v_pswpout + p_statsswtch.v_pswpin - oldsp ;
      spag = 1000 * spag / msecs ;
      intrs = p_statsswtch.v_intr - oldi ;
      intrs = 1000 * intrs / msecs ;
      swtchs = p_statsswtch.v_swtch - olds ;
      swtchs = 1000 * swtchs / msecs ;
    }
  oldp = p_statsswtch.v_pgpgin + p_statsswtch.v_pgpgout ;
  oldsp = p_statsswtch.v_pswpin + p_statsswtch.v_pswpout ;
  oldi = p_statsswtch.v_intr ;
  olds = p_statsswtch.v_swtch ;

  ans[(int) PAGE] = pag ;
  ans[(int) SWAP] = spag ;
  ans[(int) INTR] = intrs ;
  ans[(int) CNTXT] = swtchs ;
  ans[(int) LOAD] = p_statsswtch.avenrun[0] ;
  for (i = 0 ; i < dk_ndrive ; i++)
    {
      t = p_statsswtch.dk_xfer[i] ;
      p_statsswtch.dk_xfer[i] -= xfer1[i] ;
      xfer1[i] = t ;
    }
  maxtfer = p_statsswtch.dk_xfer[0] ;
  for (i = 1 ; i < dk_ndrive ; i++)
    if (p_statsswtch.dk_xfer[i] > maxtfer) maxtfer = p_statsswtch.dk_xfer[i] ;

  maxtfer = (1000*maxtfer) / msecs ;
  ans[(int) DISK] = maxtfer ;
  oldtm = tm ;
  return(ans) ;
}
#endif SVR4


int *
getdata_var()
{
  register int i, msecs, t ;
  enum clnt_stat clnt_stat ;
  int intrs, maxtfer, pag, ppersec, spag, sum, swtchs ;

  if (oldtime == (int *) NULL)
    {
      stats_var.dk_xfer.dk_xfer_val = (int *) NULL ;
      stats_var.cp_time.cp_time_val = (int *) NULL ;
    }
#ifdef SVR4
  clnt_stat = clnt_call(client, RSTATPROC_STATS,
                        xdr_void, 0, xdr_statsvar, (void *)&stats_var, TIMEOUT) ;
#else
  clnt_stat = clnt_call(client, RSTATPROC_STATS,
                        xdr_void, 0, xdr_statsvar, &stats_var, TIMEOUT) ;
#endif SVR4
  if (clnt_stat == RPC_TIMEDOUT) return(NULL) ;
  if (clnt_stat != RPC_SUCCESS)
    {
      meter_paint() ;
      return(NULL) ;
    }
  if (oldtime == (int * ) NULL)      /* Allocate memory for structures. */
    {
      cpustates = stats_var.cp_time.cp_time_len ;
      dk_ndrive = stats_var.dk_xfer.dk_xfer_len ;
      oldtime   = (int *) calloc(1, (cpustates * sizeof(int))) ;
      xfer1     = (int *) calloc(1, (dk_ndrive * sizeof(int))) ;
      if ((oldtime == NULL) || (xfer1 == NULL))
        {
          FPRINTF(stderr, "Couldn't calloc enough space\n") ;
          exit(-1) ;
        }
    }

  for (i = 0; i < cpustates; i++)
    {
      t = stats_var.cp_time.cp_time_val[i] ;
      stats_var.cp_time.cp_time_val[i] -= oldtime[i] ;
      oldtime[i] = t ;
    }
  t = 0 ;
  for (i = 0; i < cpustates - 1 ; i++)      /* Assume IDLE is last. */
    t += stats_var.cp_time.cp_time_val[i] ;
  if (stats_var.cp_time.cp_time_val[cpustates - 1 ] + t <= 0)
    {
      t++ ;
      badcnt++ ;
      if (badcnt >= TRIES)
          meter_paint() ;
    }
  else badcnt = 0 ;

  ans[(int) CPU] = (int) ((100 * (double) t) /
                      (stats_var.cp_time.cp_time_val[cpustates-1] + t)) ;

  GETTIMEOFDAY(&tm, (struct timezone *) 0) ;
  msecs = (int) (1000 * ((double) tm.tv_sec - oldtm.tv_sec) +
                  (tm.tv_usec - oldtm.tv_usec) / 1000) ;

/*  Bug #1013912 fix: in the rare occurence that msecs = 0,
 *  reset to msecs = 1 to ensure no "divide by zero" errors later.
 */

  if (msecs == 0) msecs = 1 ;

  sum      = stats_var.if_ipackets + stats_var.if_opackets ;
  ppersec  = (int) (1000 * ((double) sum - total) / msecs) ;
  total = sum ;
  ans[(int) PKTS] = ppersec ;

  ans[(int) COLL] = (int) (FSCALE *
         ((double) stats_var.if_collisions - totcoll) * 1000 / msecs) ;
  totcoll         = stats_var.if_collisions ;
  ans[(int) ERR]  = (int) (FSCALE *
         ((double) stats_var.if_ierrors - toterr) * 1000 / msecs) ;
  toterr          = stats_var.if_ierrors ;

  if (!getdata_init_done)
    {
      pag    = 0 ;
      spag   = 0 ;
      intrs  = 0 ;
      swtchs = 0 ;
      getdata_init_done = 1 ;
    }
  else
    {
      pag    = stats_var.v_pgpgout + stats_var.v_pgpgin - oldp ;
      pag    = 1000 * pag / msecs ;
      spag   = stats_var.v_pswpout + stats_var.v_pswpin - oldsp ;
      spag   = 1000 * spag / msecs ;
      intrs  = stats_var.v_intr - oldi ;
      intrs  = 1000 * intrs / msecs ;
      swtchs = stats_var.v_swtch - olds ;
      swtchs = 1000 * swtchs / msecs ;
    }

  oldp             = stats_var.v_pgpgin + stats_var.v_pgpgout ;
  oldsp            = stats_var.v_pswpin + stats_var.v_pswpout ;
  oldi             = stats_var.v_intr ;
  olds             = stats_var.v_swtch ;
  ans[(int) PAGE]  = pag ;
  ans[(int) SWAP]  = spag ;
  ans[(int) INTR]  = intrs ;
  ans[(int) CNTXT] = swtchs ;
  ans[(int) LOAD]  = stats_var.avenrun[0] ;
  for (i = 0; i < dk_ndrive; i++)
    {
      t = stats_var.dk_xfer.dk_xfer_val[i] ;
      stats_var.dk_xfer.dk_xfer_val[i] -= xfer1[i] ;
      xfer1[i] = t ;
    }

/*  Bug #1028570 fix: old code commented out.
 *
 *  maxtfer = stats_var.dk_xfer.dk_xfer_val[0] ;
 *  for (i = 1; i < dk_ndrive; i++)
 *    if (stats_var.dk_xfer.dk_xfer_val[i] > maxtfer)
 *      maxtfer = stats_var.dk_xfer.dk_xfer_val[i] ;
 */

  maxtfer = stats_var.dk_xfer.dk_xfer_val[0] ;
  for (i = 0; i < dk_ndrive; i++)
    maxtfer += stats_var.dk_xfer.dk_xfer_val[i] ;

  maxtfer            = (int) ((1000 * (double) maxtfer) / msecs) ;
  ans[(int) DISK] = maxtfer ;
  oldtm           = tm ;
  xdr_free(xdr_statsvar, (void *)&stats_var);
  return(ans) ;
}

set_dims(w, h)   /* Set dimensions for window graph display. */
int w, h ;
{
  width = w - 2*BORDER - 1 ;
  height = h - 2*BORDER - 1 ;
  switch (direction)
    {
      case HORIZONTAL : width -= GRAPHGAP * (dlen - 1) ;
                        width /= dlen ;
                        height -= NAMEHEIGHT ;
                        break ;
      case VERTICAL   : height -= NAMEHEIGHT * dlen ;
                        height /= dlen ;
    }
}


clear_area(x, y, width, height)
int x, y, width, height ;
{
  gc_val.foreground = backgnd ;
  gc_val.function = GXcopy ;
  XChangeGC(dpy, gc, GCForeground | GCFunction, &gc_val) ;
  XFillRectangle(dpy, xid, gc, x, y, width, height) ;
}


draw_line(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
  gc_val.foreground = foregnd ;
  gc_val.function = GXcopy ;
  XChangeGC(dpy, gc, GCForeground | GCFunction, &gc_val) ;
  XDrawLine(dpy, xid, gc, x1, y1, x2, y2) ;
}


draw_text(x, y, op, str)
int x, y ;
enum op_type op ;
char *str ;
{
  gc_val.foreground = foregnd ;
  gc_val.font = font->fid ;
  gc_val.function = opvals[(int) op] ;
  XChangeGC(dpy, gc, GCForeground | GCFont | GCFunction, &gc_val) ;
  XDrawImageString(dpy, xid, gc, x, y, str, strlen(str)) ;
}


get_font(name)
char *name ;
{
  if (!(font = XLoadQueryFont(dpy, name)))
    if (!(font = XLoadQueryFont(dpy, DEFFONT)))
      {
        FPRINTF(stderr, "perfmon: couldn't get the default font.") ;
        exit(-1) ;
      }
}


make_xlib_stuff()    /* Create Xlib objects for doing graphics. */
{
  xid = (Drawable) xv_get(sundiag_perfmon, XV_XID) ;

  opvals[(int) GOR]  = GXor ;
  opvals[(int) GSRC] = GXcopy ;

  dpy = (Display *) xv_get(canvas_paint_window(sundiag_perfmon), XV_DISPLAY) ;

  xid = (Drawable) xv_get(xv_get(canvas_paint_window(sundiag_perfmon), WIN_PIXWIN), XV_XID) ;

  get_font("lucinda-bold-10") ;    /* Open font for icon label.  */

  screen = DefaultScreen(dpy) ;

  cms = (Cms) xv_get(canvas_paint_window(sundiag_perfmon), WIN_CMS) ;
  foregnd = xv_get(cms, CMS_FOREGROUND_PIXEL) ;
  backgnd = xv_get(cms, CMS_BACKGROUND_PIXEL) ;
  gc_mask = GCForeground | GCBackground | GCGraphicsExposures ;
  gc_val.foreground = foregnd ;
  gc_val.background = backgnd ;
  gc_val.graphics_exposures = False ;
  gc = XCreateGC(dpy, xid, gc_mask, &gc_val) ;
  ropgc = XCreateGC(dpy, xid, gc_mask, &gc_val) ;
  XSetFillStyle(dpy, ropgc, FillOpaqueStippled) ;
}


/*ARGSUSED*/
static
Notify_value
meter_event(object, event, arg, type)
Xv_object object ;
Event *event ;
Notify_arg arg ;
Notify_event_type type ;
{
  Notify_value value ;
  Rect r ;

  value = notify_next_event_func((Notify_client) object,
                                 (Notify_event) event, arg, type) ;

  if (event_action(event) == ACTION_OPEN) meter_paint() ; 

  switch (event_id(event))
    {
      case WIN_REPAINT         : WIN_GETSIZE(xv_get(object, WIN_FD), &r) ;
                                     winwidth = r.r_width ;
                                     winheight = r.r_height ;
                                     set_dims(r.r_width, r.r_height) ;
      case WIN_GRAPHICS_EXPOSE : meter_paint() ;
                                 break ;

      default                  : break ;
    }
  return(value) ;
}


perfmon_update()  /* update the perfmon information and repaint the graph */
{
  updatedata() ;
  meter_update() ;
}

shift_left(x, y, width, height)   /* Shift window display one pixel left. */
int x, y, width, height ;
{
  XCopyArea(dpy, xid, xid, gc, x+1, y, width, height, x, y) ;
}


start_events()      /* Assign event handlers to the two drawing surfaces. */
{
  NOTIFY_INTERPOSE_EVENT_FUNC((Notify_client) sundiag_perfmon,
                              meter_event, NOTIFY_SAFE) ;
}


XOFF()    /* Determine X value based on direction and current offset. */
{
       if (direction == VERTICAL) return(0) ;
  else                            return((width + GRAPHGAP) * offset) ;
}


YOFF()    /* Determine Y value based on direction and current offset. */
{
       if (direction == HORIZONTAL) return(0) ;
  else                              return((height + NAMEHEIGHT) * offset) ;
}


/*  Repaint the entire meter. */

do_paint()
{
  int h, i, j, left, len, numchars, right, y ;
  struct meter *mp = &meters[visible] ;
  char host[MAXCHARS], name[MAXCHARS] ;

  numchars = (width - 1) / PIXELSPERCHAR ;
  if (numchars >= MAXCHARS) numchars = MAXCHARS-1 ;

/* Combine name (left justified) and curmax (right justified). */

  SPRINTF(name, "%-*s%d", numchars - ndigits(mp->m_curmax),
                 mp->m_name, mp->m_curmax) ;

    clear_area(XOFF() + BORDER, YOFF() + BORDER, width, height) ;

    if (direction == HORIZONTAL) y = height + BORDER + 9 ;
      else y = (offset + 1) * height + (offset * NAMEHEIGHT) + BORDER + 9 ;

    draw_text(XOFF() + BORDER, y, GSRC, name) ;

    right = scaletograph(SAVE_ACCESS(visible, saveptr)) ;
    if (right == -1) goto out ;
    mp->m_lastval = right ;
    if ((j = saveptr - 1) < 0) j = MAXSAVE - 1 ;
    for (i = width - 1; (i > 0) && (j != saveptr); i--)
      {
          left = scaletograph(SAVE_ACCESS(visible, j)) ;
          if (left == -1) goto out ;
          draw_line(XOFF() + i-1 + BORDER, YOFF() + left + BORDER,
                    XOFF() + i   + BORDER, YOFF() + right + BORDER) ;
          if (solid_graph)
            draw_line(XOFF() + i + BORDER, YOFF() + BORDER + right,
                      XOFF() + i + BORDER, YOFF() + BORDER + height - 1) ;
          right = left ;
          if (--j < 0) j = MAXSAVE - 1 ;
        }

out:
    if (dead)
    draw_line(XOFF() + 1 + BORDER, YOFF() + BORDER + mp->m_lastval,
              XOFF() + width - 1 + BORDER, YOFF() + right + BORDER) ;
}


/* Update the display with the current data points.
 * Scroll the graph to the left and add the new data point.
 */

do_update()
{
  int minutedata, hourdata ;
  struct meter *mp = &meters[visible] ;
  int curmax = mp->m_curmax ;
  int graphdata ;
    

  if (!dead)
  {
    minutedata = getminutedata() ;
    hourdata = gethourdata() ;
  }

/* If data is off scale, increase max, up to limit of maxmax. */

  if (!mp->m_resizing)
    {
      if (minutedata > curmax*FSCALE)
        {
          while (curmax*FSCALE < minutedata && 2*curmax <= mp->m_maxmax)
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
      if (mp->m_undercnt >= width)
        {
          if (curmax/2 >= mp->m_minmax)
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

    if (!dead) 
      if (!width && !height) return ;

    graphdata = scaletograph(minutedata) ;
    if (mp->m_lastval == -1) mp->m_lastval = graphdata ;
    shift_left(XOFF() + BORDER, YOFF() + BORDER, width, height) ;
    clear_area(XOFF() + width - 1 + BORDER, YOFF() + BORDER, 1, height) ;
    if (!dead)
      draw_line(XOFF() + width - 2 + BORDER, YOFF() + BORDER + mp->m_lastval,
              XOFF() + width - 1 + BORDER, YOFF() + graphdata + BORDER) ;
    else
      draw_line(XOFF() + width - 2 + BORDER, YOFF() + BORDER + mp->m_lastval,
              1 + BORDER, YOFF() + graphdata + BORDER) ;

    if (solid_graph)
      draw_line(XOFF() + width - 1 + BORDER, YOFF() + BORDER + graphdata,
                XOFF() + width - 1 + BORDER, YOFF() + BORDER + height - 1) ;
    mp->m_lastval = graphdata ;
}


/* Scale data value to graph value. */

scaletograph(x)
int x ;
{
  
  if(dead) return (-1) ;
  if (x == -1) return (-1) ;        /* To detect end of data */
  if (x > meters[visible].m_curmax*FSCALE) return (0) ;
  else                              /* Should round */
    return ((height-1) - (x*(height-1)) / (FSCALE * meters[visible].m_curmax)) ;
}


/* How many digits are required to display n? */

ndigits(n)
int n ;
{
  int cnt = 1 ;
  
  if (n < 0)
    {
      n = -n ;
      cnt++ ;
    }
  while (n >= 10)
    {
      n /= 10 ;
      cnt++ ;
    }
  return (cnt) ;
}
