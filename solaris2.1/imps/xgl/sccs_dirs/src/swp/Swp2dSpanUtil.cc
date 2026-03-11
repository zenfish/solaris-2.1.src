/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dSpanUtil.cc	1.9	92/10/23 SMI"


#include "Swp2dLRend.h"
#include <malloc.h>


// These routines maintain lists of Spans, in order to implement the
// ``touch-each-pixel-once'' rules of wide lines and arcs.
//
// These routines are orginially developed by XConsortium.

static void disposeSpanGroup(Xgli_lspan_group*);

static void QuickSortSpansX(
    register Xgli_span_2d     spans[],
    register int	numSpans  )
{
    register int	    x;
    register int	    i, j, m;
    register Xgli_span_2d*	    r;

/* Always called with numSpans > 1 */
/* Sorts only by x, as all y should be the same */

#define ExchangeSpans(a, b)				    \
{							    \
    Xgli_span_2d         tspan;				    \
							    \
    tspan = spans[a]; spans[a] = spans[b]; spans[b] = tspan;\
}

    do {
	if (numSpans < 9) {
	    /* Do insertion sort */
	    register int xprev;

	    xprev = (int)(spans[0].x_start);
	    i = 1;
	    do { /* while i != numSpans */
		x = (int)(spans[i].x_start);
		if (xprev > x) {
		    /* spans[i] is out of order.  Move into proper location. */
		    Xgli_span_2d  tspan;
		    int	    k;

		    for (j = 0; x >= spans[j].x_start; j++) {}
		    tspan = spans[i];
		    for (k = i; k != j; k--) {
			spans[k] = spans[k-1];
		    }
		    spans[j] = tspan;
		    x = (int)(spans[i].x_start);
		} /* if out of order */
		xprev = x;
		i++;
	    } while (i != numSpans);
	    return;
	}

	/* Choose partition element, stick in location 0 */
	m = numSpans / 2;
	if (spans[m].x_start > spans[0].x_start) ExchangeSpans(m, 0);
	if (spans[m].x_start > spans[numSpans-1].x_start)
		ExchangeSpans(m, numSpans-1);
	if (spans[m].x_start > spans[0].x_start) ExchangeSpans(m, 0);
	x = (int)(spans[0].x_start);

        /* Partition array */
        i = 0;
        j = numSpans;
        do {
	    r = &(spans[i]);
	    do {
		r++;
		i++;
            } while (i != numSpans && r->x_start < x);
	    r = &(spans[j]);
	    do {
		r--;
		j--;
            } while (x < r->x_start);
            if (i < j) ExchangeSpans(i, j);
        } while (i < j);

        /* Move partition element back to middle */
        ExchangeSpans(0, j);

	/* Recurse */
        if (numSpans-j-1 > 1)
	    QuickSortSpansX(&spans[j+1], numSpans-j-1);
        numSpans = j;
    } while (numSpans > 1);
} /* QuickSortSpans */


static int UniquifySpansX(
    Xgli_span_list_2d*  spanList,
    Xgli_span_2d*      newSpans  )
{
    register int newx1, newx2, oldpt, i, y;
    register Xgli_span_2d*  oldSpans;
    Xgli_span_2d* startNewSpans;
    Xgl_color* newcolor;

/* Always called with numSpans > 1 */
/* Uniquify the spanList, and stash them into newSpans.  Return the
   number of unique spans. */


    startNewSpans = newSpans;

    oldSpans = spanList->spans;

    y = (int)oldSpans->y_start;
    newx1 = (int)oldSpans->x_start;
    newx2 = (int)(newx1 + oldSpans->num_x);
    newcolor = oldSpans->color;

    for (i = (int)(spanList->num_spans-1); i != 0; i--) {
	oldSpans++;
	oldpt = (int)oldSpans->x_start;
	if (oldpt > newx2) {
	    /* Write current span, start a new one */
	    newSpans->x_start = newx1;
	    newSpans->y_start = y;
	    newSpans->num_x = newx2 - newx1;
	    newSpans->color = newcolor;
	    newSpans->x_delta = 1;
	    newSpans++;
	    newx1 = oldpt;
	    newx2 = (int)(oldpt + oldSpans->num_x);
	    newcolor = oldSpans->color;
	} else {
	    if(newcolor != oldSpans->color) {
		newSpans->x_start = newx1;
		newSpans->y_start = y;
		newSpans->num_x = oldpt - newx1;
		newSpans->color = newcolor;
	        newSpans->x_delta = 1;
		newSpans++;
                newx1 = oldpt;
                newx2 = (int)(oldpt + oldSpans->num_x);
                newcolor = oldSpans->color; 
	    }
	    else {
	        oldpt = (int)(oldpt + oldSpans->num_x);
                if (oldpt > newx2) newx2 = oldpt;
	    }
	}
    } /* for */

    /* Write final span */
    newSpans->x_start = newx1;
    newSpans->num_x = newx2 - newx1;
    newSpans->y_start = y;
    newSpans->x_delta = 1;
    newSpans->color = newcolor;

    return (newSpans - startNewSpans) + 1;
} /* UniquifySpansX */

