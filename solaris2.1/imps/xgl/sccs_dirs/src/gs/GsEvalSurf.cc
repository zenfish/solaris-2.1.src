/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalSurf.cc	1.16	92/10/23 SMI"	/* SOURCE	*/

//
// Filename:    GsEvalSurf.cc
//
// Purpose:     This is a C++ source file that contains routines used
//              to update and cache front and back surface attributes.
//

#include "xgli/UpdateTable.h"
#include "xgli/Context3d.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"

//
// XglDpCtxGs::updateSurfGeneralAttrs
//
// This function examines the 2d general surface attributes.  If any
// have changed it sets the corresponding value in the cache.
//
// Input:
//      chg_bits - the update table change bits for general surface attributes.
//

//
// TODO: remove this function since it does nothing.
// It will effect many 2D & 3D pgon and multi_pgon primatives.
//
void XglDpCtxGs::updateSurfGeneralAttrs(
    Xgl_usgn32,		// chg_bits,	// Attributes which have changed
    XglUpdateTable&     udTable)        // Passed to handle both 2D and 3D case
{
    TRACE("XglDpCtxGs::updateSurfGeneralAttrs()");

    udTable.clearSurfGeneralGroup(XGLI_GS_SURF_GEN_CONCERN_ATTRS);
}

//
// XglDpCtx3dGs::updateSurfGeneralAttrs3d
//
// This function examines the 3d general surface attributes.  If any
// have changed it sets the corresponding value in the cache.
//
// Input:
//      chg_bits - the update table change bits for front surface attributes.
//

void XglDpCtx3dGs::updateSurfGeneralAttrs3d(Xgl_usgn32 chg_bits)
{
    if (chg_bits & XGLI_GS_SURF_GEN_CONCERN_ATTRS)
        updateSurfGeneralAttrs(chg_bits, udTable);

    TRACE("XglDpCtx3dGs::updateSurfGeneralAttrs3d()");

    Xgl_usgn32 light_bits = XGLI_3D_LIGHT_NUM_MASK     |
                            XGLI_3D_LIGHTS_MASK        |
                            XGLI_3D_LIGHT_SWITCHES_MASK;

    if (chg_bits & light_bits)
	updateLightAttrs3d();

    udTable.clearSurfGeneralGroup(XGLI_GS_SURF_GEN_CONCERN_ATTRS_3D);
}

//
// XglDpCtxGs::updateSurfFaceAttrs
//
//	This function is called whenever the update table indicates that
//	an attribute in the surf attribute group has changed.
//
//

void
XglDpCtxGs::updateSurfFaceAttrs(
    Xgl_usgn32		 chg_bits,	// Attributes which have changed
    XglUpdateTable&      udTable,       // Passed to handle both 2D and 3D case
    const Xgli_surf_face_attr* surf)
{
    TRACE("XglDpCtxGs::updateSurfFaceAttrs()");

    if (chg_bits & XGLI_SURF_COLOR_MASK) {
	//
        // Set cache to indicate that no line color is loaded
        // so next time context color is requested, it is retreived from
        // the context. Setting ..._COLOR_UNDEFINED here will set the
        // color in the primative. We could have set the color here,
        // but we will deferr until in primative. This way, color is
        // set in one place.
	//
        XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_UNDEFINED);
    }


    if (chg_bits & XGLI_SURF_FILL_STYLE_MASK) {
	Xgl_surf_fill_style fs = surf->fill_style;

	//
	// Only accelerate solid and hollow surfaces.
	//
	if ((fs == XGL_SURF_FILL_SOLID) ) // TODO || (fs == XGL_SURF_FILL_HOLLOW))
	    cache->no_accel_surf &= ~GS_ACCEL_SURF_FILL_STYLE;
	else
	    cache->no_accel_surf |= GS_ACCEL_SURF_FILL_STYLE;

	TRACE("\t\t- fill style changed.");
    }

    udTable.clearSurfFrontGroup(XGLI_GS_SURF_FACE_CONCERN_ATTRS);
}


//
// Determine where to get the color looking at type illumination.
//
Xgl_usgn32
xgli_gs_determine_color(
    Xgl_surf_illumination illum,
    Xgl_pt_type           pt_type,
    Xgl_facet_type        facet_type)
{
    Xgl_usgn32 use_flags = 0;

    //
    // Determine which colors to use from where (vertex, facet, or context).
    //
    switch (illum) {
      case XGL_ILLUM_NONE:
	    if (facet_type & XGL_FACET_COLOR)
	        use_flags |= XGLI_GS_USE_FACET_COLOR;
	    break;

      case XGL_ILLUM_PER_FACET:
	    use_flags |= XGLI_GS_USE_FACET_NORMAL;
	    if (facet_type & XGL_FACET_COLOR)
	        use_flags |= XGLI_GS_USE_FACET_COLOR;
	    break;

      case XGL_ILLUM_NONE_INTERP_COLOR:
	    if (pt_type & XGL__CLR)
	        use_flags |= XGLI_GS_USE_VERTEX_COLORS;
	    else if (facet_type & XGL_FACET_COLOR)
	        use_flags |= XGLI_GS_USE_FACET_COLOR;
	    break;

      case XGL_ILLUM_PER_VERTEX:
	    use_flags |= XGLI_GS_USE_FACET_NORMAL;
	    if (pt_type & XGL__CLR)
	        use_flags |= XGLI_GS_USE_VERTEX_COLORS;
	    else if (facet_type & XGL_FACET_COLOR)

	        //
	        //  Nothing special needed here - the GS automatically copies
	        //  the context color for each vertex in this case if vertex
	        //  normals are provided.
	        //
	        use_flags |= XGLI_GS_USE_FACET_COLOR;

	    if (pt_type & XGL__NOR)
	        use_flags |= XGLI_GS_USE_VERTEX_NORMALS;
	    else
	        use_flags |= XGLI_GS_USE_FACET_NORMAL | XGLI_GS_USE_COPY_PNORM;
	    break;
    }
    return use_flags;
}

