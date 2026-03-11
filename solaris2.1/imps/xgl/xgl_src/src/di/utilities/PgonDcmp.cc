/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PgonDcmp.cc	1.7	92/10/23 SMI"	/* from pgon_dcmp.c 	*/


/*
 * Copyright (c) 1988-1991 by Sun Microsystems, Inc.
 * All Rights Reserved.
 * from prp_pdcmpd.c 4.13 90/11/19 SMI";
 */

// TODO: rewrite this to be MT hot

#include <stdio.h>
#include <malloc.h>
#include <math.h>
#include <values.h>
#include "xgl/xgl.h"

/* vertex struct used by the triangulation code */

#define MAXFLT	MAXFLOAT
#define MINFLT	-MAXFLT
static  float	EPS2 = 0.0001, EPS4 = 0.00001;
static int nsi_size=0;
static int realloc_flag = 0;


typedef struct Nsi_p  {
    float x, y, z;
    float nx, ny, nz;
    float cx, cy, cz;
    int   index;
}Nsi_pt;

typedef  Nsi_pt *Nsi_p_pt;

typedef struct Poly_pt_nsi {
    struct Poly_pt_nsi 		*prev, *next;
    Nsi_pt		*pt2;
} Poly_pt;

typedef struct {        /*Polyline */
    int         npoi;
    Poly_pt   *point2;
    Poly_pt   *p_end;
} Prp_polyline;

typedef struct poly_vert {
    struct poly_vert *prev, *next;
    float       x, y, z;
    float       nx, ny, nz;
    float       cx,cy, cz;
    int         index;
}Path_vert;

union vtx_type  {
    Path_vert   *vtx_list;
    Poly_pt     *vtx_list_nsi;
};

struct act_p {          /* Active polyline list */
    struct act_p        *act_lt;
    struct act_p        *act_rt;
    Prp_polyline          *tr_poly;
};

struct extr {           /* Extreme points */
    int         ptype;  /*Point type: A-pex or V-pex*/
    int         orientation;
    Poly_pt     *c_pnt; /*Pointer to the boundary point */
    Nsi_pt 	pnt;     /* Boundary point */
    Poly_pt     *p_pnt; /*Pointer to the previous extreme point in the loop */
    int         np_pnt; /*Number of points in the loop to previous extreme
                          point */
    Poly_pt     *n_pnt; /*Pointer to the next extreme point in the loop */
    int         nn_pnt; /*Number of points in the loop to previous extreme
                          point */
    Prp_polyline	        *tr_l;
    Prp_polyline		*tr_r;
};

typedef Prp_polyline      Prp_tr_poly;
typedef struct act_p    Prp_list_act_poly;
typedef struct extr     Prp_extreme_pnt, *Prp_p_extreme_pnt;

typedef struct {
    int         npoi;   /* Total number of extreme points */
    int         nbo;
    int         *ne_pnt; /* pointer to array of numbers of extreme points
                            in the loop */
    Prp_p_extreme_pnt       *extreme;
} Prp_extreme_sort;

typedef struct {
    int         npoi;   /* Total number of extreme points */
    int         nbo;
    Prp_p_extreme_pnt       *extreme;
} Prp_extr_sort;

typedef struct  {            /* Boundary polyline */
    Path_vert	*p_start;
    Path_vert	*p_end;
    int         npoi;
    Path_vert	*point2;
} trim_poly_out;

typedef struct	Prp_polyline *Prp_poly_out;


/* Global Vars */
static int      n_out;
static Poly_pt           *tr_poly_array;
static int               nloop_extr_size=0;
static int              *nloop_extr;
static Prp_extreme_pnt  *extreme_pnt_array;
static Prp_p_extreme_pnt *extreme_p_pnt_array;
static Prp_tr_poly      *tr_poly_d;
static Prp_polyline	*tr_out;
static Prp_polyline     *out_poly;
static Prp_list_act_poly  *l_act_array;
static Nsi_pt           *P_pt_array;
static Poly_pt          *P_array;

static Xgl_pt_list	*out_sp;
static Xgl_pt_f3d	*pt, *norm;
static Xgl_color	*col;

static int		vnf, vcf;

static int		initialized = 0, initialized1 = 0, initialized2 = 0;
static int      	dcmp_n_sp_allocated = 0;
static Xgl_pt_list	*dcmp_sps;
static Xgl_pt_list	*dcmp_sp;
Xgl_color_type          current_color_type;


static int		dcmp_n_vtx_allocated = 0,
			nvtx_list_allocated = 0,
			nvtx_nsi_list_allocated = 0;
static Xgl_color	*dcmp_cols;
static Xgl_pt_f3d	*dcmp_pts;
static Xgl_pt_f3d	*dcmp_norms;
static int		*nvtx_list, *nvtx_nsi_list;
static Path_vert	*vtx_list;
static Poly_pt   	*vtx_list_nsi;
static Nsi_pt           *pt_list_nsi;

static int out_nsp = 0, out_npt = 0;

typedef enum {
    INDIRECT_IN_INDEX,
    DIRECT_IN_INDEX,
    INDIRECT_IN_TC,
    DIRECT_IN_TC
} Ws_mclip_conv_mode;

/* structure used to represent a polygon edge */
typedef struct edge {
    struct edge *next, *up, *down;
    Path_vert   *top_pt;
    Path_vert   *bottom_pt;
    double       inverse_slope;
    double       x_at_cur_y;
    int         flag;           /* LEAVE, ENTER */
} Poly_edge;


/* function declarations */
static void XgliUtPolyscan_d(int, Prp_p_extreme_pnt*);
static void XgliUtRenderPairNsi(Prp_polyline*, Prp_polyline*);
static void XgliUtAddPoint(Path_vert*);
static void XgliUtAddPointNsi(Nsi_pt*);
static void XgliUtCheckTriangleSpace(void);
static Poly_edge* XgliUtAddActiveEdge(Poly_edge*, Poly_edge*, float);
static void XgliUtRenderPair(Poly_edge*, Poly_edge*);
static void XgliUtSortEdges(Poly_edge*, Poly_edge*);

#define	LEAVE		1
#define	ENTER		2
#define HORIZ		4

static Poly_edge	*WEL, *WEL_last;        /* waiting edge list */
static Poly_edge	*enew, *prev, *left, *right;
static Poly_edge        *out_edge_poly;
static Path_vert	*new_vert;


typedef enum {
  YZ_PROJECT = 0,
  ZX_PROJECT,
  XY_PROJECT
} Project_type;

#define FIND_PROJECTION_PLAN(normal,project_type) {                \
    if (_ABS((normal)->x) >= _ABS((normal)->y)) {                  \
        if(_ABS((normal)->x) >= _ABS((normal)->z))                 \
            project_type = YZ_PROJECT;                             \
        else                                                       \
            project_type = XY_PROJECT;                             \
    } else {                                                       \
        if (_ABS((normal)->y) >= _ABS((normal)->z))                \
            project_type = ZX_PROJECT;                             \
        else                                                       \
            project_type = XY_PROJECT;                             \
    }                                                              \
}

/* predicate which is TRUE iff edge e1 is to the right of edge e2 */
#define EDGE_IS_RIGHT_OF_EDGE(e1, e2)					\
    ( ((e1)->x_at_cur_y > (e2)->x_at_cur_y) ||				\
      ( ((e1)->x_at_cur_y == (e2)->x_at_cur_y) &&			\
        ((e1)->inverse_slope < (e2)->inverse_slope) ) )

#define COMPUTE_X_AT_Y(e,cy)						\
    (e)->x_at_cur_y = ((e)->top_pt->y == (cy)) ? (e)->top_pt->x :	\
    (e)->bottom_pt->x + (e)->inverse_slope * ((e)->bottom_pt->y - (cy));

/*----------------------------------------------------------------------*/
/* Intersection of monotone polyline with horizontal line               */
/*----------------------------------------------------------------------*/

static void
XgliUtIntLnPolyDNsi(Prp_polyline	*tr_pol,
		  Nsi_pt	*pnt_1,
		  Poly_pt	*PP_1,
		  int		*npnt1,
		  int		*replace)
{
    Nsi_pt	*pnt1, *P1, *P2, *PP;
    Poly_pt             *P_1, *P_2;
    float               a1,dy;

    pnt1 = pnt_1;
    *replace = 0;
    PP = PP_1->pt2;
    P_1 = tr_pol->point2;
    P_2 = P_1->next;
    *npnt1 = 1;
    while(P_2){ 
	*npnt1 += 1;
	P_2 = P_1->next;
	P1 = P_1->pt2;
	P2 = P_2->pt2;
        if((pnt1->y <= (P1->y+EPS4))&&(pnt1->y >= (P2->y-EPS4))) {
            a1 = P1->y - P2->y;
            PP->y = pnt1->y;
            if(a1 > EPS2) {
		if(pnt1->y >= (P1->y-EPS4)){
		    *PP = *P1;
		    PP_1->prev = P_1->prev;
		    PP_1->next = P_2;
		    *replace = 1;
		    break;
		}
		if(pnt1->y<= (P2->y+EPS4)){
		    *PP = *P2;
                    PP_1->prev = P_1; 
                    PP_1->next = P_2->next; 
                    *replace = 1; 
		    *npnt1 += 1;
                    break; 
                }
		dy = pnt1->y - P2->y;
                PP->x = P2->x + dy*(P1->x - P2->x) /a1;
                PP->z = P2->z + dy*(P1->z - P2->z) /a1;
		if (vnf) {
                    PP->nx = P2->nx + dy*(P1->nx - P2->nx) /a1;
                    PP->ny = P2->ny + dy*(P1->ny - P2->ny) /a1;
		    PP->nz = P2->nz + dy*(P1->nz - P2->nz) /a1;
		}
                if (vcf) {
                    PP->cx = P2->cx + dy*(P1->cx - P2->cx) /a1; 
                    PP->cy = P2->cy + dy*(P1->cy - P2->cy) /a1; 
                    PP->cz = P2->cz + dy*(P1->cz - P2->cz) /a1;
		}
		PP_1->prev = P_1;
		PP_1->next = P_2;
            } else {
		*replace = 1;
		PP_1->prev = P_1->prev;
		P_1 = P_2;
		P_2 = P_1->next;
		while(P_2){
		    *replace += 1;
		    P1 = P_1->pt2;
        	    P2 = P_2->pt2;
        	    if(pnt1->y > (P2->y+EPS4)) {
			*PP = *P1;
			PP_1->next = P_1; 
			*replace -= 1;
			break;
		    }
		    P_1 = P_2;
		    P_2 = P_1->next;
		}
		if(!P_2){
		    *PP = *P1;
                    PP_1->next = 0;
		    break;
		}
            }    
            break;
        }
	P_1 = P_2;
	P_2 = P_1->next;
    }
}
/*----------------------------------------------------------------------*/
/* Sorting of extreme points                                            */
/*----------------------------------------------------------------------*/
static void
XgliUtSortV(int	n_point,
      Prp_p_extreme_pnt *sort_pp)
{
    int                 gap,i,j;
    Prp_p_extreme_pnt   *tmp1,*tmp2,temp,temp1,temp2;

    for (gap = n_point/2; gap > 0; gap /=2)
        for (i = gap; i < n_point; i++)
            for (j = i -gap; j >= 0; j -= gap) {
		tmp1 = sort_pp +j;
		tmp2 = tmp1 + gap;
		temp1 = *tmp1;
		temp2 = *tmp2;
                if ((temp1->c_pnt->pt2->y) > (temp2->c_pnt->pt2->y))
                    break;
		if (((temp1->c_pnt->pt2->y) == (temp2->c_pnt->pt2->y))&&
		   	(temp1->orientation > temp2->orientation))
		    break;
                if (((temp1->c_pnt->pt2->y) == (temp2->c_pnt->pt2->y))&&
                        (temp1->orientation == temp2->orientation)&&
                        ((temp1->c_pnt->pt2->x) < (temp2->c_pnt->pt2->x)))
		    break;
                temp = *tmp1;
                *tmp1 = *tmp2;
                *tmp2 = temp;
            }
}



/* Value interpolation */
static float
XgliUtInterpolV(float u0, float u1, float u, float v0, float v1)
{
    double	vv, du, dv;
    float	v;
    du = u1 - u0;
    dv = v1 - v0;
    if (_ABS(dv) < EPS4) {
 	v = v0;
	return v;
    }
    if (_ABS(du) <EPS4)
	v = v0;
    else {
	vv = dv / du * (u - u0) + v0;
	v = vv;
    }
    return v;
}

/* Point interpolation) */
/*
XgliUtInterpolPt (u0, u1, u, pt0, pt1)
float		u0, u1, u;
Xgl_pt_f3d	*pt0, *pt1;
{
    float		du;
    Xgl_pt_f3d   	*pt;

    du = u1 - u0; 
    if (_ABS(du) < EPS2)
	*pt = *pt0;
    else{
	pt->x = (pt1->x - pt0->x) / du * (u - u0) + pt0->x;
	pt->y = (pt1->y - pt0->y) / du * (u - u0) + pt0->y;
	pt->z = (pt1->z - pt0->z) / du * (u - u0) + pt0->z;
    }
    return (pt);
}
*/


/*
 * M E M O R Y   M A N A G E M E N T
 *
 *  The following macros provide for two types of storage:
 *
 *   MEM_ENSURE sees to it that a block of a fixed size
 *   is available when the code is invoked.  This is the
 *   fastest way to set aside memory, but it requires that
 *   you know at the outset of the procedure how much memory
 *   you will need.
 *
 *   MEM_ALLOC keeps dymanically creating a list of little
 *   linked memory blocks that expand as you need more.  MEM_RESET
 *   lets the program know that it can start again from the
 *   first of the little blocks.
 *
 *   Both schemes have the virture of expanding and never
 *   shrinking, so that eventually this routine has all
 *   the memory it needs.
 */
typedef struct  {   /* used for the XgliUtRenderPair stack */
    /* the following are for render_pair_p */
    Poly_edge   *edge;
    int         on_bot;
/* the following are for render_pair_nsi */
    Poly_pt   *vertex; 
    int          on_right;
} stack_type;
typedef struct DECOMP_MEM_BUFFER {
    struct DECOMP_MEM_BUFFER	*next;
    char			*last;
    char			*cur;
} decomp_mem_buffer;

static decomp_mem_buffer	*new_edges, *new_verts,
				*cur_new_verts, *cur_new_edges;

static Poly_edge		*edge_buf;
static int			edge_buf_size;

static stack_type		*stack = NULL;  /* used by XgliUtRenderPair */
static int			stack_size = 0;

#define MEM_CHUNK_SIZE 10  /* number of sizeof() to allocate for each heap */

#define MEM_ENSURE(ptr, cur_size_var, n, cast_type) {			\
    unsigned	new_size;						\
									\
    new_size =  n * sizeof(cast_type);					\
    if (new_size > cur_size_var) { 					\
        cur_size_var = new_size;					\
        if (ptr)   							\
	    ptr = (cast_type *)realloc((char *)ptr, new_size); 			\
        else 								\
	    ptr = (cast_type *)malloc((unsigned)new_size); 			\
    }									\
}

#define MEM_ALLOC(ptr, heap, n, cast_type) {				\
    unsigned	temp;							\
									\
    temp = n * sizeof(cast_type);					\
    if (heap->cur + temp > heap->last) { 				\
        heap = XgliUtAllocNextBlock(heap,sizeof(cast_type)); 		\
    } 									\
    ptr = (cast_type *)heap->cur;  					\
    heap->cur += temp; 							\
}

#define MEM_RESET(heap_ptr, cur_ptr)					\
cur_ptr = heap_ptr;							\
cur_ptr->cur = ((char *)cur_ptr) + sizeof(decomp_mem_buffer)


static decomp_mem_buffer*
XgliUtAllocNextBlock(decomp_mem_buffer	*heap,
		 unsigned int		sizeof_type)
{
    decomp_mem_buffer	*temp_ptr;
    unsigned		isize;

    if (heap && heap->next) {
        heap = heap->next;
        heap->cur = ((char *)heap) + sizeof(decomp_mem_buffer);
        return(heap);
    }
    isize = sizeof(decomp_mem_buffer) + MEM_CHUNK_SIZE * sizeof_type;
    temp_ptr = (decomp_mem_buffer *)malloc((unsigned)isize);
    if (temp_ptr) {
        if (heap) heap->next = temp_ptr;
        temp_ptr->cur = ((char *)temp_ptr) + sizeof(decomp_mem_buffer);
        temp_ptr->last = ((char *)temp_ptr) + isize;
        temp_ptr->next = NULL;
    }
    else {
//	xgli_sys_error_report (XGL_ERR_NUM(-1), 0);
	;
    }
    return(temp_ptr);
}


static void
XgliUtDecompInitMemory()
{
    edge_buf = NULL;
    edge_buf_size = 0;
    MEM_ENSURE(edge_buf, edge_buf_size, MEM_CHUNK_SIZE, Poly_edge);

    new_edges = XgliUtAllocNextBlock(new_edges, sizeof(Poly_edge));
    cur_new_edges = new_edges;
    new_verts = XgliUtAllocNextBlock(new_verts, sizeof(Path_vert));
    cur_new_verts = new_verts;

    stack = NULL;
    stack_size = 0;
    MEM_ENSURE(stack, stack_size, MEM_CHUNK_SIZE,  stack_type);
}



