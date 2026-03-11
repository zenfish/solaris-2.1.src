#ident "@(#)mpg_wid.c	1.7 91/07/07 LIBSHAPES/DI SMI"  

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


/*-
 *-----------------------------------------------------------------------
 * Window id utilities for hardware that doesn not do window id allocation
 * in the driver
 *-----------------------------------------------------------------------
 */
#include "sh_main.h"
#include "di/mpg_wid.h"
#include <stdio.h>

WID_TABLE
wid_init(len)
     int len;
{
    /* Creates a wid_table of length len and initializes the free list */
    WID_TABLE wt = (WID_TABLE) malloc(sizeof (struct wid_table));

#ifndef	ADD_OOM_CHECKS
    wt->wids = (WID_NODE) malloc(len * sizeof(struct wid_node));
#else
    if (!wt) return(NULL);
    if (!(wt->wids = (WID_NODE) malloc(len * sizeof(struct wid_node))))
      return(NULL);
#endif	ADD_OOM_CHECKS
    wt->length = len;
    wt->free = 0;
    wt->wids[0].size = len;	/* This cluster is entire table */
    wt->wids[0].next = WID_EOL;	/* No next */
    wt->wids[0].prev = WID_EOL;	/* No prev */
    wt->wids[len-1] = wt->wids[0]; /* Set up bottom of cluster too */
    return wt;			/* OOM OK */
}

static void
wid_update(wt,i)
     WID_TABLE wt;
     int i;
{
    WID_NODE wn = &wt->wids[i];
    if (wn->size > 1)
      wt->wids[i+wn->size-1] = *wn;
}

#ifdef DEBUG

wid_check(wt)
     WID_TABLE wt;
{
    /* Runs through the entire table and makes sure that all nodes are
       consistent */
    int i,j;
    WID_NODE wn,wn1;

    for (i=0; i<wt->length;) {
	wn=&wt->wids[i];
	if (wn->next==WID_ALLOCATED) {
	    i++;
	    continue;
	} else {
	    /* Check boundaries */
	    wn1 = &wt->wids[i+wn->size-1];
	    if (wn->next != wn1->next || wn->size != wn1->size) {
		fprintf(stderr, "Wid table boundaries corrupt! node:\n");
		wid_print_node(wt,&i);
		return;
	    }
	    i += wn->size;
	}
    }
    for (i=0; i<wt->length;) {
	wn=&wt->wids[i];
	if (wn->next==WID_ALLOCATED) {
	    i++;
	    continue;
	} else { 
	    /* Check for pointers to this node */
	    for (j=0; j<wt->length;) {
		wn1 = &wt->wids[j];
		if (wn1->next == WID_ALLOCATED) {
		    j++;
		    continue;
		} else {
		    /* Check boundaries */
		    if ((j!=i) &&
			((wn1->next == i) &&
			 (wn->prev != j))  ||
			((wn1->prev == i) &&
			 (wn->next != j))) {
			fprintf(stderr, "Wid free list corrupt! node:\n");
			wid_print_node(wt,&i);
			return;
		    }
		}
		j += wn1->size;
	    }
	    if (wn->prev == WID_EOL && wt->free != i) {
		fprintf(stderr, "Wid free list header corrupt! node:\n");
		wid_print_node(wt,&i);
		return;
	    }
	    i += wn->size;
	}
    }
}
#endif

unsigned int
wid_alloc(wt,n,b)
     WID_TABLE wt;
     int n;
     int b;
{
  /* Allocates n contiguous wid's with the first one having b lsb's = 0
     The node is broken down into before, data and after:

	    ------------
 i ------>  |          |
 wn	    | before   | nbefore (< 2**b)
	    ------------ 
 idata--->  |          |
 wdata	    | data     | n
	    |          |
	    ------------
 iafter-->  |          |
 wafter	    | after    | nafter
	    |          |
	    ------------
	    */

    WID_NODE wn,wdata,wafter;
    int i, lsb_mask, lsb_inc;
    int idata, iafter;
    int nbefore, nafter;
    int old_len, old_next;
    
#ifdef DEBUG
    wid_check(wt);
#endif
    
    lsb_inc = (1 << b);
    lsb_mask = ~(lsb_inc-1);
    
    for (i=wt->free; i != WID_EOL; i=wn->next,wn=&wt->wids[i]) {
	wn=&wt->wids[i];
	/* Round up and see how many are left */
	idata = (i & lsb_mask) + ((i & (lsb_inc-1))? lsb_inc : 0);
	nbefore = idata - i;
	old_len = wn->size;
	if ((old_len - nbefore) >= n) {
	    /* We've got one, allocate it */
	    wdata = &wt->wids[idata];
	    iafter = idata+n;
	    wafter = wdata+n;
	    nafter = old_len-nbefore-n;
	    old_next = wn->next;
	    if (nbefore > 0) {
		/* Create the before node */
		wn->size = nbefore;
		if (nafter > 0) 
		    wn->next = iafter;
		if (nbefore > 1)
		  *(wdata-1) = *wn;  /* Copy to border of cluster */
	    } else {
		/* No before so we have to re-route the rest of the list */
		if (wn->next != WID_EOL) {
		    wt->wids[wn->next].prev = (nafter >0) ? iafter : wn->prev;
		    wid_update(wt,wn->next);
		}
		if (wn->prev == WID_EOL) {
		    wt->free = (nafter > 0)? iafter : old_next;
		} else {
		    wt->wids[wn->prev].next = (nafter > 0)? iafter : old_next;
		    wid_update(wt,wn->prev);
		}
	    }
	    if  (nafter > 0) {
		/* Keep the remainder of the node in the free list */
		wafter->next = old_next;
		wafter->size = nafter;
		wafter->prev = (nbefore>0)? i : wn->prev;
		if (nafter > 1)
		  *(wafter+nafter-1) = *wafter; /* Copy to border of cluster */
	    } 
	    for (i=idata; i<iafter; i++, wdata++) {
		wdata->size = n;		/* Node in use */
		wdata->next = WID_ALLOCATED;	/* This wid is in use */
	    }
	    i = idata;		/* This is what we return */
	    break;
	}
    }
    return i;
}

