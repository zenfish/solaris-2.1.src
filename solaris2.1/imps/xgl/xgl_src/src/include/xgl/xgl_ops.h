/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGL_XGL_OPS_H
#define _XGL_XGL_OPS_H

#pragma ident	"@(#)xgl_ops.h	1.30	92/10/23 SMI"
/* From XGL 2.0, xgl_ops.h 1.32	*/


/* list all the xgl operators
 *
 * ATTENTION:  The order of this list must match "xglOpNames" in 
 *             the file di/Error.cc.
 */
typedef enum {
    XGL_OP_XGL_OPEN, 
    XGL_OP_XGL_CLOSE, 
    XGL_OP_XGL_OBJECT_CREATE, 
    XGL_OP_XGL_OBJECT_DESTROY, 
    XGL_OP_XGL_OBJECT_SET,
    XGL_OP_XGL_OBJECT_GET, 
    XGL_OP_XGL_CONTEXT_POST, 
    XGL_OP_XGL_CONTEXT_PUSH, 
    XGL_OP_XGL_CONTEXT_POP, 
    XGL_OP_XGL_CONTEXT_NEW_FRAME, 
    XGL_OP_XGL_CONTEXT_GET_PIXEL, 
    XGL_OP_XGL_CONTEXT_SET_PIXEL, 
    XGL_OP_XGL_CONTEXT_SET_MULTI_PIXEL, 
    XGL_OP_XGL_CONTEXT_SET_PIXEL_ROW, 
    XGL_OP_XGL_CONTEXT_COPY_RASTER, 
    XGL_OP_XGL_CONTEXT_COPY_BUFFER, 
    XGL_OP_XGL_CONTEXT_ACCUMULATE, 
    XGL_OP_XGL_CONTEXT_CLEAR_ACCUMULATION,
    XGL_OP_XGL_CONTEXT_DISPLAY_GCACHE, 
    XGL_OP_XGL_CONTEXT_UPDATE_MODEL_TRANS, 
    XGL_OP_XGL_CONTEXT_CHECK_BBOX,
    XGL_OP_XGL_CONTEXT_FLUSH,
    XGL_OP_XGL_COLOR_MAP_COPY, 
    XGL_OP_XGL_COLOR_MAP_READ, 
    XGL_OP_XGL_COLOR_MAP_WRITE, 
    XGL_OP_XGL_LIGHT_COPY, 
    XGL_OP_XGL_MIPMAP_TEXTURE_BUILD,
    XGL_OP_XGL_TRANSFORM_MULTIPLY, 
    XGL_OP_XGL_TRANSFORM_TRANSLATE, 
    XGL_OP_XGL_TRANSFORM_SCALE, 
    XGL_OP_XGL_TRANSFORM_ROTATE, 
    XGL_OP_XGL_TRANSFORM_IDENTITY, 
    XGL_OP_XGL_TRANSFORM_COPY, 
    XGL_OP_XGL_TRANSFORM_INVERT, 
    XGL_OP_XGL_TRANSFORM_TRANSPOSE, 
    XGL_OP_XGL_TRANSFORM_POINT, 
    XGL_OP_XGL_TRANSFORM_POINT_LIST, 
    XGL_OP_XGL_TRANSFORM_WRITE, 
    XGL_OP_XGL_TRANSFORM_WRITE_SPECIFIC, 
    XGL_OP_XGL_TRANSFORM_READ, 
    XGL_OP_XGL_WINDOW_RASTER_RESIZE,
    XGL_OP_XGL_PICK_GET_IDENTIFIERS, 
    XGL_OP_XGL_PICK_CLEAR, 
    XGL_OP_XGL_MULTIMARKER, 
    XGL_OP_XGL_MULTIPOLYLINE, 
    XGL_OP_XGL_NU_BSPLINE_CURVE, 
    XGL_OP_XGL_NURBS_CURVE, 
    XGL_OP_XGL_MULTIRECTANGLE, 
    XGL_OP_XGL_MULTIARC, 
    XGL_OP_XGL_MULTICIRCLE, 
    XGL_OP_XGL_POLYGON, 
    XGL_OP_XGL_MULTI_SIMPLE_POLYGON, 
    XGL_OP_XGL_TRIANGLE_STRIP, 
    XGL_OP_XGL_TRIANGLE_LIST, 
    XGL_OP_XGL_QUADRILATERAL_MESH, 
    XGL_OP_XGL_NURBS_SURFACE, 
    XGL_OP_XGL_MULTI_ELLIPTICAL_ARC,
    XGL_OP_XGL_STROKE_TEXT, 
    XGL_OP_XGL_STROKE_TEXT_EXTENT,
    XGL_OP_XGL_IMAGE,
    XGL_OP_XGL_ANNOTATION_TEXT,
    XGL_OP_XGL_INQUIRE,
    XGL_OP_XGL_INQUIRE_PROPERTY,
    XGL_OP_XGL_GCACHE_MULTIMARKER, 
    XGL_OP_XGL_GCACHE_MULTIPOLYLINE, 
    XGL_OP_XGL_GCACHE_NU_BSPLINE_CURVE, 
    XGL_OP_XGL_GCACHE_NURBS_CURVE, 
    XGL_OP_XGL_GCACHE_MULTIRECTANGLE, 
    XGL_OP_XGL_GCACHE_MULTIARC, 
    XGL_OP_XGL_GCACHE_MULTICIRCLE, 
    XGL_OP_XGL_GCACHE_POLYGON, 
    XGL_OP_XGL_GCACHE_MULTI_SIMPLE_POLYGON, 
    XGL_OP_XGL_GCACHE_TRIANGLE_STRIP, 
    XGL_OP_XGL_GCACHE_TRIANGLE_LIST, 
    XGL_OP_XGL_GCACHE_QUADRILATERAL_MESH, 
    XGL_OP_XGL_GCACHE_NURBS_SURFACE, 
    XGL_OP_XGL_GCACHE_MULTI_ELLIPTICAL_ARC,
    XGL_OP_XGL_GCACHE_STROKE_TEXT, 
    XGL_OP_XGL_GCACHE_STROKE_TEXT_EXTENT,
    XGL_OP_XGL_GCACHE_IMAGE,
    XGL_OP_XGL_GCACHE_ANNOTATION_TEXT,
    XGL_OP_LAST
} Xgl_operator;

