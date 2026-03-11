#ident "@(#)mpg_wid.h	1.5 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


struct wid_table {
  short length;			/* Length of the wid table */
  short free;			/* First entry in the free list */
  struct wid_node *wids;	/* Array of size leigth of nodes */
};

typedef struct wid_node {
  long size;			/* size of cluster */
  short next;			/* Next wid in free list, = ~0 when wid is
				   allocated */
  short prev;			/* Previous wid in free list */
} *WID_NODE;

/* For Free list nodes at either end of the list */
#define WID_EOL -1

/* For allocated wid's next holds this */
#define WID_ALLOCATED -2

extern WID_TABLE wid_init();
extern unsigned int wid_alloc();
extern void wid_free();