static void
XgliUtDecompFreeMemory()
{
    int			i, j;
    decomp_mem_buffer	*top_ptr;

    if (edge_buf) {
	free((char *)edge_buf);
        edge_buf=NULL;
    }

    /*
     * the following deallocation code is a little convoluted because we
     * only have next pointers, but we need to free from the last block
     * back to the first block.
     */

    if (new_edges) {
        for (i = 1, top_ptr = new_edges; top_ptr->next; 
	     i++, top_ptr = top_ptr->next)
	    ;
        while (i > 0) {
            for (j = i, top_ptr = new_edges; j > 1; j--,
		 top_ptr = top_ptr->next) 
		;
            free((char *)top_ptr);
            i--;
        }
        new_edges = NULL;
    }
    if (new_verts) {
        for (i = 1, top_ptr = new_verts; top_ptr->next; i++, 
	     top_ptr = top_ptr->next)
	    ;
        while (i > 0) {
            for (j = i, top_ptr = new_verts; j > 1; j--,
		 top_ptr = top_ptr->next)
		;
            free((char *)top_ptr);
            i--;
        }

        new_verts = NULL;
    }
    if (stack) {
	free((char *)stack);
	stack = NULL;
	stack_size = 0;
    }
}    

/*
 *  E N D   O F    M E M O R Y    M A N A G E M E N T   C O D E
*/

/*
 *  G R A P H I C S  C O M M A N D S
 */

/* #define GFX_GLOBALS */

#define GFX_BEGIN
#define GFX_END

#define GFX_TRI_STAR_NEXT(a)			\
    XgliUtAddPoint((a));                      	

#define GFX_TRI_STAR_BEGIN(NUM_PTS, a, b, c) 	\
    out_nsp ++;                			\
    out_npt += NUM_PTS;              		\
    XgliUtCheckTriangleSpace();    			\
    out_sp->num_pts = NUM_PTS; 			\
    XgliUtAddPoint((a)); XgliUtAddPoint((b)); XgliUtAddPoint((c)); 

#define GFX_TRI_STAR_END			\
    out_sp++;          							

#define GFX_NSI_TRI_STAR_NEXT(a)		\
    XgliUtAddPointNsi((a)->pt2); 

#define GFX_NSI_TRI_STAR_BEGIN(NUM_PTS, a, b, c) 	\
    out_nsp ++;                				\
    out_npt += NUM_PTS;              			\
    XgliUtCheckTriangleSpace();    			\
    out_sp->num_pts = NUM_PTS; 				\
    XgliUtAddPointNsi((a)->pt2); XgliUtAddPointNsi((b)->pt2); XgliUtAddPointNsi((c)->pt2);

/*
 * E N D   O F   G R A P H I C S   C O M M A N D S
 */



/*
 * Triangulates a complex, multi-boundary polygon.  The polygon boundaries
 * may be self- and/or mutually-intersecting.  Those regions which are
 * surrounded by an odd-number of boundaries are considered part of the
 * polygon interior.  The polygon is decomposed into triangles.  When edges
 * intersect new vertices are inserted.  This may cause such edges not to
 * fit exactly with the edges of adjacent polygons.  This is a 2D
 * algorithm, extension to 3D has the problem of non-unique vertices at
 * edge intersections.  It starts by sorting all edges in y by their
 * top vertex.
 *	The algorithm inner loop is
 *		1) Add new entering edges to active list from edge list.
 *		   If new edge top = leaving edge bot, push new edge on
 *		   leaving edge.  If new edge pair enters between mono
 *		   side pair, split into two monotonic polygon pairs.
 *		2) Find next vertex cur_y and compute x intercepts of all
 *		   edges.
 *		3) Look for the topmost intersection since last y.
 *		   If intersection exists, split each edge at intersect
 *		   and push lower pieces on edge list.  Recompute
 *		   all edge x intercepts.
 *		4) Mark edges that leave.  When pair leaves, triangulate
 *		   the monotone polygon and replace with an edge.
 */
static int first = TRUE;

/*--------------------------------------------------------------------------*/
/* Creation of the list of extreme boundary vertices and triangulation      */
/* non-selfintersecting polygon                                             */
/*--------------------------------------------------------------------------*/
static int 
XgliUtPolygonD3DNsi(Xgl_usgn32	 nbound,
		 int		 npnts[],
		 Poly_pt	*vlist)
{

    int                         i,j,j1,np1,n1,n2,n3,k,l,exit,
                                nn_tr_poly2,npoi, npoi_e, ii;
    float               c1,c2,c3,a21,Px;
    Poly_pt             *p_pnt,*c_pnt,*n_pnt,*nc_pnt, *bp,
                        *first_in_bnd, *pnt, *pnt1, *tr_poly2,*loop_start;
    Nsi_pt              A, B, C, p1;
    Prp_extreme_pnt     *extreme,*extremep, *extremen; 
    Prp_p_extreme_pnt	*sort_pp, *sort_p;
    Prp_extreme_pnt     *extreme_pnt; /* array of extreme point structures */
    register int        offset, n_point;

    n_point = 0;

    if (nloop_extr_size == 0) {
        nloop_extr_size = (int) nbound;
        nloop_extr = (int *)malloc((unsigned)(nloop_extr_size * sizeof(int)));
    } else if (nloop_extr_size < nbound) {
        nloop_extr_size = (int) nbound;
        nloop_extr = (int *)realloc((char *)nloop_extr, (unsigned)(nloop_extr_size
			 * sizeof(int)));
    }
    if (nloop_extr == NULL)
        return (0);

    if (nsi_size == 0) {
        /* allocate space for all the buffers used for nsi */
        nsi_size = 10;
	realloc_flag = 0;
        extreme_pnt_array = (Prp_extreme_pnt *)malloc((unsigned)(nsi_size * 
				sizeof(Prp_extreme_pnt)));
	extreme_p_pnt_array = (Prp_p_extreme_pnt *)malloc((unsigned)(nsi_size *
                                sizeof(Prp_p_extreme_pnt)));
	P_array = (Poly_pt *)malloc((unsigned)(4*nsi_size * sizeof(Poly_pt)));
        P_pt_array = (Nsi_pt *)malloc((unsigned)(2*nsi_size * sizeof(Nsi_pt)));
	tr_poly_d = (Prp_tr_poly *)malloc((unsigned)(nsi_size *
		 sizeof(Prp_tr_poly)));
	tr_out = (Prp_polyline*)malloc((unsigned)(2 * nsi_size *
		 sizeof(Prp_polyline)));
        out_poly = (Prp_polyline *)malloc((unsigned)(2 * nsi_size *
		 sizeof(Prp_polyline)));
	l_act_array = (Prp_list_act_poly *)malloc((unsigned)(4 * nsi_size *
			sizeof(Prp_list_act_poly)));
    }
    if (!extreme_pnt_array || !extreme_p_pnt_array ||
	!P_array || !tr_poly_d || !tr_out || !out_poly ||
	!l_act_array )
	return (0);

    extreme_pnt = extreme_pnt_array;

    nn_tr_poly2=0;
    tr_poly2= tr_poly_array;
    bp = vlist;
    extreme = extreme_pnt;
    for (i = 0;i < nbound; i++) {
                        /*loop through all boundaries to find A_pex or V_pex*/
        exit = 0;
        nloop_extr[i] = 0;
        np1 = npnts[i];
        c_pnt = bp;
        p_pnt = c_pnt + np1 -1;
        first_in_bnd = 0;
	j1 = 0;
        for (j = 0; j < np1; j++) {
            if (j < np1 -1 + j1)
                n_pnt = c_pnt +1;
            else
                n_pnt = bp;
            c1 = _ABS((c_pnt->pt2->y) - (p_pnt->pt2->y));
            if((c1 < EPS2) && (j == 0)) {
                /* the first and the last points in the loop are the same */
                j1 = 0;
                while ((c1 < EPS2) && (j1 < np1 -1)) {
                    /*multiple repeated points at the end of the loop */
                    p_pnt--;
                    j1++;
                    c1 = _ABS(c_pnt->pt2->y - p_pnt->pt2->y );
                }
                j += j1;
                if (j1 == np1 -1){
                    exit = 1;
                    npnts[i] = 0;
                    continue;
                }
            }
            if (exit)
                continue;
            nc_pnt = n_pnt;
            c2 = _ABS(c_pnt->pt2->y - n_pnt->pt2->y );
            if (c2 <EPS2){
                        /* the next point has the same value */
                n1 = 0;
                while (c2 < EPS2) {
                        /*multiple repeated points inthe middle of the loop */
		    nc_pnt = n_pnt;
                    n_pnt++;
                    n1++;
                    j++;
                    if (j > np1 - 2)
                        n_pnt = bp;
                    c2 = _ABS(c_pnt->pt2->y - n_pnt->pt2->y );
                    c3 = _ABS(c_pnt->pt2->x - n_pnt->pt2->x );
                    if ((c3 > EPS2)&&(_ABS(c_pnt->pt2->x - nc_pnt->pt2->x )
				<EPS2))
                        nc_pnt = n_pnt;
                }
            }    
            if ((c1 < EPS2) || (c2 < EPS2)) {
            }
            else{
              if ((c_pnt->pt2->y > p_pnt->pt2->y +EPS2)&&
		 (c_pnt->pt2->y > n_pnt->pt2->y +EPS2)) {
                                        /* first point is A-pex */
                extreme->ptype = 1;
                extreme->c_pnt = c_pnt;
                extreme->pnt.x = c_pnt->pt2->x;
                extreme->pnt.y = c_pnt->pt2->y;
                extreme->pnt.z = c_pnt->pt2->z;
		if (vnf) {
		    extreme->pnt.nx = c_pnt->pt2->nx;
		    extreme->pnt.ny = c_pnt->pt2->ny;
		    extreme->pnt.nz = c_pnt->pt2->nz;
		}
		if (vcf) {
                    extreme->pnt.cx = c_pnt->pt2->cx; 
                    extreme->pnt.cy = c_pnt->pt2->cy; 
                    extreme->pnt.cz = c_pnt->pt2->cz;
		}
                if (first_in_bnd == 0);
                    first_in_bnd = c_pnt;
                A = *c_pnt->pt2;
                B = *p_pnt->pt2;
                C = *nc_pnt->pt2;
                a21 = A.y - B.y;
                if (a21 > EPS2)
                    Px = B.x + (((A.x -B.x) * (C.y -B.y))/a21);
                else
                    Px = B.x;
                if (C.x > Px)
                    extreme->orientation = 1;
                else
                    extreme->orientation = -1;
                nloop_extr[i]++;
		n_point ++;
                if (n_point >= nsi_size) {
		    realloc_flag = 1;
                    offset = extreme - extreme_pnt;
                    nsi_size *= 2;
                    extreme_pnt_array = (Prp_extreme_pnt *)
                        realloc((char *)extreme_pnt_array,(unsigned) nsi_size * 
				sizeof(Prp_extreme_pnt));
                    extreme_pnt = extreme_pnt_array;
                    extreme = extreme_pnt + offset;
		}
                extreme++;
              }
              if ((c_pnt->pt2->y < p_pnt->pt2->y -EPS2)&&
			(c_pnt->pt2->y < n_pnt->pt2->y -EPS2)) {
                extreme->ptype = 2;
                extreme->c_pnt = c_pnt;
                extreme->pnt.x = c_pnt->pt2->x;
                extreme->pnt.y = c_pnt->pt2->y;
                extreme->pnt.z = c_pnt->pt2->z;
                if (vnf) {
                    extreme->pnt.nx = c_pnt->pt2->nx;
                    extreme->pnt.ny = c_pnt->pt2->ny;
                    extreme->pnt.nz = c_pnt->pt2->nz;
                }
                if (vcf) {
                    extreme->pnt.cx = c_pnt->pt2->cx;
                    extreme->pnt.cy = c_pnt->pt2->cy;
                    extreme->pnt.cz = c_pnt->pt2->cz;
                }
                nloop_extr[i]++;
                n_point ++; 
                if (n_point >= nsi_size) { 
		    realloc_flag = 1;
                    offset = extreme - extreme_pnt;
                    nsi_size *= 2; 
                    extreme_pnt_array = (Prp_extreme_pnt *) 
                        realloc((char *)extreme_pnt_array,(unsigned) nsi_size * 
                                sizeof(Prp_extreme_pnt));
                    extreme_pnt = extreme_pnt_array; 
                    extreme = extreme_pnt + offset; 
                } 
                extreme++;
              }
              p1.y = c_pnt->pt2->y;
            }
            p_pnt = c_pnt;
            c_pnt = n_pnt;
        }
        bp += npnts[i];
    }
    /* number of extreme points */
    n_point = extreme - extreme_pnt;
    if (realloc_flag) {
	realloc_flag = 0;
	extreme_p_pnt_array = (Prp_p_extreme_pnt *)
                        realloc((char *)extreme_p_pnt_array,(unsigned) nsi_size *
                                sizeof(Prp_p_extreme_pnt));
	P_array = (Poly_pt   *)realloc((char *)P_array,(unsigned) 4 * nsi_size *
			sizeof(Poly_pt  ));
        P_pt_array = (Nsi_pt *)realloc((char *)P_pt_array,(unsigned)2 * nsi_size *
                        sizeof(Nsi_pt  ));
	tr_poly_d = (Prp_tr_poly *)realloc((char *)tr_poly_d,(unsigned) nsi_size *
			sizeof(Prp_tr_poly));
	tr_out = (Prp_polyline*)realloc((char *)tr_out,
                        (unsigned) 2 * nsi_size * sizeof(Prp_polyline));
	out_poly = (Prp_polyline *)realloc((char *)out_poly,(unsigned) 2 * nsi_size *
			sizeof(Prp_polyline));
	l_act_array = (Prp_list_act_poly *)realloc((char *)l_act_array,
                        (unsigned) 4 * nsi_size * sizeof(Prp_list_act_poly));
    }

    extreme = extreme_pnt;
    sort_pp = sort_p = extreme_p_pnt_array;
    for(i = 0; i < n_point; i++,sort_pp++, extreme++)
        *sort_pp = extreme;
    XgliUtSortV(n_point, sort_p);
    bp = vlist;
    k = 0;
    extreme = extreme_pnt;
    for (i = 0; i < nbound; i++) {
                /* loop through the boundares */
        loop_start = bp;
        for (j = 0; j < nloop_extr[i]; j++, extreme++){
                /* loop through points of the boundary loop */
          npoi_e = nloop_extr[i];
          npoi = npnts[i];
          if (!j) {
                /* The first extreme point inthe loop */
            extremep = extreme + npoi_e - 1;
            extreme->p_pnt = extremep->c_pnt;
            n1 = (extreme->c_pnt - loop_start) +1;
            n2 = npoi - (extreme->p_pnt - loop_start);
            extreme->np_pnt = n1 + n2;
            if (extreme->ptype == 1) {
                        /* Point is A-pex */
                        /* Forming partial polyline */
                tr_poly_d[k].point2 = tr_poly2 + nn_tr_poly2;
                nn_tr_poly2 += n1 + n2;
                tr_poly_d[k].npoi = n1 +n2;

                pnt = tr_poly_d[k].point2;
                pnt1 = extreme->c_pnt;

                for (l = 0; l < n1; l++, pnt++, pnt1--){
                    pnt->pt2 = pnt1->pt2;
                }
                pnt1 = loop_start + npoi - 1;
                for (l = 0; l < n2; l++, pnt++, pnt1--){
                    pnt->pt2 = pnt1->pt2;
                }
		pnt = tr_poly_d[k].point2;
		pnt1 = pnt +1;
		for (l = 0; l < tr_poly_d[k].npoi - 1; l++, pnt++, pnt1++){
		    pnt->next = pnt1;
                    pnt1->prev = pnt;
		}
		pnt->next = 0;
                tr_poly_d[k].p_end = pnt;

                if (extreme->orientation > 0)
                    extreme->tr_l = &(tr_poly_d[k]);
                else
                    extreme->tr_r = &(tr_poly_d[k]);
                k++;
            }
          }  
          else {
            extremep = extreme - 1;
            extreme->p_pnt = extremep->c_pnt;
            n3 = extreme->c_pnt - extreme->p_pnt + 1;
            extreme->np_pnt = n3;
            if (extreme->ptype == 1) {
                        /*forming partial polyline between extreme points */
                tr_poly_d[k].point2 = tr_poly2 + nn_tr_poly2;
                nn_tr_poly2 +=n3;
                tr_poly_d[k].npoi = n3;

                pnt = tr_poly_d[k].point2;
                pnt1 = extreme->c_pnt;

                for (l = 0; l <n3; l++, pnt++, pnt1--){
                    pnt->pt2 = pnt1->pt2;
                }
                pnt = tr_poly_d[k].point2; 
                pnt1 = pnt +1; 
                for (l = 0; l < tr_poly_d[k].npoi - 1; l++, pnt++, pnt1++){
                    pnt->next = pnt1; 
                    pnt1->prev = pnt; 
                } 
                pnt->next = 0;
                tr_poly_d[k].p_end = pnt;

                        /* Proper orientation of partial polylines */

                if (extreme->orientation > 0)
                    extreme->tr_l = &(tr_poly_d[k]);
                else
                    extreme->tr_r = &(tr_poly_d[k]);
                k++;

            }
          }  
          if (j < npoi_e - 1){
                        /* extreme point is not the last point in the loop */
            extremen = extreme + 1;
            extreme->n_pnt = extremen->c_pnt;
            n3 = extreme->n_pnt - extreme->c_pnt + 1;
            extreme->nn_pnt = n3;
            if (extreme->ptype == 1){
                        /*Point is A-pex */
                        /*forming partial polyline between extreme points */
                tr_poly_d[k].point2 = tr_poly2 + nn_tr_poly2;
                nn_tr_poly2 += n3;
                tr_poly_d[k].npoi = n3;

                pnt = tr_poly_d[k].point2;
                pnt1 = extreme->c_pnt;

                for (l = 0; l <n3; l++, pnt++, pnt1++){
                    pnt->pt2 = pnt1->pt2;
                }
                pnt = tr_poly_d[k].point2; 
                pnt1 = pnt +1; 
                for (l = 0; l < tr_poly_d[k].npoi - 1; l++, pnt++, pnt1++){ 
                    pnt->next = pnt1; 
                    pnt1->prev = pnt; 
                } 
                pnt->next = 0;
                tr_poly_d[k].p_end = pnt;

                        /* Proper orientation of partial polylines */

                if (extreme->orientation > 0)
                    extreme->tr_r = &(tr_poly_d[k]);
                else
                    extreme->tr_l = &(tr_poly_d[k]);
                k++;
            }
          }  
          else {
                        /* extreme point is at the end of the loop */
            extremen = extreme - npoi_e + 1;
            extreme->n_pnt = extremen->c_pnt;
            n1 = (extreme->n_pnt - loop_start) + 1;
            n2 = npoi - (extreme->c_pnt - loop_start);
            extreme->nn_pnt = n1 + n2;
            if (extreme->ptype == 1){
                        /*Point is A-pex*/
                        /*forming partial polyline between extreme points */
                tr_poly_d[k].point2 = tr_poly2 + nn_tr_poly2;
                nn_tr_poly2 += n1 +n2;
                tr_poly_d[k].npoi = n1 +n2;

                pnt = tr_poly_d[k].point2;
                pnt1 = extreme->c_pnt;

                for (l = 0; l <n2; l++, pnt++, pnt1++){
                    pnt->pt2 = pnt1->pt2;
                }
                pnt1 = loop_start;
                for (l = 0; l <n1; l++, pnt++, pnt1++){
                    pnt->pt2 = pnt1->pt2;
                }
                pnt = tr_poly_d[k].point2; 
                pnt1 = pnt +1; 
                for (l = 0; l < tr_poly_d[k].npoi - 1; l++, pnt++, pnt1++){
                    pnt->next = pnt1; 
                    pnt1->prev = pnt; 
                } 
                pnt->next = 0;
		tr_poly_d[k].p_end = pnt;

                        /* Proper orientation of partial polylines */

                if (extreme->orientation > 0)
                    extreme->tr_r = &(tr_poly_d[k]);
                else
                    extreme->tr_l = &(tr_poly_d[k]);
                k++;
            }
          }  
        }  
        bp += npnts[i];
    }
    /* Polygon decomposition into monotone polygons */
    XgliUtPolyscan_d ( n_point, sort_p);
                        /* Triangulation of monotone polygons */

    /* NOTE: npoi in tr_out is not used, it may contain garbage in it */
    for (ii = 0; ii < n_out; ii += 2) {
        XgliUtRenderPairNsi(&tr_out[ii], &tr_out[ii+1]);
    }
    return (1);
}