void
wid_free(wt, i, n)
     WID_TABLE wt;
     unsigned int i;
     int n;
{
    /* Frees the node i containing n wid's and consolidates w/ free list.
       This can be done without looking through the free list if we just check
       adjacent nodes for membership in the free list. */

    int ibefore, iafter, not_consolidated;
    int old_prev,old_next, j;
    WID_NODE wbefore, wafter;

#ifdef DEBUG
    iafter = i+n-1;
    if (i<0 || i>=wt->length ||
	iafter >=wt->length) {
	fprintf(stderr,"wrong value for wid_free\n");
	return;
    }

    for (j=0; j<n; j++)
      if (wt->wids[i+j].next != WID_ALLOCATED) {
	  fprintf(stderr,"Attempt to free a wid that's not allocated\n");
	  return;
      }

    wid_check(wt);
#endif DEBUG
    for (j=0; j<n; j++) {
	wt->wids[j+i].next = WID_EOL;
	wt->wids[j+i].prev = WID_EOL;
    }

    ibefore = i-1;
    wbefore = &wt->wids[ibefore];
    if (ibefore >= 0 && wbefore->next != WID_ALLOCATED) {
	/* Before is free so consolidate */
	wbefore -= (wbefore->size-1); /* Point to begining of this block */
	ibefore -= (wbefore->size-1);
	wbefore->size += n;	/* Correct count */
	not_consolidated = 0;
    } else {
	/* Create a fake node */
	wbefore = &wt->wids[i];
	ibefore = i;
	wbefore->size = n;
	wbefore->next = wbefore->prev = WID_EOL;
	not_consolidated = 1;
    }
    iafter = i+n;
    if (iafter < wt->length) {
	wafter = &wt->wids[iafter];
	if (wafter->next != WID_ALLOCATED) {
	    old_next = wafter->next;
	    old_prev = wafter->prev;
	    /* After is in free list so consolidate with before if possible*/
	    wbefore->size += wafter->size;
	    if (not_consolidated) {
		/* We didn't consolidate before so before is the new node,
		   inherit after*/
		wbefore->next = wafter->next;
		wbefore->prev = wafter->prev;
		/* update pointers to wafter to point to wbefore,
		   start of block */
	    
		if (wafter->prev == WID_EOL)
		  wt->free = ibefore;
		else {
		    wt->wids[wafter->prev].next = ibefore;
		    wid_update(wt,wafter->prev);
		}
		if (wafter->next != WID_EOL) {
		    wt->wids[wafter->next].prev = ibefore;
		    wid_update(wt, wafter->next);
		}
	    } else {
		/* We had consolidated before so after must be deleted
		   from the list */ 
		if (wafter->prev == WID_EOL)
		  wt->free = wafter->next;
		else {
		    wt->wids[wafter->prev].next = old_next;
		    wid_update(wt, wafter->prev);
		}
		if (wafter->next != WID_EOL) {
		    wt->wids[wafter->next].prev = old_prev;
		    wid_update(wt, wafter->next);
		}
	    }
	} else if (not_consolidated) {
	    /* We didn't consolidate before or after so place i at
	       start of the list */
	    wt->wids[i].prev = WID_EOL;
	    wt->wids[i].next = wt->free;
	    if (wt->free != WID_EOL)
	      wt->wids[wt->free].prev = i;
	    wt->free = i;  
	}
    }
    /* Either correct before's boundary or before is i and we're correcting i's
       boundary */
    *(wbefore+(wbefore->size-1)) = *wbefore;

}

#ifdef DEBUG
wid_print_node(wt,i)
     WID_TABLE wt;
     int *i;
{
    WID_NODE wn;
  
    wn=&wt->wids[*i];
    printf("%d\t n=%d p=%d s=%d\n",*i,wn->next,wn->prev,wn->size);
    if (wn->next != WID_ALLOCATED && wn->size > 1) {
	printf(". . .\n");
	*i+=wn->size-1;
	wn = &wt->wids[*i];
	printf("%d\t n=%d p=%d s=%d\n",*i,wn->next,wn->prev,wn->size);
    }
}

wid_print_table(wt)
     WID_TABLE wt;
{
    /* Prints the entire table */
    int i;

    for (i=0; i<wt->length; i++)
      wid_print_node(wt,&i);
}

wid_print_free(wt)
     WID_TABLE wt;
{
    int i = wt->free;
    WID_NODE wn;

    printf("free = %d\n",i);
    for (wn=&wt->wids[i]; i < wt->length && i != WID_EOL; i=wn->next)
      wid_print_node(wt,&i);
}
#endif

