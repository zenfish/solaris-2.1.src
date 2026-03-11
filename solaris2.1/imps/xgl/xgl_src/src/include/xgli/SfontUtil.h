/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SFONTUTIL_H
#define _XGLI_SFONTUTIL_H

#pragma ident	"@(#)SfontUtil.h	1.8	92/10/23 SMI"	/* SOURCE	*/




// 
//     Utilities: Polyline Manager used by Stroke Font routines
//
//
//


#include "xgli/Sfont.h"
#include "Context2d.h" 
#include "Context3d.h" 

// maximum string length for a filename
#define XGL_MAXPATH	1023  


//*************************************************
//
//   Stroke Font Utility Functions (prototypes)
//
//**************************************************



// read in the font definition from a file 
Xgl_sgn32 get_stroke(Xgl_spath  *, FILE *);



Xgl_sfont_data * xgli_wfont_load(char *);



/*
 *      xgli_wfont_unload(font_handle) frees up everything allocated by the
 *      font loader.
 */
void xgli_wfont_unload(Xgl_sfont_data *);




void
xgli_compute_size_of_text_str(Xgl_sgn32,
			      Xgl_stext_path_20* ,
			      Xgl_sgn32*,
			      Xgl_sgn32*);



void
sfontutil_move_points_f3d(Xgl_sgn32, 
		Xgl_pt_f2d     *, 
		Xgl_pt_f2d     *, 
		Xgl_Att_stext  *, 
		Xgl_pt_f3d     *);


void
sfontutil_transform_points_f3d(Xgl_sgn32, Xgl_matrix_f3d, Xgl_pt_f3d *);



// static
Xgl_usgn32
sfont_paths_to_mpline_3d(Xgl_stext_path_20	*,	
			 Xgl_sgn32	 ,		
			 Xgl_Att_stext	*,
			 Xgl_matrix_f3d	 ,
			 Xgli_plm);






static void
sfont_move_points_f2d(Xgl_sgn32	 ,
		Xgl_pt_f2d	*,
		Xgl_pt_f2d	*,
		Xgl_Att_stext	*,
		Xgl_pt_f2d	*);




static void
sfont_transform_points_f2d(Xgl_sgn32, Xgl_matrix_f3d, Xgl_pt_f2d *);




 Xgl_usgn32
sfont_paths_to_mpline_2d(
Xgl_stext_path_20	*,	
Xgl_sgn32	 ,		
Xgl_Att_stext	*,
Xgl_matrix_f3d	 ,
Xgli_plm	 );



// this actually does the draw (it calls multipolyline)
void
xgli_do_2d_stroke_text(XglContext2d* ,
		       void* , 
		       Xgl_pt_f2d* , 
		       Xgli_plm, 
		       Xgl_boolean);





// xgli_ctx_2d_stroke_text    Render or show a 2D stroke text string.
void
xgli_ctx_2d_stroke_text(XglContext2d *, void *, Xgl_pt_f2d *);




//void
//xgli_do_3d_stroke_text(XglContext3d *, 
//		       void *, 
//		       Xgl_pt_f3d *, 
//		       Xgl_pt_f3d *, 
//		       Xgli_plm, 
//		       Xgl_boolean);




//void
//xgli_ctx_3d_stroke_text(XglContext3d *, void *, Xgl_pt_f3d *, Xgl_pt_f3d *);






static void
tx_font_data_use(Sfont_inst *, Xgl_Meta_font *);






static Xgl_sgn32
box_path_up(char		*,
	    Xgl_Att_stext		*,
	    Xgl_Meta_font		*,
	    Xgl_bounds_f2d	*,
	    Xgl_pt_f2d		*,
	    Xgl_pt_f2d		*);




static Xgl_sgn32
box_path_down(char *, 
	      Xgl_Att_stext *, 
	      Xgl_Meta_font *, 
	      Xgl_bounds_f2d *, 
	      Xgl_pt_f2d *);



static Xgl_sgn32
box_path_left(char		*,
	      Xgl_Att_stext	*,
	      Xgl_Meta_font	*,
	      Xgl_bounds_f2d	*,
	      Xgl_pt_f2d	*,
	      Xgl_pt_f2d	*);




static Xgl_sgn32
box_path_right(char		*,
	       Xgl_Att_stext	*,
	       Xgl_Meta_font	*,
	       Xgl_bounds_f2d	*,
	       Xgl_pt_f2d	*,
	       Xgl_pt_f2d	*);




static Xgl_sgn32
multi_box_path_up(char		*,
		  Xgl_Att_stext		*,
		  Xgl_Meta_font		*,
		  Xgl_bounds_f2d	*,
		  Xgl_pt_f2d		*,
		  Xgl_pt_f2d		*);



static Xgl_sgn32
multi_box_path_down(char		*,
		    Xgl_Att_stext	*,
		    Xgl_Meta_font	*,
		    Xgl_bounds_f2d	*,
		    Xgl_pt_f2d	*,
		    Xgl_pt_f2d	*);



static Xgl_sgn32
multi_box_path_left(char		*,
		    Xgl_Att_stext	*,
		    Xgl_Meta_font	*,
		    Xgl_bounds_f2d	*,
		    Xgl_pt_f2d	*,
		    Xgl_pt_f2d	*);