/*--------------------------------------------------------------------------*/
/*Monotone polygon control module                                           */
/*--------------------------------------------------------------------------*/
static void
XgliUtPolyscan_d (int	nextreme_pnt,
	    Prp_p_extreme_pnt *p_sort)
{

    int                 i,j,j1,replace,replace1,
                        npnt,npnt1,nact_poly,nn_l_act;
    float		f1;
    Poly_pt             *P, *P1, *P_tmp, P_temp;
    Nsi_pt		*P_pt, *P1_pt, *e_pnt;
    Prp_extreme_pnt     *extr_pnt;
    Prp_p_extreme_pnt   *sort_p;
    Prp_list_act_poly     *list_act_poly, *l_act, *l_act1, *l_act2, *l_act3,
                        *l_act4, *ll_act, *l_act_end;

/*  set up initial values for active lines  */

    P_tmp = &P_temp;
    replace = replace1 = 0;
    ll_act = list_act_poly = l_act_end = l_act_array;
    nn_l_act = 0;
    P1 = P_array;
    P = P_array + 1;
    P1_pt = P1->pt2 = P_pt_array;
    P_pt = P->pt2 = P_pt_array+1;
    n_out = 0;
    nact_poly = npnt = 0;
    l_act4 = 0;

    sort_p = p_sort;
    for (i = 0; i < nextreme_pnt; i++, sort_p++) {

        extr_pnt = *sort_p;
        e_pnt = &(extr_pnt->pnt);

        j1 =1;

        if(nact_poly) {
                        /*Update active polyline list */
            l_act1 = l_act4 = list_act_poly;
            for (j = 0; l_act4 != l_act_end; j++) {
                npnt1 = npnt;
		replace1 = replace;

		*P_tmp = *P1;
                *P1 = *P;
		*P = *P_tmp;
                if (j)
                    l_act1 = l_act4->act_lt;

                if ((_ABS(e_pnt->y - l_act4->tr_poly->p_end->pt2->y))
		     < EPS4) {
                    P->prev = l_act4->tr_poly->p_end->prev;
		    *P->pt2 = *l_act4->tr_poly->p_end->pt2;
		    P->next = 0;
                    npnt = l_act4->tr_poly->npoi;
		    replace = 1;
                } else {
                    XgliUtIntLnPolyDNsi(l_act4->tr_poly, e_pnt,P,&npnt,&replace);
                }


                j1 *= -1;
		f1 = extr_pnt->pnt.x - EPS2;
                if (P->pt2->x >= f1)
                        break;
                l_act1 = l_act4;
                l_act4 = l_act1->act_rt;
            }
            if (l_act4 == l_act_end)
                l_act4 = l_act_end->act_lt;
            if (P->pt2->x < e_pnt->x - EPS2)
                j1 *= -1;
        }
        if (extr_pnt->ptype == 1) {
            l_act = ll_act + nn_l_act;
            nn_l_act++;
            l_act2 = l_act;
            l_act = ll_act + nn_l_act;
            nn_l_act++;
            l_act3 = l_act;
            l_act2->act_rt = l_act3;
            l_act3->act_lt = l_act2;
            if (nact_poly == 0) {
                list_act_poly = l_act2;
                l_act2->act_lt = 0;
                l_act_end = ll_act +nn_l_act;
                nn_l_act++;
                l_act_end->act_lt = l_act3;
                l_act_end->act_rt = 0;
                l_act3->act_rt = l_act_end;
            }
            else {
                if (l_act4 == list_act_poly) {
                    list_act_poly = l_act2;
                    l_act2->act_lt = 0;
                }
                else {
                    l_act1->act_rt = l_act2;
                    l_act2->act_lt = l_act1;
                    if (P->pt2->x <( e_pnt->x - EPS2))
                        l_act4 = l_act_end;
                    l_act1->act_rt = l_act2;
                    l_act2->act_lt = l_act1;
                }
                l_act3->act_rt = l_act4;
                l_act4->act_lt = l_act3;
            }
            l_act2->tr_poly = extr_pnt->tr_l;
            l_act3->tr_poly = extr_pnt->tr_r;

            if (( j1 > 0) && (nact_poly > 0)) {
                                    /*extreme point is in interior */
                                    /* add new output polyline (left) */
		
	      if((P->prev)&&(P1->prev)&&(P1->prev->pt2->y >= P1->pt2->y+EPS4)){ 
                tr_out[n_out].npoi = npnt1 + replace1;
                tr_out[n_out].point2 = l_act1->tr_poly->point2;
		tr_out[n_out].p_end = P1;
		P1->prev->next = P1;
                l_act1->tr_poly->point2 = P1 + 2;
		l_act1->tr_poly->point2->prev = 0;
		l_act1->tr_poly->point2->next = P1->next;
		l_act1->tr_poly->point2->pt2 = P1->pt2;
                l_act1->tr_poly->npoi -= (npnt1 +replace1 );
                P1->next =0;
                P1 += 4;
                n_out++;

                                    /* add new output polyline (right) */
                tr_out[n_out].npoi = npnt + replace - 1;
                tr_out[n_out].point2 = l_act4->tr_poly->point2;
                tr_out[n_out].p_end = P;
                P->prev->next = P;
                l_act4->tr_poly->point2 = P + 2;
		l_act4->tr_poly->point2->prev = 0;
		l_act4->tr_poly->point2->next = P->next; 
                l_act4->tr_poly->point2->pt2 = P->pt2;
                l_act4->tr_poly->npoi -= (npnt + replace );
		P->next =0;
                P += 4;
                n_out++;

		P1_pt += 2;
		P1->pt2 = P1_pt;
		P_pt += 2;
		P->pt2  = P_pt;
	      }
            }
            nact_poly += 2;
        }
        if (extr_pnt->ptype == 2){
                                /*The extreme point is interior */
                                /*Generate two output regions */
            if (j1 > 0){
		l_act1 = l_act4->act_lt;
	      if ((P1->prev)&&(P1->prev->pt2->y >= P1->pt2->y + EPS4)) {
                tr_out[n_out].npoi = npnt1 + replace1;
                tr_out[n_out].point2 = l_act1->tr_poly->point2;
		tr_out[n_out].p_end = P1;
                P1->prev->next = P1;
                l_act1->tr_poly->point2 = P1 + 2;
                l_act1->tr_poly->point2->prev = 0; 
                l_act1->tr_poly->point2->next = P1->next; 
                l_act1->tr_poly->point2->pt2 = P1->pt2;
                P1->next =0;
                l_act1->tr_poly->npoi -= (npnt1 - 2);
                n_out++;
                                /*second output polyline */
                l_act2 = l_act4;

                tr_out[n_out].npoi = l_act2->tr_poly->npoi;
                tr_out[n_out].point2 = l_act2->tr_poly->point2;
                n_out++;
	      }else {
		l_act2 = l_act4;
	      }
                                /*third output polyline */
                l_act3 = l_act2->act_rt;
                tr_out[n_out].npoi = l_act3->tr_poly->npoi;
                tr_out[n_out].point2 = l_act3->tr_poly->point2;
                n_out++;

                                /*forth output polyline */
                l_act4 = l_act3->act_rt;
                tr_out[n_out].point2 = l_act4->tr_poly->point2;
                XgliUtIntLnPolyDNsi(l_act4->tr_poly, e_pnt, P, &npnt,&replace);
                                /*update active polyline list */
		tr_out[n_out].npoi = npnt + replace;
		tr_out[n_out].p_end = P;
                if (!(P->prev)) 
                    tr_out[n_out].point2->next = P->next;  
                else  
                    P->prev->next = P;

                tr_out[n_out].npoi = npnt;
		l_act1 = l_act2->act_lt;
                l_act1->act_rt = l_act4;
                l_act4->act_lt = l_act1;
                l_act4->tr_poly->point2 = P + 2;
                l_act4->tr_poly->point2->prev = 0; 
                l_act4->tr_poly->point2->next = P->next;  
                l_act4->tr_poly->point2->pt2 = P->pt2;
                P->next =0;
                l_act4->tr_poly->npoi -= (npnt + replace);
                n_out++;

                P1 += 4; 
                P  += 4; 
                P1_pt += 2;
                P1->pt2 = P1_pt; 
		P_pt += 2;
                P->pt2  = P_pt; 
                nact_poly -=2;
            }
            if (j1 < 0){
                                /*The extreme point is in exterior.
                                  generate one output region */
                l_act2 = l_act4;
                l_act3 = l_act2->act_rt;
                                /*first output polyline*/
                tr_out[n_out].npoi = l_act2->tr_poly->npoi;
                tr_out[n_out].point2 = l_act2->tr_poly->point2;
                n_out++;

                                /*second output polyline*/
                tr_out[n_out].npoi = l_act3->tr_poly->npoi;
                tr_out[n_out].point2 = l_act3->tr_poly->point2;
                n_out++;

                                /* Update active polyline list */
                if (nact_poly == 2) {
                    list_act_poly->act_rt = l_act_end;
                    l_act_end->act_rt = list_act_poly;
                }
                else {
                    if (l_act3->act_rt == l_act_end){
                        l_act4 = l_act2->act_lt;
                        l_act4->act_rt = l_act_end;
                        l_act1 = l_act4->act_lt;
                    } else {
                        l_act4 = l_act3->act_rt;
                        if (l_act2 == list_act_poly) {
                            list_act_poly = l_act4;
                            list_act_poly->act_lt = 0;
                        } else {
                            l_act1 = l_act2->act_lt;
                            l_act4->act_lt = l_act1;
                            l_act1->act_rt = l_act4;
                        }
                    }    
                }    
                nact_poly -= 2;
            }
        }    
    }    
}


static void
XgliUtSortXEdges(Poly_edge *first, int n)
{
    Poly_edge   *pre, *chk, *tmp;
    Path_vert   *ptop, *pbot, *ptop_tmp, *pbot_tmp, *ptop_sav, *pbot_sav;
    int         i, flag, flag_tmp, flag_sav;

    for (chk=first->next, i = 1; i < n; chk = chk->next, i++) {
        pre = first;
        while (1) {
            if ( pre == chk)
                break;
            else if ( pre->top_pt->x < chk->top_pt->x) {
                flag = chk->flag;
                ptop = chk->top_pt;
                pbot = chk->bottom_pt;
                flag_sav = pre->flag;
                ptop_sav = pre->top_pt;
                pbot_sav = pre->bottom_pt;
                for (tmp = pre; ;) {
                    flag_tmp = flag_sav;
                    ptop_tmp = ptop_sav;
                    pbot_tmp = pbot_sav;
                    flag_sav = tmp->next->flag;
                    ptop_sav = tmp->next->top_pt;
                    pbot_sav = tmp->next->bottom_pt;
                    tmp = tmp->next;
                    tmp->flag = flag_tmp;
                    tmp->top_pt = ptop_tmp;
                    tmp->bottom_pt = pbot_tmp;
                    if ( tmp == chk)
                        break;
                }
                pre->flag = flag;
                pre->top_pt = ptop;
                pre->bottom_pt = pbot;
                break;
            }
            pre = pre->next;
        }
    }
}
 
