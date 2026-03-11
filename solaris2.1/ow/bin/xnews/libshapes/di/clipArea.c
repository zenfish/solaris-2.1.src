#ifndef lint
static char sccsid[] = "@(#)clipArea.c 1.16 89/03/20 Copyright 1988 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	 @@@  @      @@@  @@@@    @@@   @@@@   @@@@@   @@@
 *	@     @       @   @   @  @   @  @   @  @      @   @
 *	@     @       @   @@@@   @@@@@  @@@@   @@@@   @@@@@
 *	@     @       @   @      @   @  @  @   @      @   @
 *	 @@@  @@@@@  @@@  @      @   @  @   @  @@@@@  @   @
 *
 * Area clipping to context view volume/area. 2D context view
 * area clipping is be based on the Sutherland - Hodgman algorithm.
 *
 * REMIND: Another important issue is properly adding edges generated
 * by the clipper such that the interior as defined by the
 * area fill rule is preserved. This problem needs to be
 * looked into further.
 *
 ****/

#include "di/shapes.h"
#include "di/fb_render.h"
#include "di/sh_ET.h"
#include "di/clip.h"
#include "sh_TRANS.h"

#define INSERT_EDGE(e1, e2, laste) {		\
	e1->nxt = Get_Et(FB_et, ET_LAST);	\
	e1 = e1->nxt; 				\
	e1->nxt = e2;				\
	Set_Et(FB_et, ET_LAST, laste);		\
	End_Et(et);				\
}

#ifndef	NO_VIEW_CLIP
/****
 *
 *  sh_clip_area_f2d(et, ctx)
 *	clips the area defined by edge table "et" against the
 *	context clip boundry as posted in global rendering context
 *	variables sh_{x,y}{min,max}. "ctx", for clip planes, determines
 *	which edges of the ctx clip rectangle are clipped against.
 *
 ****/
