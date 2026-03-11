/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)WrapApi.cc 1.43     92/10/23 SMI"

#include <stdarg.h>
#include <stdio.h>

#include <xgl/xgl.h>
#include "xgli/Cmap.h"
#include "xgli/Context3d.h"
#include "xgli/DmapTexture.h"
#include "xgli/ErrorMacros.h"
#include "xgli/Gcache.h"
#include "xgli/Light.h"
#include "xgli/LinePattern.h"
#include "xgli/Marker.h"
#include "xgli/RasterMem.h"
#include "xgli/RasterWin.h"
#include "xgli/Sfont.h"
#include "xgli/SysState.h"
#include "xgli/MipMapTexture.h"
#include "xgli/Transform.h"


void xgli_3d_context_set(XglContext3d*, va_list*);
void xgli_3d_context_get(XglContext3d*, Xgl_attribute, void*);
void xgli_2d_context_set(XglContext2d*, va_list*);
void xgli_2d_context_get(XglContext2d*, Xgl_attribute, void*);
void xgli_cmap_set(XglCmap*, va_list*);
void xgli_cmap_get(XglCmap*, Xgl_attribute, void*);
void xgli_dmap_texture_set(XglDmapTexture*, va_list*);
void xgli_dmap_texture_get(XglDmapTexture*, Xgl_attribute, void*);
void xgli_gcache_set(XglGcache*, va_list*);
void xgli_gcache_get(XglGcache*, Xgl_attribute, void*);
void xgli_light_set(XglLight*, va_list*);
void xgli_light_get(XglLight*, Xgl_attribute, void*);
void xgli_line_pattern_set(XglLinePattern*, va_list*);
void xgli_line_pattern_get(XglLinePattern*, Xgl_attribute, void*);
void xgli_memory_raster_set(XglRasterMem*, va_list*);
void xgli_memory_raster_get(XglRasterMem*, Xgl_attribute, void*);
void xgli_sfont_set(XglSfont*, va_list*);
void xgli_sfont_get(XglSfont*, Xgl_attribute, void*);
void xgli_sys_st_set(XglSysState*, va_list*);
void xgli_sys_st_get(XglSysState*, Xgl_attribute, void*);
void xgli_mipmap_texture_set(XglMipMapTexture*, va_list*);
void xgli_mipmap_texture_get(XglMipMapTexture*, Xgl_attribute, void*);
void xgli_transform_set(XglTransform*, va_list*);
void xgli_transform_get(XglTransform*, Xgl_attribute, void*);
void xgli_window_raster_set(XglRasterWin*, va_list*);
void xgli_window_raster_get(XglRasterWin*, Xgl_attribute, void*);
void xgli_marker_set(XglMarker*, va_list*);
void xgli_marker_get(XglMarker*, Xgl_attribute, void*);

// TODO : error processing : move as much of the error processing as 
// possible into the C++ layer

Xgl_sys_state  xgl_open(Xgl_attribute attr, ...)
{
    Xgl_attribute        att_type;
    va_list              vlist;
    XglSysState*         sys_st;
    Xgl_usgn32		 attr_val_num = 1;
    
    if (!(sys_st = XglSysState::xglOpen())) {
        // error processing handled in xglOpen; if error, NULL returned
        return Xgl_sys_state (0);
    }

    // set curOp
    sys_st->setCurOp (XGL_OP_XGL_OPEN);

    // TODO: find a way to call xgli_sys_st_set() here
    //
    // Process the attributes set as part of the xgl_open() call
    //
    if (attr) {
        va_start(vlist, attr);
        att_type = attr;
        do {
            switch (att_type) {
	        case XGL_SYS_ST_ERROR_DETECTION:
                    sys_st->setErrorDetection(va_arg(vlist, Xgl_boolean));
                    break;
	        case XGL_SYS_ST_ERROR_FILE_NAME:
		    if (sys_st->getErrorDetection()) {
			XGLI_DI_ERROR(sys_st, "di-126", XGL_SYS_STATE,
					"XGL_SYS_ST_ERROR_FILE_NAME", NULL);
		    }
		    (void*)va_arg(vlist, char*); // skip past unused attr value
                    break;
	        case XGL_SYS_ST_ERROR_NOTIFICATION_FUNCTION:
		    // must do weird cast because va_arg is brain-damaged
		    sys_st->setErrorNotificationFunc(
			(Xgl_sgn32(*)(Xgl_sys_state))va_arg(vlist, void*));
                    break;
	        case XGL_SYS_ST_SFONT_DIRECTORY:
		    sys_st->setSfontDirectory(va_arg(vlist, char*));
                    break;
		case XGL_SYS_ST_VERSION:
		    if (sys_st->getErrorDetection()) {
			XGLI_DI_ERROR(sys_st, "di-115", XGL_SYS_STATE,
					"XGL_SYS_ST_VERSION", NULL);
		    }
		    (void*)va_arg(vlist, char*); // skip past unused attr value
		    break;
	        default:
		    if (sys_st->getErrorDetection()) {
			char buf[20];
			XGLI_ERR_INT_TO_STR(buf, attr_val_num);
			XGLI_DI_ERROR(sys_st, "di-126", XGL_SYS_STATE,
				buf, NULL);
		    }
            }
	    attr_val_num += 2;

        } while (att_type = va_arg(vlist, Xgl_attribute));
        va_end(vlist);
    }
    return Xgl_sys_state (sys_st);
}