static int
XgliUtPolygonD3D(Xgl_usgn32  nbnds,
	     int	 npts[],
	     Path_vert	*vlist)
{
    register float	cur_y;
    register float	next_y;
    register Poly_edge	*EL;			/* edge list */
    	     Poly_edge	*last_edge;		/* last edge in EL */
    register Poly_edge	*AEL;			/* active edge list */
	     int	arith_errs = 0;

    first = 1;
    if (first) {
	XgliUtDecompInitMemory();
	first = FALSE; 
    }

    MEM_RESET(new_edges, cur_new_edges);
    MEM_RESET(new_verts, cur_new_verts);

    /* allocate an array for the EL */
    {
	register int	i, n;

	for (n = 0, i = 0; i < nbnds; n += npts[i++])
	    ;
        MEM_ENSURE(edge_buf, edge_buf_size, 64 * n, Poly_edge);
/*	edge_buf = (Poly_edge *)malloc((unsigned)4 * n * sizeof(Poly_edge)); */
    }

    /* initialize the edge list */
    last_edge = edge_buf;
    {
        register  Path_vert 	*p1, *p2, *sp;
        register int		bnd, ptcnt;

	for (bnd = 0, sp = vlist; bnd < nbnds; sp += npts[bnd++]) {
	    p2 = sp;
	    p1 = p2 + npts[bnd] - 1;
	    for (ptcnt = npts[bnd]; ptcnt-- > 0; p1 = p2, p2++) {
		/*
		 * if the edge has some y extent, ...
		 * Note that horizontal and zero-length edges are not
		 * included in the list of trapezoidal edges.
		 */
		if (p1->y < p2->y) {
		    last_edge->top_pt = p1;
		    last_edge->bottom_pt = p2;
		    last_edge->flag = 0;
		} else if (p1->y > p2->y) {
		    last_edge->top_pt = p2;
		    last_edge->bottom_pt = p1;
		    last_edge->flag = 0;
		} else /* horizontal */ {
		    if (p1->x < p2->x) {
			last_edge->top_pt = p1;
			last_edge->bottom_pt = p2;
		    } else {
			last_edge->top_pt = p2;
			last_edge->bottom_pt = p1;
		    }
		    last_edge->flag = HORIZ;
		}
		last_edge->next = last_edge + 1;
		last_edge++;
            }
        }  /* foreach bnd ... */
    }  /* initialize ... */

    if (last_edge == edge_buf)
        return(TRUE);  /* no non-trivial edges to do */

    /* sort the edges into ascending top_pt->y order */
    last_edge--;
    last_edge->next = NULL;
    EL = edge_buf;
    XgliUtSortEdges(EL, last_edge);

    /*  [Teh-Ming 8-3-92] It is necessary to sort edges into
        decending top_pt->x order IF the top_pt->y is the same */
    {
        Poly_edge       *first, *last;
        int             counter=1;
 
        for ( first = edge_buf, last = first->next; last; ) {
            while ( last->top_pt->y == first->top_pt->y ) {
                if (last = last->next) {
                    counter++;
                } else
                    break;
            }
            if (counter > 1) {
                XgliUtSortXEdges(first, counter);
                counter = 1;
            }
            if (last) {
                first = last;
                last = first->next;
            } else {
                break;
            }
        }
    }
 
    AEL = NULL;
    WEL = WEL_last = NULL;
    cur_y = EL->top_pt->y;

    /* main loop */
    do {
	register float  den_chk;

        /* add new edges to active monotone polygon list */
        while (EL && (EL->top_pt->y <= cur_y)) {
	    /*
	     * compute the inverse_slope (the inverse_slope is used
	     * so as to avoid the potential of dividing by zero)
	     */
            if ((_ABS(EL->top_pt->x - EL->bottom_pt->x) < EPS4) &&
                    (_ABS(EL->top_pt->y - EL->bottom_pt->y) < EPS4))
                EL = EL->next;
            else {
		if (den_chk = (EL->top_pt->y - EL->bottom_pt->y)) {
                    EL->inverse_slope =
                        - (EL->top_pt->x - EL->bottom_pt->x) / den_chk;
		} else {
		    EL->inverse_slope = MAXFLT;
		}
                /*
                 * compute the intersection of the edge with the top of the
                 * current y band.
                 */
                COMPUTE_X_AT_Y(EL, cur_y);
                last_edge = EL;
                EL = EL->next;
                if (last_edge->flag != HORIZ)
                    AEL = XgliUtAddActiveEdge(AEL, last_edge, cur_y);
            }
        } /* while (EL) ... */

        { /* find the bottom vertex of the next band in EL and AEL */
          /* assume no intersections for now */
            Poly_edge	*next, *next_next;
            int		horiz_flag;

            next_y = MAXFLT;
            /* bottom of span is the bottom of some edge in AEL ... */
            for (next = AEL; next; next = next->next) {
                if ((next->bottom_pt->y < next_y) && (next->flag != LEAVE)) {
                        next_y = next->bottom_pt->y;
                }
            }    
            horiz_flag = 0; 
            if (EL && (EL->top_pt->y <= next_y )) {
                horiz_flag = 0;
                prev = 0;
                for (next = EL; (next && (next->top_pt->y == EL->top_pt->y));
		     next = next->next) {
                    if (next->flag == HORIZ) {
                        horiz_flag = 1;
                        break;
                    }
                }
            }
            /* ... or the top of next edge in EL...  */
            if (EL && (EL->top_pt->y <= next_y))  {
                cur_y = EL->top_pt->y;
                for (next = AEL; next; next = next->next) { /* x_at_cur_y */
                    COMPUTE_X_AT_Y(next, cur_y);
                }
                if (horiz_flag) { /* horizontal edges */
                    for (next = AEL, prev = NULL; next; next = next_next) {
                        if (next->bottom_pt->y > cur_y) {
                            if (next->top_pt->y < cur_y ) {
                                /*
				 * create new vertex at point
				 * of intersection 
				 */
                                MEM_ALLOC(new_vert, cur_new_verts, 1,
					 Path_vert);

                                new_vert->y = cur_y;   
                                new_vert->x = next->x_at_cur_y;
                                new_vert->z =
                                XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y,
                                           new_vert->y, next->top_pt->z,
                                           next->bottom_pt->z);
                                if (vnf) {
				    new_vert->nx =
					XgliUtInterpolV(next->top_pt->y,
						   next->bottom_pt->y,
						   new_vert->y,
						   next->top_pt->nx,
						   next->bottom_pt->nx);
				    new_vert->ny =
					XgliUtInterpolV(next->top_pt->y,
						   next->bottom_pt->y,
						   new_vert->y,
						   next->top_pt->ny,
						   next->bottom_pt->ny);
				    new_vert->nz =
					XgliUtInterpolV(next->top_pt->y,
						   next->bottom_pt->y,
						   new_vert->y,
						   next->top_pt->nz,
						   next->bottom_pt->nz);
                                }
                                if (vcf) {
				    new_vert->cx =
					XgliUtInterpolV(next->top_pt->y,
						   next->bottom_pt->y,
						   new_vert->y,
						   next->top_pt->cx,
						   next->bottom_pt->cx);
				    new_vert->cy =
					XgliUtInterpolV(next->top_pt->y,
						   next->bottom_pt->y,
						   new_vert->y,
						   next->top_pt->cy,
						   next->bottom_pt->cy);
				    new_vert->cz =
					XgliUtInterpolV(next->top_pt->y,
						   next->bottom_pt->y,
						   new_vert->y,
						   next->top_pt->cz,
						   next->bottom_pt->cz);
                                }
                                /* create new edge, and push on EL */
                                MEM_ALLOC(enew, cur_new_edges, 1, Poly_edge);
                                *enew = *next;
                                enew->up = 0;
                                enew->flag = ENTER;
                                enew->next = 0;
                                enew->top_pt = next->bottom_pt = new_vert;
                                if (WEL_last)
                                    WEL_last->next = enew;
                                else
                                    WEL = enew;
                                WEL_last = enew;
                                prev = next;
                            } else {
                                if (prev)
                                    prev->next = next->next;
                                else
                                    AEL = next->next;
                                WEL_last->next = next;
                                WEL_last = next;
                            }
                        } else
                            prev = next;
                        next_next = next->next;
                    }
                    if (WEL && EL) {
                        WEL_last->next = EL;
                        EL = WEL;
                        horiz_flag = 0;
                        WEL = WEL_last = 0;
                    }

                } /* while EL ... */
            } else {
                cur_y = next_y;
                for (next = AEL; next; next = next->next) {
                    COMPUTE_X_AT_Y(next, cur_y);
                }
            }    
        }    

        { /* handle leave/enter and enter/leave adjacent edges */
            register Poly_edge	*mark;
            register int	top, bot, swaps;

            /*
	     * top counts 0 and LEAVE edges to record edge pairs coming
	     * down to cur_y from above, bot counts 0 and ENTER edges to
	     * record edge pairs proceeding downward from cur_y.  Left
	     * side (top = odd) LEAVE edges may only be connected to left
	     * side ENTER edges.
	     */

            if (AEL) do {
                for (top = 0, bot = 0, swaps = 0, prev = NULL, left = AEL;
		     left->next;) {
                    right = left->next;
                    switch (left->flag) {
		      case LEAVE:
                        top++;
                        if (right->flag == ENTER) {
                            if ((top ^ bot) & 1) {
                                swaps = 1;
                                if (right->up)
				    right->next->up = right->up;
                                right->up = left;
                                if (prev)
				    left = prev->next = right;
                                else
				    left = AEL = right;
                            } else if (right->next &&
				       (right->next->flag == ENTER)) {
                                swaps = 1;
                                right->next->up = left;
                                if (prev) 
				    left = prev->next = right;
                                else
				    left = AEL = right;
                            } else {
                                prev = left; 
				left = left->next;
                            }
                        } else {
                            prev = left; 
			    left = left->next;
                        }
                        break;

		      case ENTER:
                        bot++;
                        if (right->flag == LEAVE) {
                            if ((top ^ bot) & 1) {
                                top++; bot--;
                                swaps = 1;
                                left->up = right;
                                left->next = right->next;
                            } else if (prev && (prev->flag == ENTER)) {
                                top++; bot--;
                                swaps = 1;
                                prev->up = right;
                                left->next = right->next;
                            } else {
                                prev = left; left = left->next;
                            }
                        } else {
                            prev = left; left = left->next;
                        }
                        break;

                    default:
                        top++; bot++;
                        prev = left; left = left->next;
                        break;
                    }
                }    
            } while (swaps);

            /* handle apex's entering between previous edge pairs */
            for (left=AEL; left; left = left->next)
                if ((left->flag & ENTER) && left->up) 
		    left->flag = 0;
            for (left = AEL, mark = NULL, prev = NULL;
                 left; prev = left, left = right->next) {
		/* for all edge pairs */ 
		right = left->next;
                if (!right)
                    break;
                if ((left->flag == 0) && (right->flag & ENTER))
                    mark = left;
                else if ((left->flag & ENTER) && (right->flag == 0)) {
                    if (!mark)
                        break;
                    MEM_ALLOC(enew, cur_new_edges, 1, Poly_edge);
                    if (right->top_pt->y < mark->top_pt->y) {
					/* connect apex to left side */
                        *enew = *mark;
                        mark->up = NULL;
                        enew->top_pt = mark->top_pt;
                        enew->bottom_pt = mark->next->top_pt;
                        left->up = enew;
                    } else {            /* connect apex to right side */
                        *enew = *right;
                        right->up = NULL;
                        enew->top_pt = right->top_pt;
                        enew->bottom_pt = left->top_pt;
                        mark->next->up = enew;
                    }
                    mark = NULL;
                }
                left->flag &= ~ENTER;
                right->flag &= ~ENTER;
            }
        } /* handle leave... */

        { /* find edges that crossed due to intersection */
            Poly_edge	*next, *pnew, *nnew, *prev_overlap;
            int		intersections, overlap_flag = 0;
            float	intersect_y, denum;
	    Path_vert  * PPP;

            intersections = 0;          /* no crosses so far */
            if (AEL) 
		for (next = AEL->next, prev = AEL, next_y = MAXFLT;
		     next; prev = next, next = next->next) {
		    if ( (next->x_at_cur_y == prev->x_at_cur_y) &&
			 ( _ABS(prev->inverse_slope - 
				next->inverse_slope) < EPS4 ) ) {
			prev_overlap = prev;
			overlap_flag = 1;
		    }
/* eEPS2*/
		    if ( (next->x_at_cur_y < prev->x_at_cur_y) &&
			 !((prev->flag | next->flag) & LEAVE) ) {
		      if (next->x_at_cur_y < prev->x_at_cur_y - EPS4) {
			intersections = 1;
			denum = (prev->bottom_pt->x - next->bottom_pt->x -
                             (next->bottom_pt->y * next->inverse_slope) +
                             (prev->bottom_pt->y * prev->inverse_slope));
                        if (prev->inverse_slope == next->inverse_slope) {
                            if ( denum < 0 ) {
                                intersect_y = MINFLT;
                            } else {
                                intersect_y = MAXFLT;
                            }
                        } else {
                            intersect_y = denum /
                                (prev->inverse_slope - next->inverse_slope);
                        }
                        if (intersect_y <= next_y) {
                            next_y = intersect_y;
                            if (!overlap_flag)
                                pnew = prev;
                            else {
                                if (prev_overlap->next==prev)
                                    pnew = prev_overlap;
                                else
                                    pnew = prev;
                            }
                        }      
                      } else {
                        PPP = prev->bottom_pt;
                        prev->bottom_pt = next->bottom_pt;
                        next->bottom_pt = PPP;
                      }
                    }    
                }     

            if (intersections) {        /* process top crossing */
                /*
		 * eliminate the top intersection by splitting each edge
		 * at the point of intersection and push the two new
		 * edges below the point of intersection on EL
                 */
		prev = pnew;
		if (overlap_flag)
		    overlap_flag = 0;
                next = pnew->next;

                /* create two new vertices at the point of intersection */
                MEM_ALLOC(new_vert, cur_new_verts, 2, Path_vert);
                if (cur_y > next_y) 
		    cur_y = next_y;
                new_vert->y = (new_vert+1)->y = cur_y;
                new_vert->x = (new_vert+1)->x =
                    prev->bottom_pt->x +
			prev->inverse_slope * (prev->bottom_pt->y - cur_y);

		/* prev or next ?(sn) */
		new_vert->z = (new_vert+1)->z =
		    XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y,
			       new_vert->y, next->top_pt->z,
			       next->bottom_pt->z);
		if (vnf) {
		    new_vert->nx = (new_vert+1)->nx =
			XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y,
				   new_vert->y, next->top_pt->nx,
				   next->bottom_pt->nx);
		    new_vert->ny = (new_vert+1)->ny =
			XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y,
				   new_vert->y, next->top_pt->ny,
				   next->bottom_pt->ny);
		    new_vert->nz = (new_vert+1)->nz =
			XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y, 
				   new_vert->y, next->top_pt->nz,
				   next->bottom_pt->nz);
		}
		if (vcf) {
		    new_vert->cx = (new_vert+1)->cx =
			XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y,
				   new_vert->y, next->top_pt->cx,
				   next->bottom_pt->cx);
		    new_vert->cy = (new_vert+1)->cy = 
			XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y,
				   new_vert->y, next->top_pt->cy,
				   next->bottom_pt->cy);
		    new_vert->cz = (new_vert+1)->cz =
			XgliUtInterpolV(next->top_pt->y, next->bottom_pt->y,
				   new_vert->y, next->top_pt->cz,
				   next->bottom_pt->cz);
		}
                /* create two new edges, and push on EL */
                MEM_ALLOC(pnew, cur_new_edges, 2, Poly_edge);
                nnew = pnew + 1;
                *pnew = *prev;
                *nnew = *next;
                pnew->top_pt = next->bottom_pt = new_vert;
                nnew->top_pt = prev->bottom_pt = new_vert+1;
                nnew->next = EL;
                pnew->next = nnew;
                EL = pnew;
                for (next = AEL; next; next = next->next) {
                    COMPUTE_X_AT_Y(next,cur_y);
                }
            }    
        } /* find edges that crossed ... */


        {  /* mark leaving edges and process terminating monotone polygons */
            register Poly_edge	*new_edge;
            static   Poly_edge	left_tmp, right_tmp, right_n;

            for (left = AEL, prev = NULL; left;) { /* for all edge pairs */
                right = left->next;
		if (!right) {
		    if (left == AEL)
			AEL = NULL;
                    else{
			if (prev)
                            prev->next = NULL;
                        left = NULL;
                    }
		    break;
		}
                if (left->bottom_pt->y <= cur_y) {      /* left edge leaves */
                    left->flag = LEAVE;
                    if (right->bottom_pt->y <= cur_y) { /* right edge leaves */
                        right->flag = LEAVE;

                        /* 
			 * both edges of a pair are leaving therefore we
                         * chop off the monotone polygon and triangulate it 
			 */
                        if (left->bottom_pt->y == right->bottom_pt->y) {
                          if ( right->next && right->next->top_pt ) {
                            if( (right->top_pt != right->next->top_pt) &&
                                (right->bottom_pt == right->next->bottom_pt) ){                              MEM_ALLOC(new_edge, cur_new_edges, 1, Poly_edge);                              new_edge->flag = LEAVE;
                              new_edge->top_pt = left->bottom_pt;
                              new_edge->bottom_pt = right->bottom_pt;
                              if (prev)
                                new_edge->up = prev->next;
                              else
                                new_edge->up = 0;
                              new_edge->next = right->next;
                              left_tmp = *left;
                              right_tmp = *right;
                              right_n = *right;
                              XgliUtRenderPair(&left_tmp, &right_tmp);
 
 
                              right->next = right_n.next;
                              if (prev) {
                                prev->next = new_edge;
                              } else {
                                AEL = new_edge;
                              }
                              left = new_edge->next;
                            } else {
                              left_tmp = *left;
                              right_tmp = *right;
                              right_n = *right;
                              XgliUtRenderPair(&left_tmp, &right_tmp);
 
                              right->next = right_n.next;
                              if (prev) {
                                prev->next->next = right->next;
                                left = prev->next->next;
 
                              } else {
                                AEL = right->next;
                                left = AEL;
                              }
                            }
                          } else {
                            left_tmp = *left;
                            right_tmp = *right;
                            right_n = *right;
                            XgliUtRenderPair(&left_tmp, &right_tmp);
 
                            right->next = right_n.next;
                            if (prev) {
                                prev->next->next = right->next;
                                left = prev->next->next;
 
                            } else {
                                AEL = right->next;
                                left = AEL;
                            }
                          }
                        } else if (left->bottom_pt->y < right->bottom_pt->y) {
                            /* V | VV */
                            MEM_ALLOC(new_edge, cur_new_edges, 1, Poly_edge);
                            new_edge->flag = LEAVE;
                            new_edge->top_pt = left->bottom_pt;
                            new_edge->bottom_pt = right->bottom_pt;
                            if (prev)
                                new_edge->up = prev->next;
                            else
                                new_edge->up = 0;
                            new_edge->next = right->next;
                            left_tmp = *left;
                            right_tmp = *right;
                            right_n = *right;
                            XgliUtRenderPair(&left_tmp, &right_tmp);
 
                            right->next = right_n.next;
                            if (prev) {
                                prev->next = new_edge;
                                left = new_edge;
                            } else {
                                AEL = new_edge;
                                left = AEL;
                            }
                            left = new_edge->next;
                        } else { /* right->bottom_pt->y < left->bottom_pt->y */                            MEM_ALLOC(new_edge, cur_new_edges, 1, Poly_edge);
                            new_edge->flag = LEAVE;
                            new_edge->top_pt = right->bottom_pt;
                            new_edge->bottom_pt = left->bottom_pt;
                            new_edge->up = right->next;
                            if (right->next)
                                new_edge->next = right->next->next;
                            else
                                new_edge->next = NULL;
                            left_tmp = *left;
                            right_tmp = *right;
                            right_n = *right;
                            XgliUtRenderPair(&left_tmp, &right_tmp);
 
                            right->next = right_n.next;
                            if (prev) {
                                prev->next->next = new_edge;
                                left = new_edge;
                            } else {
                                AEL = new_edge;
                                left = AEL;
                            }
                        } 
                    } else {    /* left leave, right not leave */
                        prev = left;
                        left = right->next;
                    }     
                } else {        /* left not leave */
                    if (right->bottom_pt->y <= cur_y)
                        right->flag = LEAVE;
                    prev = left;
                    left = right->next;
                }
            }    
        } /* mark leaving ... */

    } while (EL || AEL);

    /* deallocate the array of edges */
    /*free((char *)edge_buf); */
    XgliUtDecompFreeMemory();

    return(arith_errs == 0);
}

/* 
 * Sorts an array of polygon edges into ascending top_pt->y order 
 * using Hoare's Quicksort method.  This routine is called only by 
 * XgliUtPolygonD3D and by itself (recursively).  This routine
 * presumes that the top_pt and bottom_pt fields are the only 
 * significant fields of edge structures at this point, and therefore 
 * the only ones that need to be exchanged during sorting.
 */