//
// Return the attribute status of the current surface.
//
Xgl_boolean 
surfGroupChanged(
    Gpsi_ctx_cache*          cache,
    const Xgli_surf_attr_3d* surf, 
    XglUpdateTable3d&        udTable)
{
    //
    // Has the appropriate surface group changed?
    //
    Xgl_boolean chg = FALSE; 
    
    if (surf->front)
	chg = ((udTable.getSurfFrontGroup() & XGLI_GS_SURF_FACE_CONCERN_ATTRS) ||
               (cache->current_color != XGLI_GS_GP_COLOR_SURF));
    else
	chg = ((udTable.getSurfBackGroup() & XGLI_GS_SURF_FACE_CONCERN_ATTRS) ||
               (cache->current_color != XGLI_GS_GP_COLOR_B_SURF));

    return chg;
}

void xgli_gs_gpsi_set_reflectance(
    register Gpsi_dev_info*     gpsiDevInfo,
	     Gpsi_ctx_cache*    cache,
    const    Xgli_surf_attr_3d* surf)
{
    register Shmem_t             *sp;
             float                ZERO = 0.0;

    //
    // Only front attributes are ever sent to the GS.
    // The GS is too slow (or there is no difference) to keep 
    // switching the hardware between front and back attributes.
    //
    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 10*sizeof(float)+sizeof(Shmem_t));
    sp = gpsiDevInfo->current_ptr;
    *sp++ = GP2_SET_REFLECTANCE | GP2_FRONT_PROPERTIES;

    if (surf->illum_attrs->light_component & XGL_LIGHT_ENABLE_COMP_AMBIENT)
	GP1_PUT_F(sp, surf->illum_attrs->ambient);
    else
	GP1_PUT_F(sp, ZERO);

    if (surf->illum_attrs->light_component & XGL_LIGHT_ENABLE_COMP_DIFFUSE)
	GP1_PUT_F(sp, surf->illum_attrs->diffuse);
    else
	GP1_PUT_F(sp, ZERO);

    if (surf->illum_attrs->light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR)
	GP1_PUT_F(sp, surf->illum_attrs->specular);
    else
	GP1_PUT_F(sp, ZERO);

    GP1_PUT_F(sp, surf->illum_attrs->specular_power);
    XGLI_GS_GPSI_PUT_3F(sp, (&surf->illum_attrs->specular_color.rgb));
    XGLI_GS_GPSI_PUT_3F(sp, (&surf->surf_attrs->color.rgb));

    cache->current_color = XGLI_GS_GP_COLOR_UNDEFINED;

    gpsiDevInfo->current_ptr = sp;
}


static void
xgli_gs_gpsi_set_surf_color(Gpsi_dev_info* gpsiDevInfo,
		            const Xgli_surf_attr_3d* surf)
{
    register Shmem_t	*sp;

    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 3*sizeof(float)+sizeof(Shmem_t));

    sp = gpsiDevInfo->current_ptr;
    *sp++ = GP2_SET_RGB_COLOR | GP2_RGB_COLOR_TRIPLE;
    XGLI_GS_GPSI_PUT_3F(sp, &surf->surf_attrs->color.rgb.r);
    gpsiDevInfo->current_ptr = sp;
}


//
// XglDpCtx3dGs::updateSurfFaceAttrs3d
//
//  This function updates 3D surface attributes.
//
//  Input:
//      surf - The current surface attributes.
//
void XglDpCtx3dGs::updateSurfFaceAttrs3d(const Xgli_surf_attr_3d* surf)
{
    Xgl_usgn32 chg_bits;	     // Attributes which have changed

    //
    // Light reflectance related attributes.
    //
    Xgl_usgn32 reflectance_bits = XGLI_GS_SURF_FACE_CONCERN_ATTRS_3D;

    TRACE("XglDpCtx3dGs::updateSurfFaceAttrs3d()");

    //
    // Has any attributes changed for the concerned surface group?
    //
    if (surf->front)
	chg_bits = udTable.getSurfFrontGroup();
    else
	chg_bits = udTable.getSurfBackGroup();


    if (chg_bits & XGLI_GS_SURF_FACE_CONCERN_ATTRS)
        updateSurfFaceAttrs(chg_bits, udTable, surf->surf_attrs);

    //
    // Handle light changes, if necessary.
    //
    if (chg_bits & reflectance_bits) {
        xgli_gs_gpsi_set_reflectance(gpsiDevInfo, cache, surf);

        //
        // Clear the attributes that have been processed.
        //
        if (surf->front)
            udTable.clearSurfFrontGroup(reflectance_bits);
        else
            udTable.clearSurfBackGroup(reflectance_bits);

        TRACE("\t\t- reflectance changed.");
    } else {
	xgli_gs_gpsi_set_surf_color(gpsiDevInfo, surf);

        if (surf->front)
            XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_SURF);
        else
            XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_B_SURF);
    }

    //
    // Cache now contains current attributes.
    //
    cache->surf = surf;
}


void xgli_gs_gpsi_cp_pnorm_to_vnorm(Gpsi_dev_info* gpsiDevInfo, int flag)
{
    register Shmem_t  *sp;

    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 3*sizeof(Shmem_t));
    sp = gpsiDevInfo->current_ptr;
    *sp++ = GP2_SET_LIGHT_OPTIONS;
    *sp++ = GP2_COPY_PNORM_TO_VNORM;
    *sp++ = flag;
    gpsiDevInfo->current_ptr = sp;
}