static Xgl_sgn32
multi_box_path_right(char		*,
		     Xgl_Att_stext	*,
		     Xgl_Meta_font	*,
		     Xgl_bounds_f2d	*,
		     Xgl_pt_f2d		*,
		     Xgl_pt_f2d		*);




static Xgl_sgn32
xgl_tx_extent(char		*,
	      Xgl_Att_stext	*,
	      Xgl_bounds_f2d	*,
	      Xgl_pt_f2d	*,
	      Xgl_pt_f2d	*);




static Xgl_sgn32
xgl_tx_multi_extent(char	    *,
		    Xgl_Att_stext   *,
		    Xgl_bounds_f2d  *,
		    Xgl_pt_f2d	    *,
		    Xgl_pt_f2d	    *);


void
xgli_ctx_2d_stroke_text_extent(XglContext *, 
			       void		*,
			       Xgl_bounds_f2d 	*,
			       Xgl_pt_f2d	*);



void
xgli_ctx_3d_stroke_text_extent(XglContext	*,
			       void		*,
			       Xgl_bounds_f2d 	*,
			       Xgl_pt_f2d	*);




char * 
xgli_path(char *);




static Xgl_sgn32
path_up(char		*,
	Xgl_Att_stext	*,
	Xgl_Meta_font	*,
	Xgl_Text_path	*,
	Xgl_pt_f2d	*,
	Xgl_pt_f2d	*);



static Xgl_sgn32
path_down(char		*,
	  Xgl_Att_stext	*,
	  Xgl_Meta_font	*,
	  Xgl_Text_path	*,
	  Xgl_pt_f2d	*,
	  Xgl_pt_f2d	*);



static Xgl_sgn32
path_left(char		*,
	  Xgl_Att_stext	*,
	  Xgl_Meta_font	*,
	  Xgl_Text_path	*,
	  Xgl_pt_f2d	*,
	  Xgl_pt_f2d	*);



static Xgl_sgn32
path_right(char		*,
	   Xgl_Att_stext	*,
	   Xgl_Meta_font	*,
	   Xgl_Text_path	*,
	   Xgl_pt_f2d		*,
	   Xgl_pt_f2d		*);



static Xgl_sgn32
multi_path_up(char		*,
	      Xgl_Att_stext	*,
	      Xgl_Meta_font	*,
	      Xgl_Text_path	*,
	      Xgl_pt_f2d	*,
	      Xgl_bounds_f2d	*,
	      Xgl_pt_f2d	*);

static Xgl_sgn32
multi_path_down(char		*,
		Xgl_Att_stext	*,
		Xgl_Meta_font	*,
		Xgl_Text_path	*,
		Xgl_pt_f2d	*,
		Xgl_bounds_f2d	*,
		Xgl_pt_f2d	*);



static Xgl_sgn32
multi_path_left(char		*,
		Xgl_Att_stext	*,
		Xgl_Meta_font	*,
		Xgl_Text_path	*,
		Xgl_pt_f2d	*,
		Xgl_bounds_f2d	*,
		Xgl_pt_f2d	*);


static Xgl_sgn32
multi_path_right(char		*,
		 Xgl_Att_stext	*,
		 Xgl_Meta_font	*,
		 Xgl_Text_path	*,
		 Xgl_pt_f2d	*,
		 Xgl_bounds_f2d	*,
		 Xgl_pt_f2d	*);



static void
text_xform(Xgl_pt_f3d		*,
	   Xgl_Att_stext	*,
	   Xgl_pt_f2d		*,
	   Xgl_matrix_f3d	);


static void
text3_xform(Xgl_pt_f3d		*,
	    Xgl_pt_f3d		*,
	    Xgl_pt_f3d		*,
	    Xgl_Att_stext	*,
	    Xgl_pt_f2d		*,
	    Xgl_matrix_f3d);





Xgl_sgn32
xgl_tx_obj_to_path(Xgl_stextobj	 *, 
		   Xgl_stexttype  , 
		   Xgl_Att_stext *, 
		   Xgl_pt_f2d	 *);


Xgl_sgn32
xgl_tx_obj_to_multi_path(Xgl_stextobj	*,
			 Xgl_stext_path_20	*,
			 Xgl_stexttype	,
			 Xgl_Att_stext	*,
			 Xgl_bounds_f2d	*,
			 Xgl_pt_f2d	*);












Xgl_sgn32 xgli_check_font(XglSfont *, Xgl_Att_stext *);




Xgl_sgn32
xgli_check_charsets(XglSfont *, 
		    XglSfont *, 
		    XglSfont *, 
		    XglSfont *, 
		    Xgl_Att_stext *);
 
int
xgli_stroketext_to_mpline3d(XglContext3d* , 
			   void      * ,
			   Xgl_pt_f3d* ,
			   Xgl_pt_f3d* , 
			   Xgli_plm    );


Xgl_usgn32
xgli_stroketext_to_mpline2d(XglContext2d * , 
			    void         * , 
			    Xgl_pt_f2d   * ,
			    Xgl_pt_f3d   * ,
			    Xgli_plm     );


extern void delete_sfont_data(Xgl_sfont_data *);

#endif  /* _XGLI_SFONTUTIL_H */