static void
XgliUtSortEdges(Poly_edge	*first_edge,
	   Poly_edge	*last_edge)
{
    register Poly_edge	*fe = first_edge;
    register Poly_edge	*le = last_edge;
    register Poly_edge	*m;
    register float	midy;
    register Path_vert 	*temp_top_pt;
    register Path_vert 	*temp_bottom_pt;
    register int	temp_flag;

    if (fe >= le)
	return;
    /* arbitrarily use the y value of the middle edge as the partition key */
    m = (fe + ( (int)(le - fe) ) / 2);
    midy = m->top_pt->y;
    /*
     * partition the array into two partitions; one which has edges whose
     * top_pt->y is less than or equal to the key, and one which has 
     * edges whose top_pt->y is greater than or equal to the key.  Note
     * that horizontal edges are considered less than non horizontal
     * edges if their y values are equal.
     */
    do {
        while ( (fe->top_pt->y < midy) ||
	        (fe->flag && (m > fe) && (fe->top_pt->y == midy)) )
	    fe++;
        while ( (le->top_pt->y > midy) ||
	        (m->flag && (m < le) && (le->top_pt->y == midy)) )
	    le--;
        if (fe < le) {
	    temp_top_pt = le->top_pt;
	    temp_bottom_pt = le->bottom_pt;
	    temp_flag = le->flag;
	    le->top_pt = fe->top_pt;
	    le->bottom_pt = fe->bottom_pt;
	    le->flag = fe->flag;
	    fe->top_pt = temp_top_pt;
	    fe->bottom_pt = temp_bottom_pt;
	    fe->flag = temp_flag;
            fe++;
            le--;
        } else if (fe == le) {
            fe++;
            le--;
            break;
        } else
            break;
    } while (fe <= le);
    /* recursively partition each of the two partitions */
    XgliUtSortEdges(first_edge, le);
    XgliUtSortEdges(fe, last_edge);
}

/*
 * Adds the new_edge to the sorted list of edges.  The
 * list of next edges is sorted into left-to-right order according
 * to the x_at_cur_y field, and secondarily by the inverse_slope.  The
 * up pointer is a list of previous edges on this side of a pair of edges
 * representing a descending monotone polygon.  If an existing
 * edge is leaving and the new edge top vertex is the leaving edge bottom
 * vertex then the new edge pushes the leaving edge up.
 * Returns a pointer to the start of the edge list.
 */
static Poly_edge *
XgliUtAddActiveEdge(register Poly_edge	*edges,
		register Poly_edge	*new_edge,
		register float		 cy)
{
    register Poly_edge	*next_edge;

    new_edge->flag = ENTER;
    new_edge->up = NULL;
    if (!edges) {					/* new list head */
        new_edge->next = edges;
        return(new_edge);
    } else if (edges->bottom_pt == new_edge->top_pt) {	/* push list head */
	edges->flag = new_edge->flag = 0;
	new_edge->up = edges;
        new_edge->next = edges->next;
        return(new_edge);
    } else if (edges->bottom_pt->y >= cy &&		/* replace list head */
	       EDGE_IS_RIGHT_OF_EDGE(edges, new_edge)) {
        new_edge->next = edges;
        return(new_edge);
    } else {				/* this edge is right of list head */
        for (next_edge = edges; next_edge->next; next_edge = next_edge->next) {
	    if (next_edge->next->bottom_pt == new_edge->top_pt) {
		goto push;
	    } else if (next_edge->next->bottom_pt->y >= cy &&
		       EDGE_IS_RIGHT_OF_EDGE(next_edge->next, new_edge)) {
                goto insert;
	    }
        }
insert:				/* apex edge entering */
	new_edge->next  = next_edge->next;
	next_edge->next = new_edge;
	return(edges);
push:				/* continuing connected edge */
	new_edge->flag = next_edge->next->flag = 0;
	new_edge->up   = next_edge->next;
	new_edge->next = next_edge->next->next;
	next_edge->next = new_edge;
	return(edges);
    }
}

#define ADV_NEXT_PT_NSI(P)          \
    P = P->next;

#define GET_NEXT_PT_NSI(P, Q) \
    P = Q->next;

#define PUT_STACK_NSI(P, B)                                                 \
    stack_top++; stack_top->vertex = P; stack_top->on_right = B;

#define POP_STACK_ALL_NSI(P, B)                                             \
    if (stack_top >= stack) {                                           \
        P = stack_top->vertex;                                          \
        B = stack_top->on_right;					\
        stack_top--;                                                    \
    }

#define POP_STACK_PT_NSI(P)                                                 \
    if (stack_top >= stack) {                                           \
        P = stack_top->vertex;                                          \
        stack_top--;                                                    \
    }

/*----------------------------------------------------------------------*/
/*              XgliUtRenderPairNsi                                     */
/*----------------------------------------------------------------------*/

static void
XgliUtRenderPairNsi(Prp_polyline	*pl_left,
		Prp_polyline	*pl_right)
{
    register int         num_edges, left_edge, right_edge;
    int         cur_on_right; /* booleans */

    Poly_pt   *left_pt, *right_pt, *cur_pt, *pt1, *pt2,
                *stack_pt, *last_pt, *top_left, *top_right, *previous;
    stack_type  *stack_top;
    num_edges = left_edge = right_edge = 0;

    for (previous = NULL, top_left=pl_left->point2; top_left->next != NULL;
          previous = top_left, top_left = top_left->next) {
        top_left->prev = previous;
	left_edge ++;
    }
    top_left->prev = previous;

    for (previous = NULL, top_right=pl_right->point2; top_right->next != NULL;
          previous = top_right, top_right = top_right->next) {
        top_right->prev = previous;
	right_edge ++;
    }
    if (left_edge == 1 && right_edge == 1) {
        if (((pl_left->point2->pt2->x == pl_right->point2->pt2->x) &&
             (pl_left->point2->pt2->y == pl_right->point2->pt2->y) &&
             (pl_left->point2->pt2->z == pl_right->point2->pt2->z))
   	     &&
	     ((pl_left->point2->next->pt2->x == 
	       pl_right->point2->next->pt2->x) &&
	      (pl_left->point2->next->pt2->y == 
	       pl_right->point2->next->pt2->y) &&
	      (pl_left->point2->next->pt2->z == 
	       pl_right->point2->next->pt2->z)))  
	    return;
    } else if (left_edge < 1 || right_edge < 1) {
	return;
    }
    num_edges = left_edge + right_edge;
    top_right->prev = previous;
    /* Set flag if top_left and top_right are the same point */
    if (top_left->pt2->x == top_right->pt2->x &&
        top_left->pt2->y == top_right->pt2->y &&
        top_left->pt2->z == top_right->pt2->z) {
        /* If they are equal, we select the right point. Why?
         * Because we always, when y's are equal, favor the right
         * side when choosing the current point. Thus we reach
         * the right last pt first, saving processing of one point.
         * but  if the left polyline has horizontal segment as
         * the last segment, we want to process that one
         */
        if (top_left->prev->pt2->y == top_left->pt2->y )
            last_pt = top_left;
        else
            last_pt = top_right;
    }
    else {
        /* NOTE: <= sign crucial because, if two point equal in y, we
         * should take the left side.
         */
        last_pt = (top_left->pt2->y <= top_right->pt2->y) ? top_left : top_right;
    }

    MEM_ENSURE(stack, stack_size, num_edges * 2, stack_type);
    stack_top = stack - 1;

    /* First point left and first point right can be the same */
    left_pt = pl_left->point2; right_pt = pl_right->point2;
    if (left_pt->pt2->x == right_pt->pt2->x &&
        left_pt->pt2->y == right_pt->pt2->y &&
        left_pt->pt2->z == right_pt->pt2->z) {
        ADV_NEXT_PT_NSI(right_pt);
        right_pt->prev = left_pt;
    }

    /* calculate the stack */
    if (left_pt == right_pt) { /* vpex here */
        PUT_STACK_NSI(left_pt, FALSE);
        ADV_NEXT_PT_NSI(left_pt);
        ADV_NEXT_PT_NSI(right_pt);

    } else {
        if (left_pt->pt2->y > right_pt->pt2->y) {
            PUT_STACK_NSI(left_pt, FALSE);
            ADV_NEXT_PT_NSI(left_pt);
        } else {
            PUT_STACK_NSI(right_pt, TRUE);
            ADV_NEXT_PT_NSI(right_pt);
        }
    }    

    /* second pt on the stack */

    if (left_pt->pt2->y > right_pt->pt2->y) {
        PUT_STACK_NSI(left_pt, FALSE);
        ADV_NEXT_PT_NSI(left_pt);
    } else {
        PUT_STACK_NSI(right_pt, TRUE);
        ADV_NEXT_PT_NSI(right_pt);
    }

    while (TRUE) {
        /* get current point. if equal, pull the right side first */
        if (left_pt && (!right_pt || left_pt->pt2->y > right_pt->pt2->y)) {
            cur_pt = left_pt;
            cur_on_right = FALSE;
            ADV_NEXT_PT_NSI(left_pt);
        } else {
            cur_pt = right_pt;
            cur_on_right = TRUE;
            ADV_NEXT_PT_NSI(right_pt);
        }

        if (cur_pt == last_pt) {
            /* we're done!! */

            POP_STACK_PT_NSI(pt1);
            num_edges = 3 + stack_top-stack;
            POP_STACK_PT_NSI(pt2);
            if (cur_pt) {
                GFX_NSI_TRI_STAR_BEGIN(num_edges, cur_pt, pt1, pt2);
            } else
                break;
            while (stack_top >= stack) {
                POP_STACK_PT_NSI(pt2);
                GFX_NSI_TRI_STAR_NEXT(pt2);
            }
            GFX_TRI_STAR_END;
            return;
        } else {
            int          save_on_right;

            /* get the point prior to the current point */
            pt1 = cur_pt->prev;
            if (pt1 == NULL) {
                pt1 = (cur_on_right) ? pl_left->point2 : pl_right->point2;
            }
            /* get the point at the base of the stack */
            stack_pt = stack->vertex;

            if  (pt1 == stack_pt) {
                POP_STACK_ALL_NSI(pt1, save_on_right);
                num_edges = 3 + stack_top - stack;
                POP_STACK_PT_NSI(pt2);
                if (cur_pt) {
                    GFX_NSI_TRI_STAR_BEGIN(num_edges, cur_pt, pt1, pt2);
                }else
                    break;
                while (stack_top >= stack) {
                    POP_STACK_PT_NSI(pt2);
                    GFX_NSI_TRI_STAR_NEXT(pt2);
                }
                GFX_TRI_STAR_END;
                PUT_STACK_NSI(pt1, save_on_right);
                PUT_STACK_NSI(cur_pt, cur_on_right);
            } else {
                stack_pt = stack_top->vertex;
                if (pt1 == stack_pt) {
                    while (stack_top > stack) {

                        /* Is the angle at point xi less than 180? */
                        int             xi_less_than_180;
                        Poly_pt         *pt_bot;
                        float           slope1, slope2, denom;
                        int             i;

                        /* Get the prior pt to the top of the stack--which is
                         * is the point below the top of the stack on the
                         * same side as the top of the stack (barring running
                         * past the end of the list.
                         */
                        for (i=1;
                             (stack_top-i) >= stack &&
                                 stack_top->on_right != (stack_top-i)->on_right;
                             i++) {
                        }
                        i--; /* correct for extra increment */
                        pt_bot = (stack_top-i)->vertex;


                        denom = pt_bot->pt2->y - stack_pt->pt2->y;
                        if (denom != 0.0)
                            slope1 = (stack_pt->pt2->x - pt_bot->pt2->x) / denom;
                        else
                            slope1 = ((stack_pt->pt2->x - pt_bot->pt2->x) > 0.0) ?
                                MAXFLT : MINFLT;

                        denom = stack_pt->pt2->y - cur_pt->pt2->y;
                        if (denom != 0.0)
                            slope2 = (cur_pt->pt2->x - stack_pt->pt2->x) / denom;
                        else
                            slope2 = ((cur_pt->pt2->x - stack_pt->pt2->x) > 0.0) ?
                                MAXFLT : MINFLT;

                        if (stack_top->on_right)
                            xi_less_than_180 = ((slope1 > slope2) ?
                                                TRUE : FALSE);
                        else
                            xi_less_than_180 =  ((slope1 < slope2) ?
                                                 TRUE : FALSE);

                        if (xi_less_than_180) {
                            pt2 = (stack_top-1)->vertex;
                            if (cur_pt) {
                                GFX_NSI_TRI_STAR_BEGIN(3, cur_pt, pt2, stack_pt);
                            } else
                                break;
                            GFX_TRI_STAR_END;
                            stack_pt = pt2;
                            stack_top--;
                        }
                        else
                            break;
                    }
                    PUT_STACK_NSI(cur_pt, cur_on_right);
                } else {
                    /* fprintf(stderr, "lh_2cc_pg.c: Can't get here??!!\n"); */
                    return;
                }
            }    
        }    
    }    
}
/* ============== MACROS FOR RENDER_PAIR_P ================================= */

#define ADV_NEXT_PT(P, E, B)						\
    /* P for current pt; E for current edge; B is TRUE if cur_pt at bottom */\
    if (B) {								\
	P = E->top_pt; B = FALSE;					\
    } else {								\
	if (!E->up)							\
	    P = NULL;							\
	else if (E->top_pt != E->up->bottom_pt) { 			\
	    E = E->up;  P = E->bottom_pt;  B = TRUE;			\
	} else {							\
	    E = E->up; P = E->top_pt; B = FALSE;			\
	} 								\
    }

#define GET_NEXT_PT(P, E, B) 						\
    /* P for current pt; E for current edge; B is TRUE if cur_pt at bottom */ \
    if (B) {								\
	P = E->top_pt;							\
    } else { 								\
	if (!E->up) 							\
	    P = NULL;							\
	else if (E->top_pt != E->up->bottom_pt) {			\
	    P = E->up->bottom_pt;					\
	} else {							\
	    P = E->up->top_pt;						\
	} 								\
    }

#define GET_PRIOR_PT(P, E, B)						\
    if (!B) {								\
	P = E->bottom_pt; 						\
    } else {  								\
	if (E == bottom_left || E == bottom_right) {			\
	    P = E->next->bottom_pt;					\
	} else if (E->bottom_pt != E->next->top_pt) {  			\
	    P = E->next->top_pt;					\
	} else {  							\
	    P = E->next->bottom_pt; 					\
	}  								\
    }

#define GET_PT(P, E, B) P = (B) ? E->bottom_pt : E->top_pt

#define PUT_STACK(E, B)							\
    stack_top++; stack_top->edge = E; stack_top->on_bot = B; 

#define POP_STACK_ALL(P, E, B) 						\
    if (stack_top >= stack) {  						\
        E = stack_top->edge;						\
	B = stack_top->on_bot;						\
	GET_PT(P, E, B); 						\
	stack_top--;							\
    }

#define POP_STACK_PT(P)   						\
    if (stack_top >= stack) {  						\
	GET_PT(P, stack_top->edge, stack_top->on_bot);			\
	stack_top--; 							\
    }

#define CONNECT_EDGES(E1, B1, E2, B2) 					\
    if (E1 != E2) {  							\
	if (B1) 							\
	    E1->next = E2;  						\
	else {								\
	    E1->next = E2; 						\
	    GET_PT(E1->bottom_pt, E2, B2); 				\
	}								\
    }

static void

/*----------------------------------------------------------------------*/
/*              XgliUtRenderPair                                        */
/*----------------------------------------------------------------------*/