int
sh_fb_clip_area_f2d (et, ctx)
FAST	ET	et;	/* edge table to be view clipped */
	CONTEXT	ctx;	/* Rendering context */
{
	POLY_EDGE	*sh_edge_clip_curve_2d();

FAST	POLY_EDGE	*edge,		/* -> active edge in et being clipped */
			*prev_edge,	/* -> previously active edge in et */
		 	*cur_edge;
FAST	float		clip_edge;	/* active view clipping edge */
FAST	float		outgoing_x,	/* x,y intersection coordinates of */
			outgoing_y;	/* the last outgoing edge of et */
FAST	Unsgn16		oc;		/* et active edge out code */
FAST	Unsgn8		outgoing_edge;	/* first visble edge flag */
FAST	Unsgn8		close_required;	/* flag "1st incoming" special case */
FAST	float		incoming_x,	/* x,y inter coord of incoming edge */
			incoming_y;	/* prior to an outgoing edge */
FAST	Unsgn32		cp = FB_clip_planes;   /* clip planes code */
/*
 * clip edge table against xmin/left clip boundry/edge.
 */
	if (cp & CTX_CLIP_LEFT)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_xminf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {

	      edge = edge->nxt;

	     /*
	      * clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_LEFT;
		 if (!(edge = sh_edge_clip_curve_2d (edge, prev_edge, ctx)))
		   break;
	        }

	     /*
	      * Determine edge status w/ respect to the clip boundary.
	      */
	      oc = (edge->xstart.f < clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->xend.f < clip_edge) oc |= OUTGOING;

	      /*
	       * xstart outside of view boundary, xend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Vertical(edge->xstart.f, edge->ystart.f, 
				    edge->xend.f, edge->yend.f, 
				    clip_edge, 
				    edge->xstart.f, edge->ystart.f);
		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt(cur_edge, 
				   outgoing_x, outgoing_y,
		    		   edge->xstart.f, edge->ystart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * xstart inside of view boundary, xend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Vertical(edge->xstart.f, edge->ystart.f, 
				    edge->xend.f, edge->yend.f, 
				    clip_edge, 
				    outgoing_x, outgoing_y);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt (cur_edge,
	 		      outgoing_x, outgoing_y,
			      incoming_x, incoming_y);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
/*
 * clip edge table against xmax/right clip boundry/edge.
 */
	if (cp & CTX_CLIP_RIGHT)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_xmaxf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {

	      edge = edge->nxt;

	     /*
	      * Clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_RIGHT;
		 if (!(edge = sh_edge_clip_curve_2d (edge, prev_edge, ctx)))
		   break;
	        }

	     /*
	      * Determine edge status w/ respect to the clip boundary.
	      */
	      oc = (edge->xstart.f > clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->xend.f > clip_edge) oc |= OUTGOING;

	      /*
	       * xstart outside of view boundary, xend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Vertical(edge->xstart.f, edge->ystart.f, 
				    edge->xend.f, edge->yend.f, 
				    clip_edge, 
				    edge->xstart.f, edge->ystart.f);
		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt(cur_edge, 
				   outgoing_x, outgoing_y,
		    		   edge->xstart.f, edge->ystart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * xstart inside of view boundary, xend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Vertical(edge->xstart.f, edge->ystart.f, 
				    edge->xend.f, edge->yend.f, 
				    clip_edge, 
				    outgoing_x, outgoing_y);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }
	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt (cur_edge,
			     outgoing_x, outgoing_y,
			     incoming_x, incoming_y);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
/*
 * clip edge table against ymin/top clip boundry/edge.
 */
	if (cp & CTX_CLIP_TOP)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_yminf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {

	      edge = edge->nxt;

	     /*
	      * Clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_TOP;
		 if (!(edge = sh_edge_clip_curve_2d (edge, prev_edge, ctx)))
		   break;
	        }

	     /*
	      * Determine edge status w/ respect to the clip boundary.
	      */
	      oc = (edge->ystart.f < clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->yend.f < clip_edge) oc |= OUTGOING;

	      /*
	       * ystart outside of view boundary, yend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Horizontal(edge->xstart.f, edge->ystart.f, 
				      edge->xend.f, edge->yend.f, 
				      clip_edge, 
				      edge->xstart.f, edge->ystart.f);
		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt(cur_edge, 
				   outgoing_x, outgoing_y,
		    		   edge->xstart.f, edge->ystart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * ystart inside of view boundary, yend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Horizontal(edge->xstart.f, edge->ystart.f, 
				      edge->xend.f, edge->yend.f, 
				      clip_edge, 
				      outgoing_x, outgoing_y);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }
	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt (cur_edge,
			     outgoing_x, outgoing_y,
			     incoming_x, incoming_y);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
/*
 * clip edge table against ymax/bottom clip boundry/edge.
 */
	if (cp & CTX_CLIP_BOTTOM)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_ymaxf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {

	      edge = edge->nxt;

	     /*
	      * Clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_BOTTOM;
		 if (!(edge = sh_edge_clip_curve_2d (edge, prev_edge, ctx)))
		   break;
	        }
	     /*
	      * Determine edge status w/ respect to the clip boundary.
	      */
	      oc = (edge->ystart.f > clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->yend.f > clip_edge) oc |= OUTGOING;

	      /*
	       * ystart outside of view boundary, yend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Horizontal(edge->xstart.f, edge->ystart.f, 
				      edge->xend.f, edge->yend.f, 
				      clip_edge, 
				      edge->xstart.f, edge->ystart.f);
		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt(cur_edge, 
				   outgoing_x, outgoing_y,
		    		   edge->xstart.f, edge->ystart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * ystart inside of view boundary, yend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Horizontal(edge->xstart.f, edge->ystart.f, 
				      edge->xend.f, edge->yend.f, 
				      clip_edge, 
				      outgoing_x, outgoing_y);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt (cur_edge,
			     outgoing_x, outgoing_y,
			     incoming_x, incoming_y);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
	End_Et(et);
	FB_clip_planes = cp;

	return;
}


/****
 *
 *  sh_clip_area_f3d(et, ctx)
 *	clips the area defined by edge table "et" against the
 *	context clip boundry as posted in global rendering context
 *	variables sh_{x,y}{min,max}. "cp", for clip planes, determines
 *	which edges of the ctx clip rectangle are clipped against.
 *
 ****/
int
sh_fb_clip_area_f3d (et, ctx)
FAST	ET	et;	/* edge table to be view clipped */
	CONTEXT	ctx;
{
	POLY_EDGE	*sh_edge_clip_curve_3d();

FAST	POLY_EDGE	*edge,		/* -> active edge in et being clipped */
			*prev_edge,	/* -> previously active edge in et */
		 	*cur_edge;
FAST	float		clip_edge;	/* active view clipping edge */
FAST	float		outgoing_x,	/* x,y,z intersection coordinates of */
			outgoing_y,	/* the last outgoing edge of et */
			outgoing_z;
FAST	Unsgn16		oc;		/* et active edge out code */
FAST	Unsgn8		outgoing_edge;	/* first visble edge flag */
FAST	Unsgn8		close_required;	/* flag "1st incoming" special case */
FAST	float		incoming_x,	/* x,y,z inter coord of incoming edge */
			incoming_y,	/* prior to an outgoing edge */
			incoming_z;
FAST	Unsgn32	cp = FB_clip_planes;	/* clip planes code */

	End_Et(et);                          /* terminate edge table */
/*
 * clip edge table against xmin/left clip boundry/edge.
 */
	if (cp & CTX_CLIP_LEFT)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_xminf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {
	      edge = edge->nxt;

	     /*
	      * clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_LEFT;
		 if (!(edge = sh_edge_clip_curve_3d (edge, prev_edge, ctx)))
		   break;
	        }

	      /*
	       * Determine edge status w/ respect to the clip boundary.
	       */
	      oc = (edge->xstart.f < clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->xend.f < clip_edge) oc |= OUTGOING;

	      /*
	       * xstart outside of view boundary, xend is inside view boundary
	       */
	      if (oc == INCOMING)
	        {
		 Clip_Edge_Vertical_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    edge->xstart.f, edge->ystart.f, edge->zstart.f);
		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt_3D(cur_edge, 
			  outgoing_x, outgoing_y, outgoing_z,
			  edge->xstart.f, edge->ystart.f, edge->zstart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    incoming_z = edge->zstart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * xstart inside of view boundary, xend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Vertical_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    outgoing_x, outgoing_y, outgoing_z);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 edge->zend.f = outgoing_z;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt_3D (cur_edge,
		   outgoing_x, outgoing_y, outgoing_z,
		   incoming_x, incoming_y, incoming_z);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
/*
 * clip edge table against xmax/right clip boundry/edge.
 */
	if (cp & CTX_CLIP_RIGHT)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_xmaxf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {
	      edge = edge->nxt;

	     /*
	      * clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_RIGHT;
		 if (!(edge = sh_edge_clip_curve_3d (edge, prev_edge, ctx)))
		   break;
	        }

	      /*
	       * Determine edge status w/ respect to the clip boundary.
	       */
	      oc = (edge->xstart.f > clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->xend.f > clip_edge) oc |= OUTGOING;

	      /*
	       * xstart outside of view boundary, xend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Vertical_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    edge->xstart.f, edge->ystart.f, edge->zstart.f);

		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt_3D(cur_edge,
		          outgoing_x, outgoing_y, outgoing_z,
		          edge->xstart.f, edge->ystart.f, edge->zstart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    incoming_z = edge->zstart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * xstart inside of view boundary, xend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Vertical_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    outgoing_x, outgoing_y, outgoing_z);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 edge->zend.f = outgoing_z;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt_3D (cur_edge,
		   outgoing_x, outgoing_y, outgoing_z,
		   incoming_x, incoming_y, incoming_z);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
/*
 * clip edge table against ymin/top clip boundry/edge.
 */
	if (cp & CTX_CLIP_TOP)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_yminf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {
	      edge = edge->nxt;

	     /*
	      * clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_TOP;
		 if (!(edge = sh_edge_clip_curve_3d (edge, prev_edge, ctx)))
		   break;
	        }

	      /*
	       * Determine edge status w/ respect to the clip boundary.
	       */
	      oc = (edge->ystart.f < clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->yend.f < clip_edge) oc |= OUTGOING;

	      /*
	       * ystart outside of view boundary, yend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Horizontal_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    edge->xstart.f, edge->ystart.f, edge->zstart.f);

		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
	     	    Float_Edge_Flt_3D (cur_edge,
		          outgoing_x, outgoing_y, outgoing_z,
		          edge->xstart.f, edge->ystart.f, edge->zstart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    incoming_z = edge->zstart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * ystart inside of view boundary, yend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Horizontal_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    outgoing_x, outgoing_y, outgoing_z);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 edge->zend.f = outgoing_z;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	     if (close_required)
	       {
		cur_edge = Get_Et(et, ET_CUR); 
		Float_Edge_Flt_3D (cur_edge,
		      outgoing_x, outgoing_y, outgoing_z,
		      incoming_x, incoming_y, incoming_z);
		prev_edge->nxt = Get_Et(et, ET_LAST);
		End_Et(et);
	       }
	  }
/*
 * clip edge table against ymax/bottom clip boundry/edge.
 */
	if (cp & CTX_CLIP_BOTTOM)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_ymaxf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {
	      edge = edge->nxt;

	     /*
	      * clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_BOTTOM;
		 if (!(edge = sh_edge_clip_curve_3d (edge, prev_edge, ctx)))
		   break;
	        }

	      /*
	       * Determine edge status w/ respect to the clip boundary.
	       */
	      oc = (edge->ystart.f > clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->yend.f > clip_edge) oc |= OUTGOING;

	      /*
	       * ystart outside of view boundary, yend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Horizontal_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    edge->xstart.f, edge->ystart.f, edge->zstart.f);

		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
	            Float_Edge_Flt_3D (cur_edge,
		          outgoing_x, outgoing_y, outgoing_z,
		          edge->xstart.f, edge->ystart.f, edge->zstart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    incoming_z = edge->zstart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * ystart inside of view boundary, yend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Horizontal_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    outgoing_x, outgoing_y, outgoing_z);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 edge->zend.f = outgoing_z;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt_3D (cur_edge,
	   	   outgoing_x, outgoing_y, outgoing_z,
		   incoming_x, incoming_y, incoming_z);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }


/*
 * clip edge table against zmin/Front clip boundry/edge.
 */
	if (cp & CTX_CLIP_FRONT)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_zminf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {
	      edge = edge->nxt;

	     /*
	      * clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_FRONT;
		 if (!(edge = sh_edge_clip_curve_3d (edge, prev_edge, ctx)))
		   break;
	        }

	      /*
	       * Determine edge status w/ respect to the clip boundary.
	       */
	      oc = (edge->zstart.f < clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->zend.f < clip_edge) oc |= OUTGOING;

	      /*
	       * zstart outside of view boundary, xend is inside view boundary
	       */
	      if (oc == INCOMING)
	        {
		 Clip_Edge_Z_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    edge->xstart.f, edge->ystart.f, edge->zstart.f);
		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt_3D(cur_edge, 
		          outgoing_x, outgoing_y, outgoing_z,
		          edge->xstart.f, edge->ystart.f, edge->zstart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    incoming_z = edge->zstart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * xstart inside of view boundary, xend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Z_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    outgoing_x, outgoing_y, outgoing_z);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 edge->zend.f = outgoing_z;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt_3D (cur_edge,
		   outgoing_x, outgoing_y, outgoing_z,
		   incoming_x, incoming_y, incoming_z);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
/*
 * clip edge table against zmax/back clip boundry/edge.
 */
	if (cp & CTX_CLIP_BACK)
	  {
           edge = Get_Et(et, ET_START);
	   prev_edge = Get_Et(et, ET_START);
           clip_edge = FB_clip_zmaxf;
           outgoing_edge = 0;
           close_required = 0;
	   while (edge->nxt)
	     {
	      edge = edge->nxt;

	     /*
	      * clip curved edges. Returns a pointer to a line.
	      */
	      if (edge->edge_type & CURVE_EDGE_TYPE)
	        {
		 FB_clip_planes = CTX_CLIP_BACK;
		 if (!(edge = sh_edge_clip_curve_3d (edge, prev_edge, ctx)))
		   break;
	        }

	      /*
	       * Determine edge status w/ respect to the clip boundary.
	       */
	      oc = (edge->zstart.f > clip_edge) ? INCOMING : CLIP_ACCEPT;
	      if (edge->zend.f > clip_edge) oc |= OUTGOING;

	      /*
	       * xstart outside of view boundary, xend is inside view boundary
	       */
	      if (oc == INCOMING)
		{
		 Clip_Edge_Z_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    edge->xstart.f, edge->ystart.f, edge->zstart.f);

		 if (outgoing_edge)
		   {
		    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
		    cur_edge = Get_Et(FB_et, ET_CUR);
		    Float_Edge_Flt_3D(cur_edge,
		          outgoing_x, outgoing_y, outgoing_z,
		          edge->xstart.f, edge->ystart.f, edge->zstart.f);
		    INSERT_EDGE(prev_edge, edge, last_et);
		    outgoing_edge = 0;
		   }
		 else
		   {
		    incoming_x = edge->xstart.f;
		    incoming_y = edge->ystart.f;
		    incoming_z = edge->zstart.f;
		    close_required = 1;
		   }
		 prev_edge = edge;
		}

	      /*
	       * xstart inside of view boundary, xend is outside view boundary
	       */
	      else if (oc == OUTGOING)
		{
		 Clip_Edge_Z_3D(
		    edge->xstart.f, edge->ystart.f, edge->zstart.f,
		    edge->xend.f, edge->yend.f, edge->zend.f,
		    clip_edge, 
		    outgoing_x, outgoing_y, outgoing_z);
		 edge->xend.f = outgoing_x;
		 edge->yend.f = outgoing_y;
		 edge->zend.f = outgoing_z;
		 outgoing_edge = 1;
		 prev_edge = edge;
		}

	      /*
	       * Edge is completly outside the view clip boundary.
	       * For now, remove edge from edge table. Note that more
	       * is required for winding rule area fill rules.
	       */
	      else if (oc == (INCOMING | OUTGOING))
		{
		 prev_edge->nxt = edge->nxt;
		}
		else prev_edge = edge;
	     }

	   if (close_required)
	     {
	      cur_edge = Get_Et(et, ET_CUR); 
	      Float_Edge_Flt_3D (cur_edge,
		   outgoing_x, outgoing_y, outgoing_z,
		   incoming_x, incoming_y, incoming_z);
	      prev_edge->nxt = Get_Et(et, ET_LAST);
	      End_Et(et);
	     }
	  }
	End_Et(et);
	FB_clip_planes = cp;
}



/****
 *
 *  sh_clip_area_f3h(et, ctx)
 *	clips the area defined by edge table "et" against the
 *	'W' of each edge
 *	"cp", for clip planes, determines
 *	which edges of the ctx clip volume are clipped against.
 *
 ****/
int
sh_fb_clip_area_f3h (et, ctx)
FAST	ET	et;	/* edge table to be view clipped */
	CONTEXT	ctx;
{
FAST	POLY_EDGE	*ce,		/* -> active edge in et being clipped */
			*prev_ed,	/* -> previously active edge in et */
		 	*cur_ed;
FAST	float		out_x,		/* x,y,z intersection coordinates of */
			out_y,		/* the last outgoing edge of et */
			out_z,
			out_w;
FAST	Unsgn16		oc;		/* et active edge out code */
	Unsgn8		out_flag;	/* first visble edge flag */
	Unsgn8		close_required;	/* flag "1st incoming" special case */
FAST	float		in_x,		/* x,y,z inter coord of incoming edge */
			in_y,		/* prior to an outgoing edge */
			in_z,
			in_w;
FAST	float		t;
FAST	Unsgn32		cp = FB_clip_planes;	/* clip planes code */

   End_Et(et);                          /* terminate edge table */

/*
 * clip edge table against xmin/left clip boundry/edge.
 */
   if (cp & CTX_CLIP_LEFT)
    {
     ce = Get_Et(et, ET_START);
     prev_ed = (POLY_EDGE *) NULL;
     out_flag = 0;
     close_required = 0;
     while (ce->nxt)
       {
	ce = ce->nxt;
	/*
	 * Determine edge status w/ respect to W.
	 * Clipping limits is  (w+x) must be positive fo
	 * the point to lay within the clipping plane.
	 */
	oc = ( ce->xstart.f < -(ce->wstart.f)) ? INCOMING : CLIP_ACCEPT;
	if ( ce->xend.f < -(ce->wend.f)) oc |= OUTGOING;

	/*
	 * xstart outside of view boundary, xend is inside view boundary
	 */
	if (oc == INCOMING)
	 {
	  t = (ce->wstart.f + ce->xstart.f)/
	     ((ce->wstart.f + ce->xstart.f)-(ce->wend.f + ce->xend.f));
	  ce->xstart.f += t * (ce->xend.f - ce->xstart.f);
	  ce->ystart.f += t * (ce->yend.f - ce->ystart.f);
	  ce->zstart.f += t * (ce->zend.f - ce->zstart.f);
	  ce->wstart.f += t * (ce->wend.f - ce->wstart.f);

	  if (out_flag)
	   {
	    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
	    cur_ed = Get_Et(FB_et, ET_CUR);
	    Float_Edge_Flt_3H(cur_ed, out_x, out_y, out_z, out_w,
	       ce->xstart.f, ce->ystart.f, ce->zstart.f, ce->wstart.f);
	    INSERT_EDGE(prev_ed, ce, last_et);
	    out_flag = 0;
	    } else
	    {
	     in_x = ce->xstart.f;
	     in_y = ce->ystart.f;
	     in_z = ce->zstart.f;
	     in_w = ce->wstart.f;
	     close_required = 1;
	    }
	  prev_ed = ce;
	 }
	 /*
	  * xstart inside of view boundary, xend is outside view boundary
	  */
	else
	if (oc == OUTGOING)
	 {
	  t = (ce->wstart.f + ce->xstart.f)/
	     ((ce->wstart.f + ce->xstart.f)-(ce->wend.f + ce->xend.f));
	  out_x = ce->xend.f = ce->xstart.f + t*(ce->xend.f - ce->xstart.f);
	  out_y = ce->yend.f = ce->ystart.f + t*(ce->yend.f - ce->ystart.f);
	  out_z = ce->zend.f = ce->zstart.f + t*(ce->zend.f - ce->zstart.f);
	  out_w = ce->wend.f = ce->wstart.f + t*(ce->wend.f - ce->wstart.f);
	  out_flag = 1;
	  prev_ed = ce;
	 }

	/*
	 * Edge is completly outside the view clip boundary.
	 * For now, remove edge from edge table. Note that more
	 * is required for winding rule area fill rules.
	 */
	else
	if (oc == (INCOMING | OUTGOING))
	 {
	  if (prev_ed) prev_ed->nxt = ce->nxt;
	    else et->ET_START->nxt = ce->nxt;
	 }
	else
	prev_ed = ce;
       }

       if (close_required)
        {
	 cur_ed = Get_Et(et, ET_CUR); 
	 Float_Edge_Flt_3H (cur_ed, out_x, out_y, out_z, out_w,
	   		    in_x, in_y, in_z, in_w);
	 prev_ed->nxt = Get_Et(et, ET_LAST);
	 End_Et(et);
	}
    }


/*
 * clip edge table against xmax/right clip boundry/edge.
 */
   if (cp & CTX_CLIP_RIGHT)
    {
     ce = Get_Et(et, ET_START);
     prev_ed = (POLY_EDGE *) NULL;
     out_flag = 0;
     close_required = 0;
     while (ce->nxt)
       {
	ce = ce->nxt;
	/*
	 * Determine edge status w/ respect to W.
	 * Clipping limits is  (w-x) must be positive for
	 * the point to lay within the clipping plane.
	 */
	oc = (ce->xstart.f > ce->wstart.f) ? INCOMING : CLIP_ACCEPT;
	if (ce->xend.f > ce->wend.f) oc |= OUTGOING;

	/*
	 * xstart outside of view boundary, xend is inside view boundary
	 */
	if (oc == INCOMING)
	 {
	  t = (ce->wstart.f - ce->xstart.f)/
	     ((ce->wstart.f - ce->xstart.f) - (ce->wend.f - ce->xend.f));
	  ce->xstart.f += t * (ce->xend.f - ce->xstart.f);
	  ce->ystart.f += t * (ce->yend.f - ce->ystart.f);
	  ce->zstart.f += t * (ce->zend.f - ce->zstart.f);
	  ce->wstart.f += t * (ce->wend.f - ce->wstart.f);

	  if (out_flag)
	   {
	    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
	    cur_ed = Get_Et(FB_et, ET_CUR);
	    Float_Edge_Flt_3H(cur_ed, out_x, out_y, out_z, out_w,
	       ce->xstart.f, ce->ystart.f, ce->zstart.f, ce->wstart.f);
	    INSERT_EDGE(prev_ed, ce, last_et);
	    out_flag = 0;
	    } else
	    {
	     in_x = ce->xstart.f;
	     in_y = ce->ystart.f;
	     in_z = ce->zstart.f;
	     in_w = ce->wstart.f;
	     close_required = 1;
	    }
	  prev_ed = ce;
	 }
	 /*
	  * xstart inside of view boundary, xend is outside view boundary
	  */
	else
	if (oc == OUTGOING)
	 {
	  t = (ce->wstart.f - ce->xstart.f)/
	     ((ce->wstart.f - ce->xstart.f) - (ce->wend.f - ce->xend.f));
	  out_x = ce->xend.f = ce->xstart.f + t*(ce->xend.f - ce->xstart.f);
	  out_y = ce->yend.f = ce->ystart.f + t*(ce->yend.f - ce->ystart.f);
	  out_z = ce->zend.f = ce->zstart.f + t*(ce->zend.f - ce->zstart.f);
	  out_w = ce->wend.f = ce->wstart.f + t*(ce->wend.f - ce->wstart.f);

	  out_flag = 1;
	  prev_ed = ce;
	 }

	/*
	 * Edge is completly outside the view clip boundary.
	 * For now, remove edge from edge table. Note that more
	 * is required for winding rule area fill rules.
	 */
	else
	if (oc == (INCOMING | OUTGOING))
	 {
	  if (prev_ed) prev_ed->nxt = ce->nxt;
	    else et->ET_START->nxt = ce->nxt;
	 }
	else
	prev_ed = ce;
       }

       if (close_required)
        {
	 cur_ed = Get_Et(et, ET_CUR); 
	 Float_Edge_Flt_3H (cur_ed, out_x, out_y, out_z, out_w,
	   		    in_x, in_y, in_z, in_w);
	 prev_ed->nxt = Get_Et(et, ET_LAST);
	 End_Et(et);
	}
    }



/*
 * clip edge table against ymin/top clip boundry/edge.
 */
   if (cp & CTX_CLIP_TOP)
    {
     ce = Get_Et(et, ET_START);
     prev_ed = (POLY_EDGE *) NULL;
     out_flag = 0;
     close_required = 0;
     while (ce->nxt)
       {
	ce = ce->nxt;
	/*
	 * Determine edge status w/ respect to W.
	 * Clipping limits is  (w-y) must be positive for
	 * the point to lay within the clipping plane.
	 */
	oc = (ce->ystart.f > ce->wstart.f) ? INCOMING : CLIP_ACCEPT;
	if (ce->yend.f > ce->wend.f) oc |= OUTGOING;

	/*
	 * xstart outside of view boundary, xend is inside view boundary
	 */
	if (oc == INCOMING)
	 {
	  t = (ce->wstart.f - ce->ystart.f)/
	     ((ce->wstart.f - ce->ystart.f) - (ce->wend.f - ce->yend.f));
	  ce->xstart.f += t * (ce->xend.f - ce->xstart.f);
	  ce->ystart.f += t * (ce->yend.f - ce->ystart.f);
	  ce->zstart.f += t * (ce->zend.f - ce->zstart.f);
	  ce->wstart.f += t * (ce->wend.f - ce->wstart.f);

	  if (out_flag)
	   {
	    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
	    cur_ed = Get_Et(FB_et, ET_CUR);
	    Float_Edge_Flt_3H(cur_ed, out_x, out_y, out_z, out_w,
	       ce->xstart.f, ce->ystart.f, ce->zstart.f, ce->wstart.f);
	    INSERT_EDGE(prev_ed, ce, last_et);
	    out_flag = 0;
	    } else
	    {
	     in_x = ce->xstart.f;
	     in_y = ce->ystart.f;
	     in_z = ce->zstart.f;
	     in_w = ce->wstart.f;
	     close_required = 1;
	    }
	  prev_ed = ce;
	 }
	 /*
	  * xstart inside of view boundary, xend is outside view boundary
	  */
	else
	if (oc == OUTGOING)
	 {
	  t = (ce->wstart.f - ce->ystart.f)/
	     ((ce->wstart.f - ce->ystart.f) - (ce->wend.f - ce->yend.f));
	  out_x = ce->xend.f = ce->xstart.f + t*(ce->xend.f - ce->xstart.f);
	  out_y = ce->yend.f = ce->ystart.f + t*(ce->yend.f - ce->ystart.f);
	  out_z = ce->zend.f = ce->zstart.f + t*(ce->zend.f - ce->zstart.f);
	  out_w = ce->wend.f = ce->wstart.f + t*(ce->wend.f - ce->wstart.f);

	  out_flag = 1;
	  prev_ed = ce;
	 }

	/*
	 * Edge is completly outside the view clip boundary.
	 * For now, remove edge from edge table. Note that more
	 * is required for winding rule area fill rules.
	 */
	else
	if (oc == (INCOMING | OUTGOING))
	 {
	  if (prev_ed) prev_ed->nxt = ce->nxt;
	    else et->ET_START->nxt = ce->nxt;
	 }
	else
	prev_ed = ce;
       }

       if (close_required)
        {
	 cur_ed = Get_Et(et, ET_CUR); 
	 Float_Edge_Flt_3H (cur_ed, out_x, out_y, out_z, out_w,
	   		    in_x, in_y, in_z, in_w);
	 prev_ed->nxt = Get_Et(et, ET_LAST);
	 End_Et(et);
	}
    }


/*
 * clip edge table against ymax/BOTTOM clip boundry/edge.
 */
   if (cp & CTX_CLIP_BOTTOM)
    {
     ce = Get_Et(et, ET_START);
     prev_ed = (POLY_EDGE *) NULL;
     out_flag = 0;
     close_required = 0;
     while (ce->nxt)
       {
	ce = ce->nxt;
	/*
	 * Determine edge status w/ respect to W.
	 * Clipping limits is  (w+y) must be positive fo
	 * the point to lay within the clipping plane.
	 */
	oc = (ce->ystart.f < -(ce->wstart.f)) ? INCOMING : CLIP_ACCEPT;
	if (ce->yend.f < -(ce->wend.f)) oc |= OUTGOING;

	/*
	 * xstart outside of view boundary, xend is inside view boundary
	 */
	if (oc == INCOMING)
	 {
	  t = (ce->wstart.f + ce->ystart.f)/
	     ((ce->wstart.f + ce->ystart.f)-(ce->wend.f + ce->yend.f));
	  ce->xstart.f += t * (ce->xend.f - ce->xstart.f);
	  ce->ystart.f += t * (ce->yend.f - ce->ystart.f);
	  ce->zstart.f += t * (ce->zend.f - ce->zstart.f);
	  ce->wstart.f += t * (ce->wend.f - ce->wstart.f);

	  if (out_flag)
	   {
	    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
	    cur_ed = Get_Et(FB_et, ET_CUR);
	    Float_Edge_Flt_3H(cur_ed, out_x, out_y, out_z, out_w,
	       ce->xstart.f, ce->ystart.f, ce->zstart.f, ce->wstart.f);
	    INSERT_EDGE(prev_ed, ce, last_et);
	    out_flag = 0;
	    } else
	    {
	     in_x = ce->xstart.f;
	     in_y = ce->ystart.f;
	     in_z = ce->zstart.f;
	     in_w = ce->wstart.f;
	     close_required = 1;
	    }
	  prev_ed = ce;
	 }
	 /*
	  * xstart inside of view boundary, xend is outside view boundary
	  */
	else
	if (oc == OUTGOING)
	 {
	  t = (ce->wstart.f + ce->ystart.f)/
	     ((ce->wstart.f + ce->ystart.f)-(ce->wend.f + ce->yend.f));
	  out_x = ce->xend.f = ce->xstart.f + t*(ce->xend.f - ce->xstart.f);
	  out_y = ce->yend.f = ce->ystart.f + t*(ce->yend.f - ce->ystart.f);
	  out_z = ce->zend.f = ce->zstart.f + t*(ce->zend.f - ce->zstart.f);
	  out_w = ce->wend.f = ce->wstart.f + t*(ce->wend.f - ce->wstart.f);
	  out_flag = 1;
	  prev_ed = ce;
	 }

	/*
	 * Edge is completly outside the view clip boundary.
	 * For now, remove edge from edge table. Note that more
	 * is required for winding rule area fill rules.
	 */
	else
	if (oc == (INCOMING | OUTGOING))
	 {
	  if (prev_ed) prev_ed->nxt = ce->nxt;
	    else et->ET_START->nxt = ce->nxt;
	 }
	else
	prev_ed = ce;
       }

       if (close_required)
        {
	 cur_ed = Get_Et(et, ET_CUR); 
	 Float_Edge_Flt_3H (cur_ed, out_x, out_y, out_z, out_w,
	   		    in_x, in_y, in_z, in_w);
	 prev_ed->nxt = Get_Et(et, ET_LAST);
	 End_Et(et);
	}
    }


/*
 * clip edge table against zmin/FRONT clip boundry/edge.
 */
   if (cp & CTX_CLIP_FRONT)
    {
     ce = Get_Et(et, ET_START);
     prev_ed = (POLY_EDGE *) NULL;
     out_flag = 0;
     close_required = 0;
     while (ce->nxt)
       {
	ce = ce->nxt;
	/*
	 * Determine edge status w/ respect to W.
	 * Clipping limits is  z must be positive fo
	 * the point to lay within the clipping plane.
	 */
	oc = (ce->zstart.f < 0 ) ? INCOMING : CLIP_ACCEPT;
	if (ce->zend.f < 0) oc |= OUTGOING;

	/*
	 * zstart outside of view boundary, zend is inside view boundary
	 */
	if (oc == INCOMING)
	 {
	  t = (ce->zstart.f)/ (ce->zstart.f - ce->zend.f);
	  ce->xstart.f += t * (ce->xend.f - ce->xstart.f);
	  ce->ystart.f += t * (ce->yend.f - ce->ystart.f);
	  ce->zstart.f += t * (ce->zend.f - ce->zstart.f);
	  ce->wstart.f += t * (ce->wend.f - ce->wstart.f);

	  if (out_flag)
	   {
	    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
	    cur_ed = Get_Et(FB_et, ET_CUR);
	    Float_Edge_Flt_3H(cur_ed, out_x, out_y, out_z, out_w,
	       ce->xstart.f, ce->ystart.f, ce->zstart.f, ce->wstart.f);
	    INSERT_EDGE(prev_ed, ce, last_et);
	    out_flag = 0;
	    } else
	    {
	     in_x = ce->xstart.f;
	     in_y = ce->ystart.f;
	     in_z = ce->zstart.f;
	     in_w = ce->wstart.f;
	     close_required = 1;
	    }
	  prev_ed = ce;
	 }
	 /*
	  * zstart inside of view boundary, zend is outside view boundary
	  */
	else
	if (oc == OUTGOING)
	 {
	  t = (ce->zstart.f)/ (ce->zstart.f - ce->zend.f);
	  out_x = ce->xend.f = ce->xstart.f + t*(ce->xend.f - ce->xstart.f);
	  out_y = ce->yend.f = ce->ystart.f + t*(ce->yend.f - ce->ystart.f);
	  out_z = ce->zend.f = ce->zstart.f + t*(ce->zend.f - ce->zstart.f);
	  out_w = ce->wend.f = ce->wstart.f + t*(ce->wend.f - ce->wstart.f);
	  out_flag = 1;
	  prev_ed = ce;
	 }

	/*
	 * Edge is completly outside the view clip boundary.
	 * For now, remove edge from edge table. Note that more
	 * is required for winding rule area fill rules.
	 */
	else
	if (oc == (INCOMING | OUTGOING))
	 {
	  if (prev_ed) prev_ed->nxt = ce->nxt;
	    else et->ET_START->nxt = ce->nxt;
	 }
	else
	prev_ed = ce;
       }

       if (close_required)
        {
	 cur_ed = Get_Et(et, ET_CUR); 
	 Float_Edge_Flt_3H (cur_ed, out_x, out_y, out_z, out_w,
	   		    in_x, in_y, in_z, in_w);
	 prev_ed->nxt = Get_Et(et, ET_LAST);
	 End_Et(et);
	}
    }


/*
 * clip edge table against zmax/BACK clip boundry/edge.
 */
   if (cp & CTX_CLIP_BACK)
    {
     ce = Get_Et(et, ET_START);
     prev_ed = (POLY_EDGE *) NULL;
     out_flag = 0;
     close_required = 0;
     while (ce->nxt)
       {
	ce = ce->nxt;
	/*
	 * Determine edge status w/ respect to W.
	 * Clipping limits is  (w-z) must be positive fo
	 * the point to lay within the clipping plane.
	 */
	oc = (ce->zstart.f > ce->wstart.f ) ? INCOMING : CLIP_ACCEPT;
	if (ce->zend.f > ce->wend.f) oc |= OUTGOING;

	/*
	 * zstart outside of view boundary, zend is inside view boundary
	 */
	if (oc == INCOMING)
	 {
	  t = (ce->wstart.f - ce->zstart.f)/
	     ((ce->wstart.f - ce->zstart.f) - (ce->wend.f - ce->zend.f));
	  ce->xstart.f += t * (ce->xend.f - ce->xstart.f);
	  ce->ystart.f += t * (ce->yend.f - ce->ystart.f);
	  ce->zstart.f += t * (ce->zend.f - ce->zstart.f);
	  ce->wstart.f += t * (ce->wend.f - ce->wstart.f);

	  if (out_flag)
	   {
	    POLY_EDGE *last_et = Get_Et(FB_et, ET_LAST);
	    cur_ed = Get_Et(FB_et, ET_CUR);
	    Float_Edge_Flt_3H(cur_ed, out_x, out_y, out_z, out_w,
	       ce->xstart.f, ce->ystart.f, ce->zstart.f, ce->wstart.f);
	    INSERT_EDGE(prev_ed, ce, last_et);
	    out_flag = 0;
	    } else
	    {
	     in_x = ce->xstart.f;
	     in_y = ce->ystart.f;
	     in_z = ce->zstart.f;
	     in_w = ce->wstart.f;
	     close_required = 1;
	    }
	  prev_ed = ce;
	 }
	 /*
	  * zstart inside of view boundary, zend is outside view boundary
	  */
	else
	if (oc == OUTGOING)
	 {
	  t = (ce->wstart.f - ce->zstart.f)/
	     ((ce->wstart.f - ce->zstart.f) - (ce->wend.f - ce->zend.f));
	  out_x = ce->xend.f = ce->xstart.f + t*(ce->xend.f - ce->xstart.f);
	  out_y = ce->yend.f = ce->ystart.f + t*(ce->yend.f - ce->ystart.f);
	  out_z = ce->zend.f = ce->zstart.f + t*(ce->zend.f - ce->zstart.f);
	  out_w = ce->wend.f = ce->wstart.f + t*(ce->wend.f - ce->wstart.f);
	  out_flag = 1;
	  prev_ed = ce;
	 }

	/*
	 * Edge is completly outside the view clip boundary.
	 * For now, remove edge from edge table. Note that more
	 * is required for winding rule area fill rules.
	 */
	else
	if (oc == (INCOMING | OUTGOING))
	 {
	  if (prev_ed) prev_ed->nxt = ce->nxt;
	    else et->ET_START->nxt = ce->nxt;
	 }
	else
	prev_ed = ce;
       }

       if (close_required)
        {
	 cur_ed = Get_Et(et, ET_CUR); 
	 Float_Edge_Flt_3H (cur_ed, out_x, out_y, out_z, out_w,
	   		    in_x, in_y, in_z, in_w);
	 prev_ed->nxt = Get_Et(et, ET_LAST);
	 End_Et(et);
	}
    }
   End_Et(et);
   FB_clip_planes = cp;

   /* finishing up with perspective divide and VDC mapping */
   vdc_xform(ctx, et);
}


/* vdc_xform(ctx, et);
 * To go through all the edges in the edge table, do the perspective
 * divide and transform it through the Inverse of the normalized
 * transform and VDC.
 * The product of N_inv and VDC is stored in ctx_Ncat.
 */
static
vdc_xform(ctx, et)
FAST	CONTEXT ctx;
FAST	ET et;		/* edge table to be process */
{
FAST TRANSFORM trans = ctx->ctx_Ncat;
FAST	POLY_EDGE *edge;
FAST	float x, y, *mp;
FAST	float	xorg = floatfr(FB_xorg);
FAST	float	yorg = floatfr(FB_yorg);


	edge = Get_Et(et, ET_START);
	while(edge->nxt){
	  edge = edge->nxt;

/* Do the perspective divide */
	  edge->xstart.f /= edge->wstart.f;
	  edge->ystart.f /= edge->wstart.f;
	  edge->zstart.f /= edge->wstart.f;
	  edge->xend.f /= edge->wend.f;
	  edge->yend.f /= edge->wend.f;
	  edge->zend.f /= edge->wend.f;

/*
 *        [X Y Z 1] * ctx->ctx_Ncat  = [X' Y' Z' 1]
 * Since the Z value is always ignored when rendering to the screen,
 * we will just calculate the X and Y value and store it back to
 * the edge table.
 */
	  mp = (float *)Get_Transform(ctx->ctx_Ncat, trans_mtx_flt);
	  x = edge->xstart.f * mp[0] + edge->ystart.f * mp[4] +
	      edge->zstart.f * mp[8] + mp[12];
	  y = edge->xstart.f * mp[1] + edge->ystart.f * mp[5] +
	      edge->zstart.f * mp[9] + mp[13];
	  edge->xstart.f = x + xorg;
	  edge->ystart.f = y + yorg;

	  x = edge->xend.f * mp[0] + edge->yend.f * mp[4] +
	      edge->zend.f * mp[8] + mp[12];
	  y = edge->xend.f * mp[1] + edge->yend.f * mp[5] +
	      edge->zend.f * mp[9] + mp[13];
	  edge->xend.f = x + xorg;
	  edge->yend.f = y + yorg;
	}
}



#endif	/* NO_VIEW_CLIP */