Xgl_object xgl_object_create(Xgl_sys_state sys_state, Xgl_obj_type type, 
			     Xgl_obj_desc* desc, ...)
{
    XglObject*    obj;
    va_list       vlist;
 
    if (!sys_state) {
        // TODO : error processing : the current operator printed by error 
        // processing function will be wrong since the setCurOp() is done
        // later. Some mechanism should be provided in error handling for such
        // situations
	XGLI_DI_ERROR(((XglSysState*) NULL), "di-174", type, 
		      NULL, NULL);
        return Xgl_object (NULL);
    } else {
	// set curOp
	((XglSysState*) sys_state)->setCurOp (XGL_OP_XGL_OBJECT_CREATE);
    }

    va_start(vlist, desc);
    switch (type) {
        case XGL_2D_CTX:
            obj = (XglObject*)((XglSysState*) sys_state)->createContext2d();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_2d_context_set((XglContext2d*) obj, &vlist);
            break;
        case XGL_3D_CTX:
            obj = ((XglSysState*) sys_state)->createContext3d();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_3d_context_set((XglContext3d*) obj, &vlist);
            break;
        case XGL_CGM_DEV:
	    XGLI_DI_ERROR(((XglSysState*) sys_state), "di-3",
			  type, NULL, NULL);
	    return Xgl_object (NULL);	    
            // TODO: createCgmDev
	    // also, change the di-3 to di-39 when cgm creation 
	    // functionality is added
        case XGL_CMAP:
            obj = ((XglSysState*) sys_state)->createCmap();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_cmap_set((XglCmap*) obj, &vlist);
            break;
        case XGL_DMAP_TEXTURE:
            obj = ((XglSysState*) sys_state)->createDmapTexture();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_dmap_texture_set((XglDmapTexture*) obj, &vlist);
            break;
        case XGL_LIGHT:
            obj = ((XglSysState*) sys_state)->createLight();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_light_set((XglLight*) obj, &vlist);
            break;
        case XGL_LPAT:
            obj = ((XglSysState*) sys_state)->createLinePattern();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_line_pattern_set((XglLinePattern*) obj, &vlist);
            break;
        case XGL_MARKER:
            obj = ((XglSysState*) sys_state)->createMarker();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_marker_set((XglMarker*) obj, &vlist);
            break;
        case XGL_MEM_RAS:
            obj = ((XglSysState*)sys_state)->createRasterMem();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_memory_raster_set((XglRasterMem*) obj, &vlist);
            // The color type is settable at creation time only
            ((XglDevice*)obj)->setReadOnlyColorType();
            break;
        case XGL_SFONT:
            obj = ((XglSysState*) sys_state)->createSfont(desc);
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_sfont_set((XglSfont*) obj, &vlist);
            break;
        case XGL_MIPMAP_TEXTURE:
            obj = ((XglSysState*)sys_state)->createMipMapTexture();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_mipmap_texture_set((XglMipMapTexture*) obj, &vlist);
            break;
        case XGL_TRANS:
            obj = ((XglSysState*)sys_state)->createTransform();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_transform_set((XglTransform*) obj, &vlist);
            break;
        case XGL_WIN_RAS:
            obj = ((XglSysState*)sys_state)->createRasterWin(desc);
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_window_raster_set((XglRasterWin*) obj, &vlist);
            // The color type is settable at creation time only
            ((XglDevice*)obj)->setReadOnlyColorType();
            break;
        case XGL_GCACHE:
            obj = ((XglSysState*) sys_state)->createGcache();
            if (!obj) {
		XGLI_DI_ERROR(((XglSysState*) sys_state), "di-39",
				type, NULL, NULL);
		return Xgl_object (NULL);
            }
            xgli_gcache_set((XglGcache*) obj, &vlist);
            break;
        default:
	    XGLI_DI_ERROR(((XglSysState*) sys_state), "di-220",
				type, NULL, NULL);
	    return Xgl_object (NULL);
    }

    return Xgl_object (obj);
}