XgliUtRenderPair(Poly_edge* bottom_left,
	    Poly_edge* bottom_right)
{
    int		num_edges;
    int		cur_on_right, xi_on_right;
    Poly_edge	*prior;
    Poly_edge	*top_left, *top_right, *cur_edge;
    int		left_on_bot, right_on_bot, cur_on_bot;
    Path_vert	*left_pt, *right_pt, *cur_pt,
		*pt1, *pt2, *stack_pt, *last_pt;
    stack_type	*stack_top;

    prior = bottom_left; /* prior is the left edge */
    num_edges = 0;
    for (right = cur_edge = bottom_right; cur_edge; 
	 cur_edge = cur_edge->up, num_edges++) {
        cur_edge->next = prior;
        prior = cur_edge;
    }
    for (cur_edge = right; cur_edge->up; cur_edge = cur_edge->up)
	;
    top_right = cur_edge;

    prior = bottom_right;
    for (left = cur_edge = bottom_left; cur_edge; 
	 cur_edge = cur_edge->up, num_edges++) {
        cur_edge->next = prior;
        prior = cur_edge;
    }
    for (cur_edge = left; cur_edge->up; cur_edge = cur_edge->up)
	;
    top_left = cur_edge;

    last_pt = (top_left->top_pt->y <= top_right->top_pt->y) ?
	top_left->top_pt : top_right->top_pt; /* NOTE: <= sign crucial */
    MEM_ENSURE(stack, stack_size, num_edges * 2, stack_type);
    stack_top = stack - 1;

    /* calculate the stack */

    left_on_bot = TRUE; 
    right_on_bot = TRUE;
    GET_PT(left_pt, left, left_on_bot);
    GET_PT(right_pt, right, right_on_bot);
    if (left_pt == right_pt) { /* vpex here */
        PUT_STACK(left, left_on_bot);
        ADV_NEXT_PT(left_pt, left, left_on_bot);
        ADV_NEXT_PT(right_pt, right, right_on_bot);
    } else {
        if (left_pt->y > right_pt->y) {
            PUT_STACK(left, left_on_bot);
            ADV_NEXT_PT(left_pt, left, left_on_bot);
        } else {
            PUT_STACK(right, right_on_bot);
            ADV_NEXT_PT(right_pt, right, right_on_bot);
        }
    }    

    /* second pt on the stack */

    if (left_pt->y > right_pt->y) {
        PUT_STACK(left, left_on_bot);
        ADV_NEXT_PT(left_pt, left, left_on_bot);
        xi_on_right = FALSE;
    } else {
        PUT_STACK(right, right_on_bot);
        ADV_NEXT_PT(right_pt, right, right_on_bot);
        xi_on_right = TRUE;
    }

    while (TRUE) {
        if (left_pt && (!right_pt || left_pt->y > right_pt->y)) {
            cur_pt = left_pt;
            cur_edge = left;
            cur_on_bot = left_on_bot;
            cur_on_right = FALSE;
            ADV_NEXT_PT(left_pt, left, left_on_bot);
        } else {
            cur_pt = right_pt;
            cur_edge = right;
            cur_on_bot = right_on_bot;
            cur_on_right = TRUE;
            ADV_NEXT_PT(right_pt, right, right_on_bot);
        }

        if (cur_pt == last_pt) {
            /* we're done!! */
            POP_STACK_PT(pt1);
            num_edges = 3 + stack_top-stack;
            POP_STACK_PT(pt2);
	    if (cur_pt) {
                GFX_TRI_STAR_BEGIN(num_edges, cur_pt, pt1, pt2);
	    }else
		break;
            while(stack_top >= stack) {
                POP_STACK_PT(pt2);
                GFX_TRI_STAR_NEXT(pt2);
            }
            GFX_TRI_STAR_END;
            return;
        }
        else {
	    int		save_on_bot;
            Poly_edge	*save_edge;

            GET_PRIOR_PT(pt1, cur_edge, cur_on_bot);
            GET_PT(stack_pt, stack->edge, stack->on_bot);

            if (pt1 == stack_pt) {
                POP_STACK_ALL(pt1, save_edge, save_on_bot);
                num_edges = 3 + stack_top - stack;
                POP_STACK_PT(pt2);
		if (cur_pt) {
                    GFX_TRI_STAR_BEGIN(num_edges, cur_pt, pt1, pt2);
		}else
		    break;
                while (stack_top >= stack) {
                    POP_STACK_PT(pt2);
                    GFX_TRI_STAR_NEXT(pt2);
                }
                GFX_TRI_STAR_END;
                PUT_STACK(save_edge, save_on_bot);
                PUT_STACK(cur_edge, cur_on_bot);
                CONNECT_EDGES(cur_edge, cur_on_bot, save_edge, save_on_bot);
                xi_on_right = cur_on_right;
            } else {
                GET_PT(stack_pt, stack_top->edge, stack_top->on_bot);

                if (pt1 == stack_pt) {
                    while (stack_top > stack) {
                        /* Is the angle at point xi less than 180? */
			int		xi_less_than_180;
                        Path_vert	*pt_bot;
                        float		slope1, slope2, denom;

                        GET_PRIOR_PT(pt_bot, stack_top->edge,
				     stack_top->on_bot);

                        denom = pt_bot->y - stack_pt->y;
                        if (denom != 0.0)
                            slope1 = (stack_pt->x - pt_bot->x) / denom;
                        else
                         slope1= ((stack_pt->x-pt_bot->x) > 0.0) ? 
			     MAXFLT : MINFLT;
                        denom = stack_pt->y - cur_pt->y;
                        if (denom != 0.0)
                            slope2 = (cur_pt->x - stack_pt->x) / denom;
                        else
                            slope2 = ((cur_pt->x - stack_pt->x) > 0.0) ?
				MAXFLT : MINFLT;

                        if (xi_on_right)
                            xi_less_than_180 = ((slope1 > slope2) ?
						TRUE : FALSE);
                        else
                            xi_less_than_180= ((slope1 < slope2) ?
					       TRUE : FALSE);

                        if (xi_less_than_180) {
			    GET_PT(pt2, (stack_top - 1)->edge,
				   (stack_top - 1)->on_bot);
			    if (cur_pt) {
                                GFX_TRI_STAR_BEGIN(3, cur_pt, pt2, stack_pt);
			    } else
				break; 
                            GFX_TRI_STAR_END;
                            stack_pt = pt2;
                            stack_top--;
                        }
                        else
                            break;
                    }
                    CONNECT_EDGES(cur_edge, cur_on_bot,
                                  stack_top->edge, stack_top->on_bot);
                    PUT_STACK(cur_edge, cur_on_bot);
                    xi_on_right = cur_on_right;
                } else {
                    /* fprintf(stderr, "lh_2cc_pg.c: Can't get here??!!\n");*/
		    return;
                }
            }    
        }    
    }    
}

static void
XgliUtCheckTriangleSpace()
{
register   int	offs, pt_offs, col_offs, norm_offs;

    if ( (out_nsp >= dcmp_n_sp_allocated) || 
        (out_npt >= dcmp_n_vtx_allocated) ) {
        dcmp_n_sp_allocated *= 10;
        dcmp_n_vtx_allocated = dcmp_n_sp_allocated * 24;
        offs = out_sp - dcmp_sps;
        pt_offs = pt  - dcmp_pts;
        if (vcf) {
            col_offs = col - dcmp_cols;
        } else {
    	    col_offs = 0;
        }
        if (vnf) {
            norm_offs = norm - dcmp_norms;
        } else {
            norm_offs = 0;
	}
	dcmp_sps = (Xgl_pt_list *) realloc((char *)dcmp_sps,
		  (unsigned) dcmp_n_sp_allocated * 
		  sizeof(Xgl_pt_list));
	out_sp = dcmp_sps + offs;
	dcmp_pts = (Xgl_pt_f3d *) realloc((char *)dcmp_pts,
		 (unsigned) dcmp_n_vtx_allocated *
		 sizeof(Xgl_pt_f3d));
	pt = dcmp_pts + pt_offs;
	dcmp_cols = (Xgl_color *)realloc((char *)dcmp_cols, (unsigned) dcmp_n_vtx_allocated *
	      sizeof(Xgl_color));
	col = dcmp_cols + col_offs;
 	dcmp_norms = (Xgl_pt_f3d *) 
                realloc((char *)dcmp_norms, (unsigned) dcmp_n_vtx_allocated *
		    sizeof(Xgl_pt_f3d));
	norm = dcmp_norms + norm_offs;
    }
}

static void
XgliUtAddPoint(Path_vert *a)
{
    pt->x = a->x;
    pt->y = a->y;
    pt->z = a->z;
    pt++;

    if (vnf) {
	norm->x = a->nx;
	norm->y = a->ny;
	norm->z = a->nz;
	norm++;
    }
    if (vcf) {
	if (current_color_type == XGL_COLOR_RGB) {
	    col->rgb.r = a->cx;
	    col->rgb.g = a->cy;
	    col->rgb.b = a->cz;
	    col++;
	} else {
	    col->index = a->index;
	    col++;
	}
    }
}

static void
XgliUtAddPointNsi(Nsi_pt *a)
{
    pt->x = a->x;
    pt->y = a->y;
    pt->z = a->z;
    pt++;

    if (vnf) {
	norm->x = a->nx;
	norm->y = a->ny;
	norm->z = a->nz;
	norm++;
    }
    if (vcf) {
	if (current_color_type == XGL_COLOR_RGB) {
	    col->rgb.r = a->cx;
	    col->rgb.g = a->cy;
	    col->rgb.b = a->cz;
	    col++;
	} else {
	    col->index = a->index;
	    col++;
	}
    }
}



#define DCMPD_PROJECT_TO_PLANE(project_type, vcf,vnf,in_pl,num_in_pt_lists,nvtx_list, vtx_list,color_type)	\
    XgliUtDcmpdProjectToPlane(project_type, vcf,vnf,in_pl,num_in_pt_lists,nvtx_list, vtx_list,color_type)

/*
 * map one facet vertex data into the plan for dcmp and put
 * into the algorithm internal data structure 
 * Project_type        *project_type;
 * int                 vcf,vnf;
 * Xgl_pt_list         in_pl[];
 * Xgl_usgn32          num_in_pt_lists;
 * int                 *nvtx_list;
 * Path_vert           *vtx_list;
 * Xgl_color_type      color_type;
*/

static void
XgliUtDcmpdProjectToPlane(Project_type	*project_type,
		       int 		 vcf,
		       int 		 vnf,
		       Xgl_pt_list	 in_pl[],
		       Xgl_usgn32	 num_in_pt_lists,
		       int		*nvtx_list,
		       Path_vert	*vtx_list,
		       Xgl_color_type	 color_type)
{
    int			i, j;
    Xgl_pt_list         *bound;
    Xgl_pt_f3d          *pt_coord, *pt_normal, *prev_pt;
    Xgl_color		*pt_color;
    int			*nvtx;
    Path_vert		*vtx;

    nvtx = nvtx_list;
    vtx = vtx_list;
    bound = in_pl;

    for (j = 0 ; j < num_in_pt_lists ; j++, bound++, nvtx ++) {
        *nvtx = (int) bound->num_pts;
        prev_pt = NULL;
        /* for each point in the bound */
        for (i = 0; i < bound->num_pts; i++, vtx++) {

	/*  Map to coordinate system convinient for triangulation   */
    	    switch(bound->pt_type) {
		case XGL_PT_F3D:
		    pt_coord = &bound->pts.f3d[i];
		    break;
    		case XGL_PT_COLOR_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_f3d[i];
		    pt_color = &bound->pts.color_f3d[i].color;
		    break;
                case XGL_PT_NORMAL_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.normal_f3d[i];
		    pt_normal = &bound->pts.normal_f3d[i].normal;
		    break;
                case XGL_PT_COLOR_NORMAL_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_normal_f3d[i];
		    pt_color = &bound->pts.color_normal_f3d[i].color;
		    pt_normal = &bound->pts.color_normal_f3d[i].normal;
		    break;
		    
		/* Ignore flag value in original points */
		case XGL_PT_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.flag_f3d[i];
		    break;
    		case XGL_PT_COLOR_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_flag_f3d[i];
		    pt_color = &bound->pts.color_flag_f3d[i].color;
		    break;
                case XGL_PT_NORMAL_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.normal_flag_f3d[i];
		    pt_normal = &bound->pts.normal_flag_f3d[i].normal;
		    break;
                case XGL_PT_COLOR_NORMAL_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_normal_flag_f3d[i];
		    pt_color = &bound->pts.color_normal_flag_f3d[i].color;
		    pt_normal = &bound->pts.color_normal_flag_f3d[i].normal;
		    break;
            }
	    switch(*project_type) {
		  case YZ_PROJECT:
		    /* compare and see if the point is
		       a duplicate point of the previous one */
		    if (!prev_pt)
			prev_pt = pt_coord;
		    else {
		        if (((_ABS(pt_coord->y - prev_pt->y)) < EPS2)
		         && ((_ABS(pt_coord->z - prev_pt->z)) < EPS2))
 			{
			    /* same point, skip this point */
			    vtx --;
			    (*nvtx) --;
			    continue;
			} else
			    prev_pt = pt_coord;
		    }
		    vtx->x = pt_coord->y;
		    vtx->y = pt_coord->z;
		    vtx->z = pt_coord->x;
		    if (vnf) {
			vtx->nx = pt_normal->y;
			vtx->ny = pt_normal->z;
			vtx->nz = pt_normal->x;
		    }
		    break;

		  case ZX_PROJECT:
		    /* compare and see if the point is
		       a duplicate point of the previous one */
		    if (!prev_pt)
			prev_pt = pt_coord;
		    else {
		        if (((_ABS(pt_coord->x - prev_pt->x)) < EPS2)
		         && ((_ABS(pt_coord->z - prev_pt->z)) < EPS2))
 			{
			    /* same point, skip this point */
			    vtx --;
			    (*nvtx) --;
			    continue;
			} else
			    prev_pt = pt_coord;
		    }
		    vtx->x = pt_coord->z;
		    vtx->y = pt_coord->x;
		    vtx->z = pt_coord->y;
		    if (vnf) {
			vtx->nx = pt_normal->z;
			vtx->ny = pt_normal->x;
			vtx->nz = pt_normal->y;
		    }
		    break;

		  case XY_PROJECT:
		    /* compare and see if the point is
		       a duplicate point of the previous one */
		    if (!prev_pt)
			prev_pt = pt_coord;
		    else {
		        if (((_ABS(pt_coord->x - prev_pt->x)) < EPS2)
		         && ((_ABS(pt_coord->y - prev_pt->y)) < EPS2))
 			{
			    /* same point, skip this point */
			    vtx --;
			    (*nvtx) --;
			    continue;
			} else
			    prev_pt = pt_coord;
		    }
		    vtx->x = pt_coord->x;
		    vtx->y = pt_coord->y;
		    vtx->z = pt_coord->z;
		    if (vnf) {
			vtx->nx = pt_normal->x;
			vtx->ny = pt_normal->y;
			vtx->nz = pt_normal->z;
		    }
		    break;
		}
		if (vcf) {
		    if (color_type == XGL_COLOR_RGB) {
			vtx->cx = pt_color->rgb.r;
			vtx->cy = pt_color->rgb.g;
			vtx->cz = pt_color->rgb.b;
		    } else {
			vtx->index = (int) pt_color->index;
		    }
		}
	    }
	    if (*nvtx < 3) {
		vtx -= *nvtx;
		*nvtx = 0;
	    }
	} /* for each bound */
}

#define DCMPD_PROJECT_TO_PLANE_NSI(project_type, vcf,vnf,in_pl, num_pts_in_lists, nvtx_nsi_list, vtx_nsi_list,color_type) \
    XgliUtDcmpdProjectToPlaneNsi(project_type, vcf,vnf,in_pl, num_pts_in_lists, nvtx_nsi_list, vtx_nsi_list,color_type) 

/*
 * map one facet vertex data into the plan for dcmp and put
 * into the algorithm internal data structure 
 * Project_type        *project_type;
 * int                 vcf,vnf;
 * Xgl_pt_list         in_pl[];
 * Xgl_usgn32          num_in_pt_lists;
 * int                 *nvtx_list;
 * Poly_pt             *vtx_list;
 * Xgl_color_type      color_type;
*/

static void
XgliUtDcmpdProjectToPlaneNsi(Project_type		*project_type,
			   int			 vcf,
			   int			 vnf,
			   Xgl_pt_list		 in_pl[],
			   Xgl_usgn32		 num_in_pt_lists,
			   int			*nvtx_nsi_list,
			   Poly_pt		*vtx_nsi_list,
			   Xgl_color_type	 color_type) 
{
    int			i, j;
    Xgl_pt_list         *bound;
    Xgl_pt_f3d   	*pt_coord, *pt_normal, *prev_pt;
    Xgl_color		*pt_color;
    int			*nvtx;
    Poly_pt       	*vtx; 
    Nsi_pt              *pt_nsi;

    bound = in_pl;
    nvtx = nvtx_nsi_list;
    vtx = vtx_nsi_list;
    pt_nsi = pt_list_nsi;

    for (j = 0 ; j < num_in_pt_lists ; j++, bound++, nvtx ++) {
        *nvtx = (int) bound->num_pts;
        prev_pt = NULL;
        /* for each point in the bound */
        for (i = 0; i < bound->num_pts; i++, vtx++, pt_nsi++) {
            vtx->pt2 = pt_nsi;

	/*  Map to coordinate system convinient for triangulation   */
    	    switch(bound->pt_type) {
		case XGL_PT_F3D:
		    pt_coord = &bound->pts.f3d[i];
		    break;
    		case XGL_PT_COLOR_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_f3d[i];
		    pt_color = &bound->pts.color_f3d[i].color;
		    break;
                case XGL_PT_NORMAL_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.normal_f3d[i];
		    pt_normal = &bound->pts.normal_f3d[i].normal;
		    break;
                case XGL_PT_COLOR_NORMAL_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_normal_f3d[i];
		    pt_color = &bound->pts.color_normal_f3d[i].color;
		    pt_normal = &bound->pts.color_normal_f3d[i].normal;
		    break;
		    
		/* Ignore flag value in original points */
		case XGL_PT_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.flag_f3d[i];
		    break;
    		case XGL_PT_COLOR_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_flag_f3d[i];
		    pt_color = &bound->pts.color_flag_f3d[i].color;
		    break;
                case XGL_PT_NORMAL_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.normal_flag_f3d[i];
		    pt_normal = &bound->pts.normal_flag_f3d[i].normal;
		    break;
                case XGL_PT_COLOR_NORMAL_FLAG_F3D:
		    pt_coord = (Xgl_pt_f3d *)&bound->pts.color_normal_flag_f3d[i];
		    pt_color = &bound->pts.color_normal_flag_f3d[i].color;
		    pt_normal = &bound->pts.color_normal_flag_f3d[i].normal;
		    break;
            }
	    switch(*project_type) {
		  case YZ_PROJECT:
		    /* compare and see if the point is
		       a duplicate point of the previous one */
		    if (!prev_pt)
			prev_pt = pt_coord;
		    else {
		        if (((_ABS(pt_coord->y - prev_pt->y)) < EPS2)
		         && ((_ABS(pt_coord->z - prev_pt->z)) < EPS2))
 			{
			    /* same point, skip this point */
			    vtx --;
                            pt_nsi --;
			    (*nvtx) --;
			    continue;
			} else
			    prev_pt = pt_coord;
		    }
		    vtx->pt2->x = pt_coord->y;
		    vtx->pt2->y = pt_coord->z;
		    vtx->pt2->z = pt_coord->x;
		    if (vnf) {
			vtx->pt2->nx = pt_normal->y;
			vtx->pt2->ny = pt_normal->z;
			vtx->pt2->nz = pt_normal->x;
		    }
		    break;

		  case ZX_PROJECT:
		    /* compare and see if the point is
		       a duplicate point of the previous one */
		    if (!prev_pt)
			prev_pt = pt_coord;
		    else {
		        if (((_ABS(pt_coord->x - prev_pt->x)) < EPS2)
		         && ((_ABS(pt_coord->z - prev_pt->z)) < EPS2))
 			{
			    /* same point, skip this point */
			    vtx --;
                            pt_nsi --;
			    (*nvtx) --;
			    continue;
			} else
			    prev_pt = pt_coord;
		    }
		    vtx->pt2->x = pt_coord->z;
		    vtx->pt2->y = pt_coord->x;
		    vtx->pt2->z = pt_coord->y;
		    if (vnf) {
			vtx->pt2->nx = pt_normal->z;
			vtx->pt2->ny = pt_normal->x;
			vtx->pt2->nz = pt_normal->y;
		    }
		    break;

		  case XY_PROJECT:
		    /* compare and see if the point is
		       a duplicate point of the previous one */
		    if (!prev_pt)
			prev_pt = pt_coord;
		    else {
		        if (((_ABS(pt_coord->x - prev_pt->x)) < EPS2)
		         && ((_ABS(pt_coord->y - prev_pt->y)) < EPS2))
 			{
			    /* same point, skip this point */
			    vtx --;
                            pt_nsi --;
			    (*nvtx) --;
			    continue;
			} else
			    prev_pt = pt_coord;
		    }
		    vtx->pt2->x = pt_coord->x;
		    vtx->pt2->y = pt_coord->y;
		    vtx->pt2->z = pt_coord->z;
		    if (vnf) {
			vtx->pt2->nx = pt_normal->x;
			vtx->pt2->ny = pt_normal->y;
			vtx->pt2->nz = pt_normal->z;
		    }
		    break;
		}
		if (vcf) {
		    if (color_type == XGL_COLOR_RGB) {
			vtx->pt2->cx = pt_color->rgb.r;
			vtx->pt2->cy = pt_color->rgb.g;
			vtx->pt2->cz = pt_color->rgb.b;
		    } else {
			vtx->pt2->index = (int) pt_color->index;
		    }
		}
	    }
	    if (*nvtx < 3) {
		vtx -= *nvtx;
                pt_nsi -= *nvtx;
		*nvtx = 0;
	    }
    } /* for each bound */
}