/*
 * TODO: put equivalent of this in system state.
 */
/*extern	Xgl_operator xgli_cur_op;*/



/*
 * All API functions
 */

#ifdef __STDC__
    /* Object management functions */
    Xgl_inquire*    xgl_inquire        (Xgl_sys_state sys_state, Xgl_obj_desc*);
    Xgl_sys_state   xgl_open           (Xgl_attribute, ...);
    void            xgl_close          (Xgl_sys_state);
    Xgl_object      xgl_object_create  (Xgl_sys_state, Xgl_obj_type, 
				        Xgl_obj_desc*, ...);
    void            xgl_object_set     (Xgl_object, ...);
    void            xgl_object_get     (Xgl_object, Xgl_attribute, void*);
    void            xgl_object_destroy (Xgl_object);

    /* Context operators */
    void   xgl_context_new_frame (Xgl_ctx);
    void   xgl_context_post (Xgl_ctx, Xgl_boolean);
    void   xgl_context_copy_raster (Xgl_ctx, Xgl_bounds_i2d*,
				    Xgl_pt_i2d*, Xgl_ras);
    void   xgl_context_copy_buffer (Xgl_ctx, Xgl_bounds_i2d*, Xgl_pt_i2d*,
                                    Xgl_ras);
    void   xgl_context_accumulate (Xgl_ctx, Xgl_bounds_i2d*, Xgl_pt_i2d*, 
				   float, float, Xgl_buffer_sel);
    void   xgl_context_clear_accumulation(Xgl_ctx, Xgl_color*);
    Xgl_cache_display xgl_context_display_gcache (Xgl_ctx, Xgl_gcache,
						  Xgl_boolean, Xgl_boolean);
    Xgl_boolean xgl_context_get_pixel (Xgl_ctx, Xgl_pt_i2d*, Xgl_color*);
    void   xgl_context_pop (Xgl_ctx);
    void   xgl_context_push (Xgl_ctx, Xgl_attribute attr_list[]);
    void   xgl_context_set_multi_pixel (Xgl_ctx, Xgl_usgn32, Xgl_pt_i2d*,
                                        Xgl_color*);
    void   xgl_context_set_pixel (Xgl_ctx, Xgl_pt_i2d*, Xgl_color*);
    void   xgl_context_set_pixel_row (Xgl_ctx, Xgl_usgn32, Xgl_usgn32,
                                      Xgl_usgn32, Xgl_color*);
    void   xgl_context_update_model_trans (Xgl_ctx, Xgl_model_trans_request);
    void   xgl_context_check_bbox (Xgl_ctx, Xgl_primitive_type, 
                     		   Xgl_bbox*, Xgl_geom_status*);
    void   xgl_context_flush (Xgl_ctx, Xgl_flush_action);
    void   xgl_pick_clear (Xgl_ctx);
    void   xgl_pick_get_identifiers (Xgl_ctx, Xgl_usgn32*, Xgl_pick_info[]);

    /* Window raster operators */
    void   xgl_window_raster_resize (Xgl_win_ras ras);

    /* Transform operators */
    void   xgl_transform_copy (Xgl_trans dest_trans, Xgl_trans src_trans);
    void   xgl_transform_identity (Xgl_trans trans);
    Xgl_trans xgl_transform_invert (Xgl_trans dest_trans, Xgl_trans src_trans);
    void   xgl_transform_multiply (Xgl_trans dest_trans,
                                   Xgl_trans left_trans,Xgl_trans right_trans);
    void   xgl_transform_point (Xgl_trans trans, Xgl_pt* point);
    void   xgl_transform_point_list (Xgl_trans trans,
                                     Xgl_pt_list* src_pt_list, void* dest_pts);
    void   xgl_transform_read (Xgl_trans src_trans, void* matrix);
    void   xgl_transform_rotate (Xgl_trans trans, double angle,
                                 Xgl_axis axis, Xgl_trans_update update);
    void   xgl_transform_scale (Xgl_trans trans, Xgl_pt* scale_factors,
                                Xgl_trans_update update);
    void   xgl_transform_translate (Xgl_trans trans, Xgl_pt* offset,
                                    Xgl_trans_update update);
    void   xgl_transform_transpose (Xgl_trans dest_trans, Xgl_trans src_trans);
    void   xgl_transform_write (Xgl_trans dest_trans, void* matrix);
    void   xgl_transform_write_specific (Xgl_trans dest_trans, void* matrix,
					 Xgl_trans_member memberships);

    /* Light operators */
    void   xgl_light_copy (Xgl_light dest_light, Xgl_light src_light);

    /* Gcache operators */
    void   xgl_gcache_multi_elliptical_arc (Xgl_gcache, Xgl_ctx,
                                            Xgl_ell_list*);
    void   xgl_gcache_multi_simple_polygon (Xgl_gcache, Xgl_ctx, 
                                            Xgl_facet_flags, Xgl_facet_list*,
                                            Xgl_bbox*, Xgl_usgn32,   
                                            Xgl_pt_list []);
    void   xgl_gcache_multimarker (Xgl_gcache, Xgl_ctx, Xgl_pt_list*);
    void   xgl_gcache_multipolyline (Xgl_gcache, Xgl_ctx, Xgl_bbox*,
                                     Xgl_usgn32, Xgl_pt_list []);
    void   xgl_gcache_nu_bspline_curve (Xgl_gcache, Xgl_ctx, 
					Xgl_nu_bspline_curve*);
    void   xgl_gcache_nurbs_curve (Xgl_gcache, Xgl_ctx ctx, Xgl_nurbs_curve*,
                            	   Xgl_bounds_f1d*, Xgl_curve_color_spline*);
    void   xgl_gcache_nurbs_surface (Xgl_gcache, Xgl_ctx, Xgl_nurbs_surf*,
                              	     Xgl_trim_loop_list*,
                              	     Xgl_nurbs_surf_simple_geom*,
                              	     Xgl_surf_color_spline*,
                              	     Xgl_surf_data_spline_list*);
    void   xgl_gcache_polygon (Xgl_gcache, Xgl_ctx, Xgl_facet_type,
                               Xgl_facet*, Xgl_bbox*, Xgl_usgn32, 
                               Xgl_pt_list []);
    void   xgl_gcache_stroke_text (Xgl_gcache, Xgl_ctx, void*,
                                   void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
                                   void* /* Xgl_pt_f3d[] */ );
    void   xgl_gcache_triangle_strip (Xgl_gcache, Xgl_ctx, Xgl_facet_list*,
                                      Xgl_pt_list*);
    void   xgl_gcache_annotation_text (Xgl_gcache, Xgl_ctx, void*, 
				       void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
				       void* /* Xgl_pt_f2d or Xgl_pt_f3d */);

    void   xgl_gcache_multiarc (Xgl_gcache, Xgl_ctx ctx, 
				Xgl_arc_list* al);

    void   xgl_gcache_multicircle (Xgl_gcache, Xgl_ctx, Xgl_circle_list*);

    void   xgl_gcache_multirectangle (Xgl_gcache, Xgl_ctx,
				      Xgl_rect_list*);

    void   xgl_gcache_quadrilateral_mesh (Xgl_gcache, Xgl_ctx, 
					  Xgl_usgn32, Xgl_usgn32,
					  Xgl_facet_list*, Xgl_pt_list*);

    void   xgl_gcache_triangle_list (Xgl_gcache, Xgl_ctx, 
				     Xgl_facet_list*, Xgl_pt_list*,
				     Xgl_tlist_flags);

    void   xgl_gcache_image (Xgl_gcache, Xgl_ctx, 
			     void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
			     Xgl_bounds_i2d*, Xgl_ras);


    /* Texture operators */
    void   xgl_mipmap_texture_build(Xgl_mipmap_texture, Xgl_mem_ras, 
		                    Xgl_texture_boundary, 
				    Xgl_texture_boundary);

    /* Primitives */
    void   xgl_multipolyline (Xgl_ctx, Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
    void   xgl_stroke_text (Xgl_ctx, void*,
                            void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
                            void* /* Xgl_pt_f3d[] */ );
    void   xgl_polygon (Xgl_ctx, Xgl_facet_type, Xgl_facet*,
                        Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
    void   xgl_multi_simple_polygon (Xgl_ctx, Xgl_facet_flags, Xgl_facet_list*,
                                    Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
    void   xgl_multimarker (Xgl_ctx, Xgl_pt_list*);
    void   xgl_triangle_strip (Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*);
    void   xgl_triangle_list (Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*,
			      Xgl_tlist_flags);
    void   xgl_quadrilateral_mesh (Xgl_ctx, Xgl_usgn32, Xgl_usgn32,
                                   Xgl_facet_list*, Xgl_pt_list*);
    void   xgl_multirectangle (Xgl_ctx, Xgl_rect_list*);
    void   xgl_multicircle (Xgl_ctx, Xgl_circle_list*);
    void   xgl_annotation_text (Xgl_ctx, void*, 
                                void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
                                void* /* Xgl_pt_f2d or Xgl_pt_f3d */);
    void   xgl_image (Xgl_ctx, void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
                      Xgl_bounds_i2d*, Xgl_ras);
    void   xgl_multi_elliptical_arc (Xgl_ctx, Xgl_ell_list*);
    void   xgl_multiarc (Xgl_ctx ctx, Xgl_arc_list*);
    void   xgl_nu_bspline_curve (Xgl_ctx ctx, Xgl_nu_bspline_curve* curve);
    void   xgl_stroke_text_extent (Xgl_ctx, void*, Xgl_bounds_f2d*,
				   Xgl_pt_f2d*);
    void   xgl_nurbs_curve (Xgl_ctx ctx, Xgl_nurbs_curve* curve,
                            Xgl_bounds_f1d* range,
                            Xgl_curve_color_spline* color_spline);
    void   xgl_nurbs_surface (Xgl_ctx ctx, Xgl_nurbs_surf* surface,
			      Xgl_trim_loop_list* trimming, 
			      Xgl_nurbs_surf_simple_geom* hints,
			      Xgl_surf_color_spline* color_splines,
			      Xgl_surf_data_spline_list* data_splines);

#else
    /* Object management functions */
    Xgl_inquire*   xgl_inquire();
    Xgl_sys_state  xgl_open();
    void           xgl_close();
    Xgl_object     xgl_object_create();
    void	   xgl_object_set();
    void           xgl_object_get();
    void	   xgl_object_destroy();

    /* Context operators */
    void	   xgl_context_new_frame();
    void	   xgl_context_post();
    void	   xgl_context_copy_raster();
    void	   xgl_context_copy_buffer();
    void	   xgl_context_accumulate ();
    void   	   xgl_context_clear_accumulation();
    Xgl_cache_display	xgl_context_display_gcache();
    Xgl_boolean	   xgl_context_get_pixel();
    void	   xgl_context_pop();
    void	   xgl_context_push();
    void	   xgl_context_set_multi_pixel();
    void	   xgl_context_set_pixel();
    void	   xgl_context_set_pixel_row();
    void	   xgl_context_update_model_trans();
    void	   xgl_context_check_bbox();
    void	   xgl_context_flush ();
    void	   xgl_pick_clear();
    void	   xgl_pick_get_identifiers();

    /* Window raster operators */
    void	   xgl_window_raster_resize();

    /* Transform operators */
    void	   xgl_transform_copy();
    void	   xgl_transform_identity();
    Xgl_trans	   xgl_transform_invert();
    void	   xgl_transform_multiply();
    void	   xgl_transform_point_list();
    void	   xgl_transform_read();
    void	   xgl_transform_rotate();
    void	   xgl_transform_scale();
    void	   xgl_transform_translate();
    void	   xgl_transform_transpose();
    void	   xgl_transform_write();
    void	   xgl_transform_write_specific();

    /* Light operators */
    void	   xgl_light_copy();

    /* Gcache operators */
    void	   xgl_gcache_multi_elliptical_arc();
    void	   xgl_gcache_multi_simple_polygon();
    void	   xgl_gcache_multimarker();
    void	   xgl_gcache_multipolyline();
    void	   xgl_gcache_nu_bspline_curve();
    void	   xgl_gcache_polygon();
    void	   xgl_gcache_stroke_text();
    void	   xgl_gcache_triangle_strip();
    void	   xgl_gcache_nurbs_curve();
    void	   xgl_gcache_nurbs_surface();
    void	   xgl_gcache_annotation_text();
    void	   xgl_gcache_multiarc();
    void	   xgl_gcache_multicircle();
    void	   xgl_gcache_multirectangle();
    void	   xgl_gcache_quadrilateral_mesh();
    void	   xgl_gcache_triangle_list();
    void	   xgl_gcache_image();


    /* Texture operators */
    void	   xgl_mipmap_texture_build();

    /* Primitives */
    void	   xgl_multipolyline();
    void	   xgl_stroke_text();
    void	   xgl_polygon();
    void           xgl_multi_simple_polygon();
    void	   xgl_triangle_strip();
    void	   xgl_triangle_list();
    void	   xgl_quadrilateral_mesh();
    void           xgl_multimarker();
    void	   xgl_multirectangle();
    void	   xgl_multicircle();
    void	   xgl_annotation_text();
    void	   xgl_image();
    void	   xgl_multi_elliptical_arc ();
    void	   xgl_multiarc();
    void	   xgl_nu_bspline_curve();
    void	   xgl_stroke_text_extent();
    void	   xgl_nurbs_curve();
    void	   xgl_nurbs_surface();

#endif

#endif /* _XGL_XGL_OPS_H */