void XgliSortSpans(
    Xgli_lspan_group*   sgroup,
    Xgli_span_list_2d*  slist    )
{
    register int    	i;
    register Xgli_span_2d  *spans;
    register Xgli_span_list_2d  *yspans;
    register int 	*ysizes;
    register int    	ymin, ylength;

    /* Outgoing spans for one big call to FillSpans */
    register int	    count = 0;

    if (sgroup->num_groups == 0) return;

    /* Radix sort into y buckets, then sort x and uniquify */
    ymin    = (int)sgroup->ymin;
    ylength = (int)(sgroup->ymax - ymin + 1);

    /* Allocate Spans for y buckets */
    yspans = (Xgli_span_list_2d*) new Xgli_span_list_2d[ylength];
    ysizes = new int[ylength];

    if (!yspans)
    {
	delete (yspans);
	disposeSpanGroup (sgroup);
    }
	
    for (i = 0; i != ylength; i++) {
	ysizes[i] = 0;
	yspans[i].num_spans = 0;
	yspans[i].spans = NULL;
    }

    int  index;
    Xgli_span_2d* newspans;
    /* Go through every single span and put it into the correct bucket */
    Xgli_span_list_group* spang;
    Xgli_span_list_2d* 	  spanlist;
    int j, k;
    for (i = 0, spang = sgroup->span_groups;
		i != sgroup->num_groups; i++, spang++) {
        for (j = 0, spanlist = spang->span_lists;
		j != spang->num_lists; j++, spanlist++) {

	    for (k = 0, spans = spanlist->spans;
		    k != spanlist->num_spans; k++, spans++) {
		index = (int)(spans->y_start - ymin);
		if (index >= 0 && index < ylength) {
		    Xgli_span_list_2d *newspanl = &(yspans[index]);
		    if (newspanl->num_spans == ysizes[index]) {
			ysizes[index] = (ysizes[index] + 8) * 2;
			if(newspanl->spans)
			    newspans = (Xgli_span_2d*) realloc (
			  	(char*)newspanl->spans, 
				ysizes[index]*sizeof(Xgli_span_2d));
			else
			    newspans = (Xgli_span_2d*) 
				malloc(ysizes[index]*sizeof(Xgli_span_2d));
			if (!newspans)
			{
			    int	l;

			    for (l = 0; l < ylength; l++)
			    {
				delete (yspans[l].spans);
			    }
			    delete (yspans);
			    disposeSpanGroup (sgroup);
			    return;
			}
			newspanl->spans = newspans;
		    }
		    newspanl->spans[newspanl->num_spans] = *spans;
		    (newspanl->num_spans)++;
		} /* if y value of span in range */
	    } /* for k through spans in Spanlist */
	    count += (int)(spanlist->num_spans);
	    delete(spanlist->spans);
	    spanlist->spans = NULL;
	} /* for j through span lists in span group */
	delete(spang->span_lists);
	spang->span_lists = NULL;
    } /* for i thorough span groups in Xgli_lspan_group */
    delete(sgroup->span_groups);
    sgroup->span_groups = NULL;

    /* Now sort by x and uniquify each bucket into the final array */
    slist->spans = (Xgli_span_2d*) new Xgli_span_2d[count];
    if (!slist->spans)
    {
	    int	i;

	    for (i = 0; i < ylength; i++)
		delete (yspans[i].spans);
	    delete (yspans);
	    return;
    }
    count = 0;
    for (i = 0; i != ylength; i++) {
	int ycount = (int)yspans[i].num_spans;
	if (ycount > 0) {
	    if (ycount > 1) {
	        QuickSortSpansX(yspans[i].spans, ycount);
	        count += UniquifySpansX(&(yspans[i]), &(slist->spans[count]));
	    } else {
	        slist->spans[count] = yspans[i].spans[0];
	        count++;
	    }
	    delete(yspans[i].spans);
        }
    }
    slist->num_spans = count;
    delete(yspans);
    delete(ysizes);

}

/* combine several span list in the span group into one single span list */

void XgliCombineSpans(Xgli_lspan_group* sg, Xgli_span_list_2d* spanlist)
{
int  totspans = 0;
Xgli_span_2d *curSpan;

    for(int i = 0; i < sg->num_groups; i++) 
	for(int j = 0; j < sg->span_groups[i].num_lists; j++)
	    totspans += (int)sg->span_groups[i].span_lists[j].num_spans;

    spanlist->spans = curSpan = new Xgli_span_2d[totspans];
    spanlist->num_spans = totspans;

    for(i = 0; i < sg->num_groups; i++) {
        for(int j = 0; j < sg->span_groups[i].num_lists; j++) {
	    for(int k = 0; k < sg->span_groups[i].span_lists[j].num_spans; k++)
	        *curSpan++ = sg->span_groups[i].span_lists[j].spans[k];
	    delete sg->span_groups[i].span_lists[j].spans;
	}
	delete sg->span_groups[i].span_lists;
    }
    delete sg->span_groups;
}

static void disposeSpanGroup(Xgli_lspan_group* sg)
{
int i, j;

    for(i = 0; i < sg->num_groups; i++) {
	for(j = 0; j < sg->span_groups[i].num_lists; j++)
	    delete sg->span_groups[i].span_lists[j].spans;
	delete sg->span_groups[i].span_lists;
    }
    delete sg->span_groups;
}