/* This computes the facet normal of the current output polygon and
 * checks it against the original polygon's facet normal.  If they
 * don't line up, then we indicate that the orientation needs to be
 * reversed. */
int fn_ok(Xgl_pt_f3d*		 dcmp_pt,
	  Project_type		 project_type,
	  Xgl_pt_f3d*		 d_c_normal,
	  Xgl_geom_normal	 geom_normal_type,
	  Xgl_boolean		 normal_flip)
{

    float	temp_fn[3];
    Xgl_pt_f3d *pt0, *pt1, *pt2;
    int identical, colinear;
    float delta1_x, delta1_y, delta1_z;
    float delta2_x, delta2_y, delta2_z;
    float lambda_x, lambda_y, lambda_z;
    float length;
    int i, curr_pt, step_pt;

    if (geom_normal_type==XGL_GEOM_NORMAL_FIRST_POINTS) {
	curr_pt = 0;
	step_pt = 1;
    } else {
	curr_pt = (int) dcmp_sp->num_pts-1;
	step_pt = -1;
    }

    pt0 = &dcmp_pt[curr_pt];
    curr_pt += step_pt;

    /* Get next non-identical point.
     * It does not matter that the (x,y,z) values are jumbled. */
    identical = 1;
    for ( i=1 ; identical && i<dcmp_sp->num_pts ; i++ ) {
	pt1 = &dcmp_pt[curr_pt];
	curr_pt += step_pt;

	delta1_x = pt1->x - pt0->x;
	delta1_y = pt1->y - pt0->y;
	delta1_z = pt1->z - pt0->z;

	identical = (delta1_x==0.0 && delta1_y==0.0 && delta1_z==0.0);
    }

    /* Get next non-colinear point.
     * It does not matter that the (x,y,z) values are jumbled. */
    colinear = 1;
    for ( ; colinear && i<dcmp_sp->num_pts ; i++ ) {
	pt2 = &dcmp_pt[curr_pt];
	curr_pt += step_pt;

	delta2_x = pt2->x - pt0->x; 
	delta2_y = pt2->y - pt0->y;
	delta2_z = pt2->z - pt0->z;

	lambda_x = (delta2_x!=0.0) ? delta1_x/delta2_x : infinity();
	lambda_y = (delta2_y!=0.0) ? delta1_y/delta2_y : infinity();
	lambda_z = (delta2_z!=0.0) ? delta1_z/delta2_z : infinity();

	colinear = (lambda_x==lambda_y && lambda_y==lambda_z);
    }

    if (identical || colinear) {
	return 1;  /* indicate it's ok to spit out coords in current order */
    }

    switch(project_type) {
	case YZ_PROJECT :
	    temp_fn[0] = delta1_x*delta2_y - delta2_x*delta1_y;
	    temp_fn[1] = delta2_z*delta1_y - delta1_z*delta2_y;
	    temp_fn[2] = delta1_z*delta2_x - delta2_z*delta1_x;
	    break;
	case ZX_PROJECT :
	    temp_fn[0] = delta1_z*delta2_x - delta2_z*delta1_x;
	    temp_fn[1] = delta2_y*delta1_x - delta1_y*delta2_x;
	    temp_fn[2] = delta1_y*delta2_z - delta2_y*delta1_z;
	    break;
	case XY_PROJECT :
	    temp_fn[0] = delta1_y*delta2_z - delta2_y*delta1_z;
	    temp_fn[1] = delta2_x*delta1_z - delta1_x*delta2_z;
	    temp_fn[2] = delta1_x*delta2_y - delta2_x*delta1_y;
	    break;
    }
    if (normal_flip) {
	temp_fn[0] = -temp_fn[0];
	temp_fn[1] = -temp_fn[1];
	temp_fn[2] = -temp_fn[2];
    }
    /* normalize it -- this should be removed! */
    length = 1.0/sqrt(temp_fn[0]*temp_fn[0] + temp_fn[1]*temp_fn[1] + temp_fn[2]*temp_fn[2]);
    temp_fn[0] *= length;
    temp_fn[1] *= length;
    temp_fn[2] *= length;

    if ((temp_fn[0]*d_c_normal->x + temp_fn[1]*d_c_normal->y +
	  temp_fn[2]*d_c_normal->z) > 0.0) {
	return 1;  /* indicate it's ok to spit out coords in current order */
    } else {
	return 0;  /* indicate the order must be reversed */
    }
}

#define	XGL_TSTAR_FLAGS (XGL_TRIANGLE_STAR | XGL_DRAW_EDGE | XGL_DRAW_PREV_EDGE)

/*
 * Routine:     XgliUtDecomposePgon
 *
 * Purpose:     decompose one complex polygon
 *              facet into triangle strips, facet normal is
 *              provided.
 *
 * Input:
 *	        facet_type  - facet type of input pgon 
 *           	facet       - facet info
 *        	num_in_pt_lists	- number of pt lists (ie. bounds) in 
 *				   input pgon
 *        	in_pl       - array of pt lists for input pgon 
 *              num_out_pt_lists - number of pt lists in output pgon
 *   	        out_pl      - pointer to output point list of 
 *                            triangle stars
 *              color_type  - color type (index or rgb)
 *
 * Output:
 *      polygon facet converted into strips of triangle stars
 *      return 1 if successful, 0 if memory allocation fails
 *
 */
int XgliUtDecomposePgon(Xgl_facet_type	facet_type,
		    Xgl_facet*		facet,
		    Xgl_usgn32		num_in_pt_lists,
		    Xgl_pt_list*	in_pl,
		    Xgl_usgn32*		num_out_pt_lists,
		    Xgl_pt_list**	out_pl,
		    Xgl_color_type	color_type,
		    Xgl_pt_f3d*		d_c_normal,
		    Xgl_geom_normal	geom_normal_type,
		    Xgl_boolean		normal_flip)
{
    register int	i, j, vertices, r_flag;
    Xgl_pt_f3d   	*dcmp_pt, *dcmp_norm;
    Xgl_color		*dcmp_col;
    Project_type	project_type;
    Xgl_pt_f3d          *facet_normal;
    Xgl_pt_list         *out_pt_list;

    int		curr_pt, step_pt;

    vnf = vcf = 0;
    facet_normal = NULL;
    vertices = 0;
    current_color_type = color_type;
    for (i = 0; i < num_in_pt_lists; i ++) {
	vertices += (int) in_pl[i].num_pts;
    }


    /* assume all points in the point list have the same point type */
    switch(in_pl[0].pt_type) {
    case XGL_PT_COLOR_FLAG_F3D:
    case XGL_PT_COLOR_F3D:
	vcf = 1;
	break;
    case XGL_PT_NORMAL_FLAG_F3D:
    case XGL_PT_NORMAL_F3D:
	vnf = 1;
	break;
    case XGL_PT_COLOR_NORMAL_FLAG_F3D:
    case XGL_PT_COLOR_NORMAL_F3D:
	vcf = vnf = 1;
	break;
    }

    if (!initialized) {
        initialized = TRUE;
        dcmp_n_sp_allocated = (int) (num_in_pt_lists * 10); 
        dcmp_n_vtx_allocated = dcmp_n_sp_allocated * 24;
        dcmp_sps = (Xgl_pt_list *) malloc((unsigned)(dcmp_n_sp_allocated *
					   sizeof(Xgl_pt_list)));
        dcmp_cols = (Xgl_color *)malloc((unsigned)(dcmp_n_vtx_allocated * sizeof(Xgl_color)));
        dcmp_pts = (Xgl_pt_f3d *) malloc((unsigned)(dcmp_n_vtx_allocated *
					    sizeof(Xgl_pt_f3d)));
        dcmp_norms = (Xgl_pt_f3d *) malloc((unsigned)(dcmp_n_vtx_allocated *
					      sizeof(Xgl_pt_f3d)));
    } else {
	r_flag = 0;
        if (dcmp_n_sp_allocated <= num_in_pt_lists) {
            dcmp_n_sp_allocated = (int) (num_in_pt_lists * 10);
            dcmp_sps = 
		(Xgl_pt_list *)realloc((char *)dcmp_sps, (unsigned) dcmp_n_sp_allocated *
					  sizeof(Xgl_pt_list));
	    r_flag = 1;
        }
        if ((r_flag &&
	     (dcmp_n_vtx_allocated <= (dcmp_n_sp_allocated * 24))) ||
            (dcmp_n_vtx_allocated <= vertices)) {
	    if ((dcmp_n_sp_allocated * 24) > vertices)
                dcmp_n_vtx_allocated = dcmp_n_sp_allocated * 24;
	    else
                dcmp_n_vtx_allocated = vertices * 24;
            dcmp_cols = (Xgl_color *)realloc((char *)dcmp_cols, (unsigned) dcmp_n_vtx_allocated *
					  sizeof(Xgl_color)); 
            dcmp_pts = (Xgl_pt_f3d *) realloc((char *)dcmp_pts, 
				(unsigned) 		 dcmp_n_vtx_allocated *
						 sizeof(Xgl_pt_f3d));
            dcmp_norms = (Xgl_pt_f3d *) realloc((char *)dcmp_norms,
				(unsigned) 		   dcmp_n_vtx_allocated *
						   sizeof(Xgl_pt_f3d));
        }
    }
    if ( !dcmp_sps || !dcmp_cols || !dcmp_pts || !dcmp_norms)
	return(0);


    if (facet_type == XGL_FACET_NORMAL)
        facet_normal = &facet->normal_facet.normal;
    else if(facet_type == XGL_FACET_COLOR_NORMAL)
        facet_normal = &facet->color_normal_facet.normal;

    out_sp = dcmp_sps;
    pt = dcmp_pts;
    norm = dcmp_norms;
    col = dcmp_cols;

    FIND_PROJECTION_PLAN(facet_normal, project_type);

    /* project each facet to the plan for decompsotion */
    out_nsp = 0;
    out_npt = 0;

    if (!initialized1) {
        initialized1 = TRUE;
        nvtx_list_allocated = 32 * vertices;
        nvtx_list = (int *) malloc((unsigned)(nvtx_list_allocated * sizeof(int)));
        vtx_list = (Path_vert *)malloc((unsigned)(3* nvtx_list_allocated *
					sizeof(Path_vert)));
        out_edge_poly = (Poly_edge *)malloc((unsigned)(3*nvtx_list_allocated*
                                sizeof(Poly_edge)));

    } else {
        if (nvtx_list_allocated <= vertices) {
            nvtx_list_allocated = 32 * vertices;
            nvtx_list = (int *) realloc ((char *)nvtx_list,
				(unsigned) 	 nvtx_list_allocated * sizeof(int));
            vtx_list = (Path_vert *) realloc ((char *)vtx_list,
				(unsigned) 	      3 * nvtx_list_allocated *
					      sizeof(Path_vert));
            out_edge_poly = (Poly_edge *)realloc((char *)out_edge_poly,
                          (unsigned)       3*nvtx_list_allocated*sizeof(Poly_edge));

        }      
    }
    if ( !nvtx_list || !vtx_list || !out_edge_poly)
	return(0);
    /* map into the projection plan */
    DCMPD_PROJECT_TO_PLANE(&project_type, vcf,vnf,in_pl, 
			   num_in_pt_lists, nvtx_list, 
			   vtx_list,color_type);

    /* decompose it !! */
    (void)XgliUtPolygonD3D (num_in_pt_lists, nvtx_list, vtx_list);

    *num_out_pt_lists = out_nsp;

    /* Map decomposed triangles to cache */
    *out_pl = (Xgl_pt_list *) malloc((unsigned)out_nsp * sizeof(Xgl_pt_list));
    if (!*out_pl )
      return(0);
     
    out_pt_list = *out_pl;


    dcmp_sp = dcmp_sps;
    dcmp_pt = dcmp_pts;
    dcmp_col = dcmp_cols;
    dcmp_norm = dcmp_norms;
    
    for (j = 0 ; j < out_nsp ; j++, dcmp_sp++, out_pt_list++) {
	out_pt_list->pt_type = in_pl->pt_type;
	out_pt_list->num_pts = dcmp_sp->num_pts;
	out_pt_list->bbox = NULL;

	/* now we check to see if the current output polygon has the
	 * same orientation as the original polygon.  If it does, then
	 * we can just output the points as they are.  If not, we must
	 * output them in the reverse order.  However, we must output
	 * them in the following order: 0, N-1, N-2, ..., 2, 1.  This
	 * is because the decomp routine can emit tristars. */
	curr_pt = 0;
	if (fn_ok(dcmp_pt, project_type, d_c_normal, geom_normal_type, normal_flip)) {
	    step_pt = 1;
	} else {
	    step_pt = -1;
	}

        switch(out_pt_list->pt_type) {
        case XGL_PT_F3D:
	    out_pt_list->pts.f3d = (Xgl_pt_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_f3d));
	    if (!out_pt_list->pts.f3d)
		return (0);
            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.f3d[curr_pt].x = dcmp_pt->z;
	            out_pt_list->pts.f3d[curr_pt].y = dcmp_pt->x;
	            out_pt_list->pts.f3d[curr_pt].z = dcmp_pt->y;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.f3d[curr_pt].x = dcmp_pt->y;
	            out_pt_list->pts.f3d[curr_pt].y = dcmp_pt->z;
	            out_pt_list->pts.f3d[curr_pt].z = dcmp_pt->x;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.f3d[curr_pt].x = dcmp_pt->x;
	            out_pt_list->pts.f3d[curr_pt].y = dcmp_pt->y;
	            out_pt_list->pts.f3d[curr_pt].z = dcmp_pt->z;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
            }
	    break;
        case XGL_PT_FLAG_F3D:
	    out_pt_list->pts.flag_f3d = (Xgl_pt_flag_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_flag_f3d));
	    if (!out_pt_list->pts.flag_f3d)
		return (0);
            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.flag_f3d[curr_pt].x = dcmp_pt->z;
	            out_pt_list->pts.flag_f3d[curr_pt].y = dcmp_pt->x;
	            out_pt_list->pts.flag_f3d[curr_pt].z = dcmp_pt->y;
	            out_pt_list->pts.flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.flag_f3d[curr_pt].x = dcmp_pt->y;
	            out_pt_list->pts.flag_f3d[curr_pt].y = dcmp_pt->z;
	            out_pt_list->pts.flag_f3d[curr_pt].z = dcmp_pt->x;
	            out_pt_list->pts.flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.flag_f3d[curr_pt].x = dcmp_pt->x;
	            out_pt_list->pts.flag_f3d[curr_pt].y = dcmp_pt->y;
	            out_pt_list->pts.flag_f3d[curr_pt].z = dcmp_pt->z;
	            out_pt_list->pts.flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
            }
	    break;
        case XGL_PT_COLOR_F3D:
	    out_pt_list->pts.color_f3d = (Xgl_pt_color_f3d *)
		malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_f3d));
	    if (!out_pt_list->pts.color_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_f3d[curr_pt].z = dcmp_pt->y;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_f3d[curr_pt].z = dcmp_pt->x;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_f3d[curr_pt].z = dcmp_pt->z;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_COLOR_FLAG_F3D:
	    out_pt_list->pts.color_flag_f3d = (Xgl_pt_color_flag_f3d *)
		malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_flag_f3d));
	    if (!out_pt_list->pts.color_flag_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_flag_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_flag_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_flag_f3d[curr_pt].z = dcmp_pt->y;
	           out_pt_list->pts.color_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_flag_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_flag_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_flag_f3d[curr_pt].z = dcmp_pt->x;
	           out_pt_list->pts.color_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_flag_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_flag_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_flag_f3d[curr_pt].z = dcmp_pt->z;
	           out_pt_list->pts.color_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_NORMAL_F3D:
	    out_pt_list->pts.normal_f3d = 
		(Xgl_pt_normal_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_normal_f3d));
	    if (!out_pt_list->pts.normal_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.normal_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.normal_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.z = dcmp_norm->y;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.normal_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.normal_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.z = dcmp_norm->x;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.normal_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.normal_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.z = dcmp_norm->z;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_NORMAL_FLAG_F3D:
	    out_pt_list->pts.normal_flag_f3d = 
		(Xgl_pt_normal_flag_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_normal_flag_f3d));
	    if (!out_pt_list->pts.normal_flag_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_flag_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.z = dcmp_norm->y;
	           out_pt_list->pts.normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_flag_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.z = dcmp_norm->x;
	           out_pt_list->pts.normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_flag_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.z = dcmp_norm->z;
	           out_pt_list->pts.normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_COLOR_NORMAL_F3D:
	    out_pt_list->pts.color_normal_f3d = 
		(Xgl_pt_color_normal_f3d *) malloc
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_normal_f3d));
	    if (!out_pt_list->pts.color_normal_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.z = dcmp_norm->y;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.z = dcmp_norm->x;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm ++) {
                   out_pt_list->pts.color_normal_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.z = dcmp_norm->z;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	    out_pt_list->pts.color_normal_flag_f3d = 
		(Xgl_pt_color_normal_flag_f3d *) malloc
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_normal_flag_f3d));
	    if (!out_pt_list->pts.color_normal_flag_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.z = dcmp_norm->y;
	           out_pt_list->pts.color_normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.z = dcmp_norm->x;
	           out_pt_list->pts.color_normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm ++) {
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.z = dcmp_norm->z;
	           out_pt_list->pts.color_normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;
        }
    }
    return(1);
}

