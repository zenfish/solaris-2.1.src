/*  @(#)extern.h 2.1 90/06/27 Copyright (c) Sun Microsystems Inc. */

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
extern int remote ;               /* Is meter remote? */
extern int solid_graph ;          /* Graph type (line or solid). */
extern int sampletime ;           /* How often to take a sample*/
extern int *save ;                /* Save values for redisplay */
extern int saveptr ;              /* Where I am in save[] */
extern int visible ;              /* Which quantity is visible*/
extern int width ;                /* Current width of each graph area */
extern int winheight ;            /* Full open window height. */
extern int winwidth ;             /* Full open window width. */

extern char *hostname ;           /* Name of host to meter */
extern char *pmenu_items[] ;      /* Property menu string values. */
extern char *pmenu_help[] ;       /* Frame menu help values. */

extern enum area_type dtype ;            /* Display type (dials or graphs). */
extern enum direction_type direction ;   /* Direction for dials/graphs. */