void xgl_object_set(Xgl_object obj, ...)
{
    va_list              vlist;
    Xgl_obj_type	 obj_type;
    XglSysState*	 sys_st;

    // TODO : error processing : the current operator printed by error 
    // processing function may be wrong since the setCurOp() is done
    // later. Some mechanism should be provided in error handling for such
    // situations    
    if (!obj) {
        XGLI_DI_ERROR(((XglSysState*) NULL), "di-220", XGL_OBJ,
		      NULL, NULL);        
        return;
    }
    sys_st = ((XglObject*) obj)->getSysState();
    obj_type = ((XglObject*) obj)->getObjType() ;
    if (!sys_st) {
        XGLI_DI_ERROR(((XglSysState*) NULL), "di-2", obj_type, 
		      "xgl_object_set()", NULL); 
        return;
    }

    va_start(vlist, obj);

  //
  // NOTE: In the following switch, the System State case has been
  //       separated out because it was causing problems when we
  //       tried to call setCurOp.  Therefore, the call to setCurOp
  //       was moved down a level to the System State set function,
  //       but remains in this routine for all other objects.
  //

    if (obj_type == XGL_SYS_STATE) {
	xgli_sys_st_set((XglSysState*) obj, &vlist);
    } else {
	sys_st->setCurOp(XGL_OP_XGL_OBJECT_SET);

  //
  // Call an object-specific set function...
  //
	switch(obj_type) {
          case XGL_2D_CTX:
            xgli_2d_context_set((XglContext2d*) obj, &vlist);
            break;
          case XGL_3D_CTX:
            xgli_3d_context_set((XglContext3d*) obj, &vlist);
            break;
          case XGL_MEM_RAS:
            xgli_memory_raster_set((XglRasterMem*) obj, &vlist);
            break;
          case XGL_WIN_RAS:
            xgli_window_raster_set((XglRasterWin*) obj, &vlist);
            break;
          case XGL_CGM_DEV:
            break;
          case XGL_CMAP:
            xgli_cmap_set((XglCmap*) obj, &vlist);
            break;
          case XGL_DMAP_TEXTURE:
            xgli_dmap_texture_set((XglDmapTexture*) obj, &vlist);
            break;
          case XGL_TRANS:
            xgli_transform_set((XglTransform*) obj, &vlist);
            break;
          case XGL_LIGHT:
            xgli_light_set((XglLight*) obj, &vlist);
            break;
          case XGL_MARKER:
            xgli_marker_set((XglMarker*) obj, &vlist);
            break;
          case XGL_SFONT:
            xgli_sfont_set((XglSfont*) obj, &vlist);
            break;
          case XGL_MIPMAP_TEXTURE:
            xgli_mipmap_texture_set((XglMipMapTexture*) obj, &vlist);
            break;
          case XGL_LPAT:
            xgli_line_pattern_set((XglLinePattern*) obj, &vlist);
            break;
          case XGL_GCACHE:
            xgli_gcache_set((XglGcache*) obj, &vlist);
            break;
//
// moved out of case statement
//
//          case XGL_SYS_STATE:
//            xgli_sys_st_set((XglSysState*) obj, &vlist);
//            break;
          default:
	      XGLI_DI_ERROR(sys_st, "di-220", obj_type, NULL, NULL);
	}	// end of switch
    }		// end of else
    va_end(vlist);
}