/*
 * Routine:     XgliUtDecomposeNsiPgon
 *
 * Purpose:     decompose one non-self-intersecting polygon
 *              facet into triangle strips, facet normal is
 *              provided.
 *
 * Input:
 *	        facet_type  - facet type of input pgon 
 *           	facet       - facet info
 *        	num_in_pt_lists	- number of pt lists (ie. bounds) in 
 *				   input pgon
 *        	in_pl       - array of pt lists for input pgon 
 *              num_out_pt_lists - number of pt lists in output pgon
 *   	        out_pl      - pointer to output point list of 
 *                            triangle stars
 *              color_type  - color type (index or rgb)
 *
 * Output:
 *      polygon facet converted into strips of triangle stars
 *      return 1 if successful, 0 if memory allocation fails
 *
 */
int XgliUtDecomposeNsiPgon(Xgl_facet_type	facet_type,
			Xgl_facet*	facet,
			Xgl_usgn32	num_in_pt_lists,
			Xgl_pt_list*	in_pl,
			Xgl_usgn32*	num_out_pt_lists,
			Xgl_pt_list**	out_pl,
			Xgl_color_type	color_type,
			Xgl_pt_f3d*	d_c_normal,
			Xgl_geom_normal	geom_normal_type,
			Xgl_boolean	normal_flip)
{
    register int	i, j, vertices, r_flag ;
    Xgl_pt_f3d   	*dcmp_pt, *dcmp_norm;
    Xgl_color		*dcmp_col;
    Project_type	project_type;
    Xgl_pt_f3d          *facet_normal;
    Xgl_pt_list         *out_pt_list;

    int		curr_pt, step_pt;

    vnf = vcf = 0;
    facet_normal = NULL;
    vertices = 0;
    current_color_type = color_type;
    for (i = 0; i < num_in_pt_lists; i ++) {
	vertices += (int) in_pl[i].num_pts;
    }


    /* assume all points in the point list have the same point type */
    switch(in_pl[0].pt_type) {
    case XGL_PT_COLOR_FLAG_F3D:
    case XGL_PT_COLOR_F3D:
	vcf = 1;
	break;
    case XGL_PT_NORMAL_FLAG_F3D:
	vnf = 1;
	break;
    case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	vcf = vnf = 1;
	break;
    }

    if (!initialized) {
        initialized = TRUE;
        dcmp_n_sp_allocated = (int) (num_in_pt_lists * 10); 
        dcmp_n_vtx_allocated = dcmp_n_sp_allocated * 24;
        dcmp_sps = (Xgl_pt_list *) malloc((unsigned)(dcmp_n_sp_allocated *
					   sizeof(Xgl_pt_list)));
        dcmp_cols = (Xgl_color *)malloc((unsigned)(dcmp_n_vtx_allocated * sizeof(Xgl_color)));
        dcmp_pts = (Xgl_pt_f3d *) malloc((unsigned)(dcmp_n_vtx_allocated *
					    sizeof(Xgl_pt_f3d)));
        dcmp_norms = (Xgl_pt_f3d *) malloc((unsigned)(dcmp_n_vtx_allocated *
					      sizeof(Xgl_pt_f3d)));
    } else {
	r_flag = 0;
        if (dcmp_n_sp_allocated <= num_in_pt_lists) {
            dcmp_n_sp_allocated = (int) (num_in_pt_lists * 10);
            dcmp_sps = 
		(Xgl_pt_list *)realloc((char *)dcmp_sps, (unsigned) dcmp_n_sp_allocated *
					  sizeof(Xgl_pt_list));
	    r_flag = 1;
        }
        if ((r_flag && 
	     (dcmp_n_vtx_allocated <= (dcmp_n_sp_allocated * 24))) ||
            (dcmp_n_vtx_allocated <= vertices)) {
	    if ((dcmp_n_sp_allocated * 24) > vertices)
                dcmp_n_vtx_allocated = dcmp_n_sp_allocated * 24;
	    else
                dcmp_n_vtx_allocated = vertices * 24;
            dcmp_cols = (Xgl_color *)realloc((char *)dcmp_cols, (unsigned) dcmp_n_vtx_allocated *
					  sizeof(Xgl_color)); 
            dcmp_pts = (Xgl_pt_f3d *) realloc((char *)dcmp_pts, 
				(unsigned) 		 dcmp_n_vtx_allocated *
						 sizeof(Xgl_pt_f3d));
            dcmp_norms = (Xgl_pt_f3d *) realloc((char *)dcmp_norms,
				(unsigned) 		   dcmp_n_vtx_allocated *
						   sizeof(Xgl_pt_f3d));
        }
    }
    if ( !dcmp_sps || !dcmp_cols || !dcmp_pts || !dcmp_norms)
	return(0);


    if (facet_type == XGL_FACET_NORMAL)
        facet_normal = &facet->normal_facet.normal;
    else if(facet_type == XGL_FACET_COLOR_NORMAL)
        facet_normal = &facet->color_normal_facet.normal;


    out_sp = dcmp_sps;
    pt = dcmp_pts;
    norm = dcmp_norms;
    col = dcmp_cols;

    FIND_PROJECTION_PLAN(facet_normal, project_type);

    /* project each facet to the plan for decompsotion */
    out_nsp = 0;
    out_npt = 0;

    if (!initialized2) {
        initialized2 = TRUE;
        nvtx_nsi_list_allocated = 32 * vertices;
        nvtx_nsi_list = (int *) malloc((unsigned)(nvtx_nsi_list_allocated * sizeof(int)));
        vtx_list_nsi = (Poly_pt *)malloc((unsigned)(3* nvtx_nsi_list_allocated *
					sizeof(Poly_pt)));
	pt_list_nsi = (Nsi_pt *)malloc((unsigned)(3* nvtx_nsi_list_allocated *
                                        sizeof(Nsi_pt)));
        tr_poly_array = (Poly_pt*)malloc((unsigned)(nvtx_nsi_list_allocated *
                                sizeof(Poly_pt)));
        out_edge_poly = (Poly_edge *)malloc((unsigned)(nvtx_nsi_list_allocated*
                                sizeof(Poly_edge)));

    } else {
        if (nvtx_nsi_list_allocated <= vertices) {
            nvtx_nsi_list_allocated = 32 * vertices;
            nvtx_nsi_list = (int *) realloc ((char *)nvtx_nsi_list,
				(unsigned) 	 nvtx_nsi_list_allocated * sizeof(int));
            vtx_list_nsi = (Poly_pt *) realloc ((char *)vtx_list_nsi,
				(unsigned) 	      3 * nvtx_nsi_list_allocated *
					      sizeof(Poly_pt));
            pt_list_nsi = (Nsi_pt *) realloc ((char *)pt_list_nsi,
                                (unsigned)            3 * nvtx_nsi_list_allocated *
                                              sizeof(Nsi_pt));
            tr_poly_array=(Poly_pt*)realloc((char *)tr_poly_array,
                             (unsigned)    nvtx_nsi_list_allocated*sizeof(Poly_pt));
            out_edge_poly = (Poly_edge *)realloc((char *)out_edge_poly,
                            (unsigned)     nvtx_nsi_list_allocated*sizeof(Poly_edge));

        }      
    }
    if (!nvtx_nsi_list || !vtx_list_nsi || !tr_poly_array
	|| !out_edge_poly)
	return(0);
    /* project each facet to the plan for decompsotion */
    DCMPD_PROJECT_TO_PLANE_NSI(&project_type, vcf,vnf,in_pl,
			   num_in_pt_lists, nvtx_nsi_list, 
			   vtx_list_nsi,color_type);

    /* decompose it !! */
    XgliUtPolygonD3DNsi (num_in_pt_lists, nvtx_nsi_list, vtx_list_nsi);

    *num_out_pt_lists = out_nsp;

    /* Map decomposed triangles to cache */
    *out_pl = (Xgl_pt_list *) malloc((unsigned)out_nsp * sizeof(Xgl_pt_list));
    if (!*out_pl )
      return(0);
     
    out_pt_list = *out_pl;

    dcmp_sp = dcmp_sps;
    dcmp_pt = dcmp_pts;
    dcmp_col = dcmp_cols;
    dcmp_norm = dcmp_norms;
    
    for (j = 0 ; j < out_nsp ; j++, dcmp_sp++, out_pt_list++) {
	out_pt_list->pt_type = in_pl->pt_type;
	out_pt_list->num_pts = dcmp_sp->num_pts;
	out_pt_list->bbox = NULL;

	/* now we check to see if the current output polygon has the
	 * same orientation as the original polygon.  If it does, then
	 * we can just output the points as they are.  If not, we must
	 * output them in the reverse order.  However, we must output
	 * them in the following order: 0, N-1, N-2, ..., 2, 1.  This
	 * is because the decomp routine can emit tristars. */
	curr_pt = 0;
	if (fn_ok(dcmp_pt, project_type, d_c_normal, geom_normal_type, normal_flip)) {
	    step_pt = 1;
	} else {
	    step_pt = -1;
	}

        switch(out_pt_list->pt_type) {
        case XGL_PT_F3D:
	    out_pt_list->pts.f3d = (Xgl_pt_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_f3d));
	    if (!out_pt_list->pts.f3d)
		return(0);
            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.f3d[curr_pt].x = dcmp_pt->z;
	            out_pt_list->pts.f3d[curr_pt].y = dcmp_pt->x;
	            out_pt_list->pts.f3d[curr_pt].z = dcmp_pt->y;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.f3d[curr_pt].x = dcmp_pt->y;
	            out_pt_list->pts.f3d[curr_pt].y = dcmp_pt->z;
	            out_pt_list->pts.f3d[curr_pt].z = dcmp_pt->x;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.f3d[curr_pt].x = dcmp_pt->x;
	            out_pt_list->pts.f3d[curr_pt].y = dcmp_pt->y;
	            out_pt_list->pts.f3d[curr_pt].z = dcmp_pt->z;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
            }
	    break;

        case XGL_PT_FLAG_F3D:
	    out_pt_list->pts.flag_f3d = (Xgl_pt_flag_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_flag_f3d));
	    if (!out_pt_list->pts.flag_f3d)
		return(0);
            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.flag_f3d[curr_pt].x = dcmp_pt->z;
	            out_pt_list->pts.flag_f3d[curr_pt].y = dcmp_pt->x;
	            out_pt_list->pts.flag_f3d[curr_pt].z = dcmp_pt->y;
	            out_pt_list->pts.flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.flag_f3d[curr_pt].x = dcmp_pt->y;
	            out_pt_list->pts.flag_f3d[curr_pt].y = dcmp_pt->z;
	            out_pt_list->pts.flag_f3d[curr_pt].z = dcmp_pt->x;
	            out_pt_list->pts.flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
	    case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++) {
	            out_pt_list->pts.flag_f3d[curr_pt].x = dcmp_pt->x;
	            out_pt_list->pts.flag_f3d[curr_pt].y = dcmp_pt->y;
	            out_pt_list->pts.flag_f3d[curr_pt].z = dcmp_pt->z;
	            out_pt_list->pts.flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		    curr_pt += step_pt;
		    if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		}
	      } break;
            }
	    break;

        case XGL_PT_COLOR_F3D:
	    out_pt_list->pts.color_f3d = (Xgl_pt_color_f3d *)
		malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_f3d));
	    if (!out_pt_list->pts.color_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_f3d[curr_pt].z = dcmp_pt->y;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_f3d[curr_pt].z = dcmp_pt->x;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_f3d[curr_pt].z = dcmp_pt->z;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_COLOR_FLAG_F3D:
	    out_pt_list->pts.color_flag_f3d = (Xgl_pt_color_flag_f3d *)
		malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_flag_f3d));
	    if (!out_pt_list->pts.color_flag_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_flag_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_flag_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_flag_f3d[curr_pt].z = dcmp_pt->y;
	           out_pt_list->pts.color_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_flag_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_flag_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_flag_f3d[curr_pt].z = dcmp_pt->x;
	           out_pt_list->pts.color_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++) {
                   out_pt_list->pts.color_flag_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_flag_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_flag_f3d[curr_pt].z = dcmp_pt->z;
	           out_pt_list->pts.color_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_NORMAL_F3D:
	    out_pt_list->pts.normal_f3d = 
		(Xgl_pt_normal_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_normal_f3d));
	    if (!out_pt_list->pts.normal_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.normal_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.normal_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.z = dcmp_norm->y;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.normal_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.normal_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.z = dcmp_norm->x;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.normal_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.normal_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.normal_f3d[curr_pt].normal.z = dcmp_norm->z;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_NORMAL_FLAG_F3D:
	    out_pt_list->pts.normal_flag_f3d = 
		(Xgl_pt_normal_flag_f3d *) malloc 
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_normal_flag_f3d));
	    if (!out_pt_list->pts.normal_flag_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_flag_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.z = dcmp_norm->y;
	           out_pt_list->pts.normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_flag_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.z = dcmp_norm->x;
	           out_pt_list->pts.normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_norm ++) {
                   out_pt_list->pts.normal_flag_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.normal_flag_f3d[curr_pt].normal.z = dcmp_norm->z;
	           out_pt_list->pts.normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_COLOR_NORMAL_F3D:
	    out_pt_list->pts.color_normal_f3d = 
		(Xgl_pt_color_normal_f3d *) malloc
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_normal_f3d));
	    if (!out_pt_list->pts.color_normal_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.z = dcmp_norm->y;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.z = dcmp_norm->x;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm ++) {
                   out_pt_list->pts.color_normal_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.color_normal_f3d[curr_pt].normal.z = dcmp_norm->z;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;

        case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	    out_pt_list->pts.color_normal_flag_f3d = 
		(Xgl_pt_color_normal_flag_f3d *) malloc
		((unsigned)out_pt_list->num_pts * sizeof(Xgl_pt_color_normal_flag_f3d));
	    if (!out_pt_list->pts.color_normal_flag_f3d)
		return(0);

            switch(project_type) {
	    case YZ_PROJECT : {
	        for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].x = dcmp_pt->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].y = dcmp_pt->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].z = dcmp_pt->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.x = dcmp_norm->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.y = dcmp_norm->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.z = dcmp_norm->y;
	           out_pt_list->pts.color_normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
	      case ZX_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm++) {
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].x = dcmp_pt->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].y = dcmp_pt->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].z = dcmp_pt->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.x = dcmp_norm->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.y = dcmp_norm->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.z = dcmp_norm->x;
	           out_pt_list->pts.color_normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;

	      case XY_PROJECT : {
		for (i = 0; i < out_pt_list->num_pts; i++, dcmp_pt++,dcmp_col ++, dcmp_norm ++) {
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].x = dcmp_pt->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].y = dcmp_pt->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].z = dcmp_pt->z;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.x = dcmp_norm->x;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.y = dcmp_norm->y;
                   out_pt_list->pts.color_normal_flag_f3d[curr_pt].normal.z = dcmp_norm->z;
	           out_pt_list->pts.color_normal_flag_f3d[curr_pt].flag = XGL_TSTAR_FLAGS;
                   if (current_color_type == XGL_COLOR_RGB) {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.r =
                          dcmp_col->rgb.r;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.g =
                          dcmp_col->rgb.g;
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.rgb.b =
                          dcmp_col->rgb.b;
		   } else {
                       out_pt_list->pts.color_normal_flag_f3d[curr_pt].color.index =
                          dcmp_col->index;
                   }
		   curr_pt += step_pt;
		   if (curr_pt<0) curr_pt+= (int) out_pt_list->num_pts;
		} 
	      } break;
            }
	    break;
        }
    }
    return(1);
}

