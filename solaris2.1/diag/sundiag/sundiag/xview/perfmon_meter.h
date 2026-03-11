/*
 *	@(#)perfmon_meter.h 1.4 91/11/20 Copyright(c) Sun Microsystems, Inc.
 */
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

#define  CLOSE         (void) close
#define  FPRINTF       (void) fprintf
#define  GETTIMEOFDAY  (void) gettimeofday
#define  SPRINTF       (void) sprintf
#define  STRCAT        (void) strcat
#define  STRCPY        (void) strcpy

#define  BORDER         3        /* Border around graph area */
#define  GRAPHGAP       10       /* Gap between graphs in horizontal dir. */
#define  MAXCHARS       240      /* Max number of chars in a meter */
#define  MAXINT         0x7fffffff
#define  MAXMETERS      10       /* Maximum number of graphs/dials. */
#define  MAXSAVE        120      /* How many data points to save */
#define  NAMEHEIGHT     10       /* Pixel height of name. */
#define  PIXELSPERCHAR  6        /* How many pixels per char of sail.r.6 */

#define  SAVE_ACCESS(i, data_point)  *(save+((i)*MAXSAVE)+(data_point))

#define  TRIES          8        /* Number of bad rstat's before giving up */

#define  max(x,y)  MAX((x), (y))
#define  min(x,y)  MIN((x), (y))

#ifndef  LINT_CAST
#ifdef   lint
#define  LINT_CAST(arg)         (arg ? 0 : 0)
#else
#define  LINT_CAST(arg)         (arg)
#endif /*lint*/
#endif /*LINT_CAST*/

char *strdup();
#ifndef SVR4
char *sprintf(), *malloc(); 
#endif SVR4

enum area_type  { DIAL, GRAPH } ;                /* Drawable types. */

enum direction_type { HORIZONTAL, VERTICAL } ;   /* Drawing directions. */

                                             /* Property items. */
enum meter_type { CPU, PKTS, PAGE, SWAP, INTR, DISK, CNTXT, LOAD, COLL, ERR } ;

enum op_type    { GOR, GSRC } ;              /* Rasterop types. */


/* Structure describing value to be measured. */

struct  meter {
  char *m_name ;        /* Name of quantity */
  int  m_maxmax ;       /* Maximum value of max */
  int  m_minmax ;       /* Minimum value of max */
  int  m_curmax ;       /* Current value of max */
  int  m_scale ;        /* Scale factor */
  int  m_lastval ;      /* Last value drawn */
  int  m_showing ;      /* Set if this meter to be displayed */
  int  m_resizing ;     /* Set if dial/graph max value changing. */
  int  m_longave ;      /* Long (hour hand) average */
  int  m_undercnt ;     /* Count of times under max */
} ;


extern struct meter meters_init[] ;
extern struct meter *meters ;     /* [length] */

extern int dead ;                 /* Is remote machine dead? */
extern int dlen ;                 /* Number of meters to display */
extern int height ;               /* Current height of each graph area */
extern int hourhandintv ;         /* Long average over this seconds */
extern int iheight ;              /* Initial height of perfmeter window. */
extern int iwidth ;               /* Initial width of perfmeter window. */
extern int length ;               /* Length of meter array */
extern int minutehandintv ;       /* Average this second interval */
extern int offset ;               /* Display offset for current meter */
extern int solid_graph ;          /* Graph type (line or solid). */
extern int sampletime ;           /* How often to take a sample*/
extern int *save ;                /* Save values for redisplay */
extern int saveptr ;              /* Where I am in save[] */
extern int visible ;              /* Which quantity is visible*/
extern int width ;                /* Current width of each graph area */
extern int winheight ;            /* Full open window height. */
extern int winwidth ;             /* Full open window width. */

extern char *hostname ;           /* Name of host to meter */

extern enum area_type dtype ;            /* Display type (dials or graphs). */
extern enum direction_type direction ;   /* Direction for dials/graphs. */
