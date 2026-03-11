/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/DmapTexture.h"
#include "xgli/SysState.h"


void xgli_dmap_texture_set(XglDmapTexture* dmap, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;
    while (att_type = va_arg (*vlist, Xgl_attribute)) {
	switch (att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		dmap->setApplicationData (va_arg (*vlist, void*));
		break;
            case XGL_DMAP_TEXTURE_PARAM_TYPE:
		dmap->setParamType(va_arg (*vlist, Xgl_texture_param_type));
                break;
            case XGL_DMAP_TEXTURE_U_INDEX:
		dmap->setUIndex(va_arg (*vlist, Xgl_usgn32));
                break;
            case XGL_DMAP_TEXTURE_V_INDEX:
		dmap->setVindex(va_arg (*vlist, Xgl_usgn32));
                break;
            case XGL_DMAP_TEXTURE_ORIENTATION_MATRIX:
            {
                Xgl_matrix_f2d*  mat = NULL;
                mat = va_arg(*vlist, Xgl_matrix_f2d*);
                if (mat != NULL) dmap->setOrientMatrix(*mat);
		else
		    XGLI_DI_NULL_ATTR_ERROR(dmap, XGL_DMAP_TEXTURE,
			"XGL_DMAP_TEXTURE_ORIENTATION_MATRIX");
                break;
            }
            case XGL_DMAP_TEXTURE_NUM_DESCRIPTORS:
		dmap->setNumDesc(va_arg (*vlist, Xgl_usgn32));
                break;
            case XGL_DMAP_TEXTURE_DESCRIPTORS:
            {
                Xgl_texture_desc*  desc = NULL;

                desc = va_arg(*vlist, Xgl_texture_desc*);
		if (desc != NULL) dmap->setDescriptors(desc);
		else
		    XGLI_DI_NULL_ATTR_ERROR(dmap, XGL_DMAP_TEXTURE,
			"XGL_DMAP_TEXTURE_DESCRIPTORS");
                break;
	    }
        }
    }    
}


void xgli_dmap_texture_get(XglDmapTexture* dmap, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = dmap->getObjType();
            break;
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = dmap->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = dmap->getSysState();
            break;
        case XGL_DMAP_TEXTURE_PARAM_TYPE:
            *(Xgl_texture_param_type*)val = dmap->getParamType();
            break;
        case XGL_DMAP_TEXTURE_U_INDEX:
            *(Xgl_usgn32*)val = dmap->getUIndex();
            break;
        case XGL_DMAP_TEXTURE_V_INDEX:
            *(Xgl_usgn32*)val = dmap->getVIndex();
            break;
        case XGL_DMAP_TEXTURE_ORIENTATION_MATRIX:
            dmap->getOrientMatrix(*(Xgl_matrix_f2d*)val);
            break;
        case XGL_DMAP_TEXTURE_NUM_DESCRIPTORS:
            *(Xgl_usgn32*)val = dmap->getNumDesc();
            break;
        case XGL_DMAP_TEXTURE_DESCRIPTORS:
            dmap->getDescriptors((Xgl_texture_desc*)val);
            break;
    }
}