void xgl_object_get(Xgl_object obj, Xgl_attribute attr, void* val)
{
    Xgl_obj_type	 obj_type;
    XglSysState*	 sys_st;

    if (!obj) {
        XGLI_DI_ERROR(((XglSysState*) NULL), "di-220", XGL_OBJ,
		      NULL, NULL);        
        return;
    }
    obj_type = ((XglObject*) obj)->getObjType() ;
    sys_st = ((XglObject*) obj)->getSysState();
    if (!sys_st) {
        XGLI_DI_ERROR(((XglSysState*) NULL), "di-2", obj_type, 
		      "xgl_object_get()", NULL); 
        return;
    }
      
    //
    // NOTE: In the following switch, the System State case has been
    //       separated out because it was causing problems when we
    //       tried to call setCurOp.  Therefore, the call to setCurOp
    //       was moved down a level to the System State get function,
    //       but remains in this routine for all other objects.
    //

    if (obj_type == XGL_SYS_STATE) {
        if (!val) {
	    XGLI_DI_ERROR(sys_st, "di-102", XGL_SYS_STATE, NULL, NULL); 
	    return ;
	}
	xgli_sys_st_get((XglSysState*) obj, attr, val);
    } else {
	sys_st->setCurOp(XGL_OP_XGL_OBJECT_GET);

    if (!val) {
        XGLI_DI_ERROR(sys_st, "di-102", obj_type, NULL, NULL); 
	return ;
    }

  //
  // Call an object-specific get function...
  //
	switch(obj_type) {
          case XGL_2D_CTX:
            xgli_2d_context_get((XglContext2d*) obj, attr, val);
            break;
          case XGL_3D_CTX:
            xgli_3d_context_get((XglContext3d*) obj, attr, val);
            break;
          case XGL_MEM_RAS:
            xgli_memory_raster_get((XglRasterMem*) obj, attr, val);
            break;
          case XGL_WIN_RAS:
            xgli_window_raster_get((XglRasterWin*) obj, attr, val);
            break;
          case XGL_CGM_DEV:
            break;
          case XGL_CMAP:
            xgli_cmap_get((XglCmap*) obj, attr, val);
            break;
          case XGL_DMAP_TEXTURE:
            xgli_dmap_texture_get((XglDmapTexture*) obj, attr, val);
            break;
          case XGL_TRANS:
            xgli_transform_get((XglTransform*) obj, attr, val);
            break;
          case XGL_LIGHT:
            xgli_light_get((XglLight*) obj, attr, val);
            break;
          case XGL_MARKER:
            xgli_marker_get((XglMarker*) obj, attr, val);
            break;
          case XGL_SFONT:
            xgli_sfont_get((XglSfont*) obj, attr, val);
            break;
          case XGL_MIPMAP_TEXTURE:
            xgli_mipmap_texture_get((XglMipMapTexture*) obj, attr, val);
            break;
          case XGL_LPAT:
            xgli_line_pattern_get((XglLinePattern*) obj, attr, val);
            break;
          case XGL_GCACHE:
            xgli_gcache_get((XglGcache*) obj, attr, val);
            break;
//
// moved out of case statement
//
//          case XGL_SYS_STATE:
//            xgli_sys_st_get((XglSysState*) obj, attr, val);
//            break;
	  default:
		XGLI_DI_ERROR(sys_st, "di-220", obj_type, NULL, NULL);
	}	// end of switch
    }		// end of else
}


void xgl_object_destroy (Xgl_object obj)
{
    Xgl_obj_type obj_type;
    XglSysState* sys_st;

    if (!obj) {
        XGLI_DI_ERROR(((XglSysState*) NULL), "di-220", XGL_OBJ, NULL, NULL); 
	return;
    }

    sys_st = ((XglObject*)obj)->getSysState();
    obj_type = ((XglObject*) obj)->getObjType() ;

    // TODO : error processing : the operator name printed may be incorrect
    // because setCurOp() is done later
    if (!sys_st) {
        XGLI_DI_ERROR(((XglSysState*) NULL), "di-2", obj_type, 
		      "xgl_object_destroy()", NULL); 
        return;
    }
    sys_st->setCurOp (XGL_OP_XGL_OBJECT_DESTROY);
    sys_st->objectDestroy((XglObject*)obj);

}


void xgl_close(Xgl_sys_state sys_state)
{
    // TODO : error processing : the operator name printed may be incorrect
    // because setCurOp() is done later
    if (!sys_state) {
        XGLI_DI_ERROR(((XglSysState*) NULL), "di-122", XGL_SYS_STATE, 
		      NULL, NULL); 
        return;
    }
    ((XglSysState*)sys_state)->setCurOp (XGL_OP_XGL_CLOSE);

    XglSysState::xglClose((XglSysState*) sys_state);
}
