/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/MipMapTexture.h"
#include "xgli/RasterMem.h"
#include "xgli/SysState.h"
#include "xgli/PixRectMemAllocated.h"
#include "xgli/Utils3d.h"


#define XGLI_TEXTURE_MIN_BOUNDARY(x, bound, row)              \
    if (bound == XGL_TEXTURE_BOUNDARY_CLAMP) continue;        \
    if (bound == XGL_TEXTURE_BOUNDARY_WRAP)                   \
        x = int(XGLI_ABS(x%row));                             \
    if (bound == XGL_TEXTURE_BOUNDARY_TRANSPARENT)            \
        x = 0;


#define XGLI_TEXTURE_MAX_BOUNDARY(x, bound, row)              \
    if (bound == XGL_TEXTURE_BOUNDARY_CLAMP) continue;        \
    if (bound == XGL_TEXTURE_BOUNDARY_WRAP)                   \
        x = int(x%row);                                       \
    if (bound == XGL_TEXTURE_BOUNDARY_TRANSPARENT)            \
        x = int(row);


//
// Constructors
//

XglMipMapTexture::XglMipMapTexture(XglSysState* sys_state):XglTexture(sys_state)
{
    TRACE("XglMipMapTexture::XglMipMapTexture");
    //
    // Initialize objType
    //
    objType = XGL_MIPMAP_TEXTURE;


    type   = XGL_TEXTURE_TYPE_MIPMAP;
    channels = 0;
    height = 0;
    width  = 0;
    levels = 0;

    mipmap = NULL;
}


//
// Destructor
//

XglMipMapTexture::~XglMipMapTexture()
{
    TRACE("XglMipMapTexture::~XglMipMapTexture");
    // If there is a mip-map existing, then this should be 
    // destroyed
    if (mipmap) {
        for (Xgl_usgn32 i = 0; i < levels; i++) {
            XGLI_DELETE(mipmap[i]);
        }
        XGLI_DELETE_ARRAY(mipmap);
        mipmap = NULL;
    }
}


//
// External Functions: Map to API
//

//
// Get functions
//

void XglMipMapTexture::getMemRasList(XglRasterMem* mem_ras[])
{
    // Copy from the internal format to the memory raster

    for(Xgl_usgn32 i = 0; i < levels; i++) {
        copy(mipmap[i], mem_ras[i]->getImageBufferPixRect());
    }    
}


//
// Set functions
// 
void XglMipMapTexture::setLevels(Xgl_usgn32 var)
{
    // If the new level is less than the previous level
    // only destroy the ones that are not used
    if (levels != var) {
        Xgl_usgn32 i;
        XglPixRectMemAllocated** new_mipmap = NULL;
        if (var != 0) {
            new_mipmap = new XglPixRectMemAllocated*[var];
            if (!new_mipmap) {
                XGLI_DI_ERROR(sysState, "di-1", XGL_MIPMAP_TEXTURE,
                             "XGL_MIPMAP_TEXTURE_LEVELS", NULL);
                return;
            }
            Xgl_usgn32 min_level = XGLI_MIN(var,levels);
            for (i = 0; i < min_level; i++) {
                new_mipmap[i] = mipmap[i];
            }
            if (var > levels) {
                for (i = levels; i < var; i++) {
                    new_mipmap[i] = new XglPixRectMemAllocated();
                }
            }
        }
        if (levels != 0) {
            if (var < levels) {
                for (i = var; i < levels; i++) {
                    XGLI_DELETE(mipmap[i]);
                }
            }
        }
        // Free the old mipmap array ...
        XGLI_DELETE_ARRAY(mipmap);

        mipmap = new_mipmap;
        levels = var;
        // pass a message to its users
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }   
}

//
// Memory raster is stored in PixRectMemAllocated object 
//
void XglMipMapTexture::setMemRasList(XglRasterMem* const mem_ras[])
{
    if (mem_ras == NULL) {
        XGLI_DI_ERROR(sysState, "di-102", XGL_MIPMAP_TEXTURE, 
                     "XGL_MIPMAP_TEXTURE_MEM_RAS_LIST", NULL);
	return;
    }
    // Not necessary to check if the width and heights is a power of 2.


    // Copy into internal format
    if (levels != 0) {
        Xgl_usgn32 i;
        Xgl_usgn32 w, h, d;

        w = width = mem_ras[0]->getWidth();
        h = height = mem_ras[0]->getHeight();
        d = mem_ras[0]->getDepth(); 
        channels = d/8;
  
        //
        // Allocate the necessary memory
        //
        for (i = 0; i < levels; i++) {
            if (!(mipmap[i]->reallocate(w, h, d))) {
                // If memory allocation failed, given an error, set the
                // mipmap to NULL and return
                XGLI_DI_ERROR(sysState, "di-1", XGL_DMAP_TEXTURE,
                         "XGL_DMAP_TEXTURE_MEM_RAS_LIST", NULL);
                // Deallocate the already allocated memory
                for (Xgl_usgn32 j = 0; j < i; j++)
                    mipmap[i]->deallocate();

                return;
            }                
            w >>= 1;
            h >>= 1;
        }            


        // Copy the data from the mem raster
        for(i = 0; i < levels; i++) {         
            copy(mem_ras[i]->getImageBufferPixRect(), mipmap[i]);            
        }       

        // pass a message to its users
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);   
    }
}



//
// Operators : Map to API
//



void XglMipMapTexture::build(XglRasterMem*            mem_ras, 
                             Xgl_texture_boundary     u_bound,
                             Xgl_texture_boundary     v_bound)
{

    if (mem_ras->getWidth()%2 || mem_ras->getHeight()%2) {
        // TODO: mem_ras should be power of 2
        return;
    }
    
    // Set the field -  height, width and channels
    if (levels != 0) {
        Xgl_usgn32 i;
        Xgl_usgn32 w, h, d;

        // Copy to cached data
        w = width = mem_ras->getWidth();
        h = height = mem_ras->getHeight();
        d = mem_ras->getDepth(); 
        channels = d/8;

        for (i = 0; i < levels; i++) {
            if (!(mipmap[i]->reallocate(w, h, d))) {
                // If memory allocation failed, given an error, set the
                // mipmap to NULL and return
                XGLI_DI_ERROR(sysState, "di-1", XGL_MIPMAP_TEXTURE,
                         NULL, NULL);
                // Deallocate the already allocated memory
                for (Xgl_usgn32 j = 0; j < i; j++)
                    mipmap[i]->deallocate();

                return;
            }                
            w >>= 1;
            h >>= 1;
        }            

        // Copy the first level
        copy(mem_ras->getImageBufferPixRect(), mipmap[0]);            
 
        // Get the filter weight and stencil
        Xgli_texture_i2d_list   stencil;
        Xgl_usgn32              aperture;
        float*                  filter;

        // TODO: Should be hardwired after the stencil is finalized
        aperture = 3;
        stencil.number = aperture*aperture;
        stencil.xy = new Xgl_pt_i2d[stencil.number];
        getStencil(XGLI_STENCIL_QUAD, aperture, stencil);

        filter = new float[stencil.number];
        getFilter(XGLI_FILTER_MITCHEL, XGLI_STENCIL_QUAD, aperture, filter);

        for (i = 1; i < levels; i++) {
            averaging2D(mipmap[i-1], mipmap[i], XGLI_ARITHMETIC_MEAN,
                        stencil, filter, u_bound, v_bound);
        }
        XGLI_DELETE_ARRAY(filter);
        XGLI_DELETE_ARRAY(stencil.xy);
    }

   // pass a message to its users
   XglMsg msg;
   msg.flag = XGLI_MSG_STANDARD;
   send(msg);

}

void XglMipMapTexture::averaging2D(XglPixRectMem*          in,
                                   XglPixRectMem*          out,
                                   Xgli_averaging_type     avg_type,
                                   Xgli_texture_i2d_list&  stencil,
                                   float*                  filter,
                                   Xgl_texture_boundary    u_bound,
                                   Xgl_texture_boundary    v_bound)
{
    Xgl_usgn32 in_row = in->getHeight();
    Xgl_usgn32 in_col = in->getWidth();
    Xgl_usgn32 out_row = out->getHeight();
    Xgl_usgn32 out_col = out->getWidth();


    for (Xgl_usgn32 y = 0; y < out_row; y++) {
        // Get the mapping of the {x,y} in this level to the one
        // in the level above out_y filters from 2*out_y of the
        // previous level
        Xgl_usgn32 centr_y = y<<1;

        for (Xgl_usgn32 x = 0; x < out_col; x++) {
            float  accum[] = {0.0, 0.0, 0.0, 0.0};

            // Get the mapping of the {x,y} in this level to the one
            // in the level above out_x filters from 2*out_x of the
            // previous level
            Xgl_usgn32 centr_x = x <<1;

            // For every pt in the stencil uses
            for (Xgl_usgn32 k = 0; k < stencil.number;k++) {
                int  y_coord = int(centr_y)+ int(stencil.xy[k].y);

                // Do the boundary check for the y coordinate
                if (y_coord < 0) 
                    XGLI_TEXTURE_MIN_BOUNDARY(y_coord, v_bound, in_row);
                if (y_coord >=  in_row)
                    XGLI_TEXTURE_MAX_BOUNDARY(y_coord, v_bound, in_row);

                int  x_coord = int(centr_x)+ int(stencil.xy[k].x);
                // Do the boundary check for the x coordinate
                if (x_coord < 0) 
                    XGLI_TEXTURE_MIN_BOUNDARY(x_coord, u_bound, in_col);
                if (x_coord >= in_col)
                    XGLI_TEXTURE_MAX_BOUNDARY(x_coord, u_bound, in_col);


                // Get the value at {x_coord,y_coord} and for each channel
                // add the filters
                Xgl_usgn32 val= in->getValue(x_coord,y_coord);                
                for (Xgl_usgn32 n = 0; n < channels; n++) {
                    if (avg_type == XGLI_ARITHMETIC_MEAN)
                        accum[n] += filter[k]*getChannel(n,val);
                    else if (avg_type == XGLI_GEOMETRIC_MEAN)
                        accum[n] *= filter[k]*getChannel(n,val);
                }
           }  

           // Pack the channels together and set this value in the
           // output level of the mipmap
           Xgl_usgn32 tmp_val = 0;
           for (Xgl_usgn32 n = 0; n < channels; n++) {
                setChannel(n, int(accum[n]), tmp_val);
           }
           out->setValue(x,y,tmp_val);
        }
    }
}

void XglMipMapTexture::getStencil(Xgli_filter_stencil_type     stencil_type,
                                  Xgl_usgn32                   aperture,
                                  Xgli_texture_i2d_list&       stencil)
{
    Xgl_usgn32 tmp_apr = aperture >> 1;

    if (stencil_type == XGLI_STENCIL_QUAD) {
        Xgl_usgn32 stencil_num = aperture * aperture;
        for(Xgl_usgn32 i = 0; i < aperture; i++) {
            Xgl_usgn32 k = i*aperture;
            for (Xgl_usgn32 j = 0; j < aperture; j++) {
                stencil.xy[k].x = j - tmp_apr;
                stencil.xy[k].y = i - tmp_apr;
                k++;
            }
        }
    }
    else if (stencil_type == XGLI_STENCIL_CROSS) {
        //TODO:
    }
}


void XglMipMapTexture::getFilter(Xgli_filter_type     filter_type,
                                 Xgli_filter_stencil_type    stencil_type,
                                 Xgl_usgn32           aperture,
                                 float*               filter_wts)
{
    // TODO: aperture should be atleast 1

    if (filter_type == XGLI_FILTER_MITCHEL) {
        float exp_coeff = 0.33;
        float comp_coeff = 1 - exp_coeff;

       Xgl_usgn32  val = aperture >> 1;
       Xgl_usgn32 center = val * aperture + val;
       filter_wts[center] = exp_coeff;
       Xgl_usgn32 apr_2;
       float tmp_apr2;

       if (stencil_type == XGLI_STENCIL_QUAD) {
           apr_2 = aperture*aperture;
           tmp_apr2 = comp_coeff/(float)(apr_2 - 1);        
      }
      else if (stencil_type == XGLI_STENCIL_CROSS) {
           apr_2 = aperture<<1 - 1;
           tmp_apr2 = comp_coeff/(float)(apr_2);                   
       }
       for (Xgl_usgn32 i = 0; i < center; i++) 
           filter_wts[i] = tmp_apr2;

       for (i=center +1; i < apr_2; i++)
            filter_wts[i] = tmp_apr2;
    }
}

void XglMipMapTexture::copy(XglPixRectMem* in, 
                            XglPixRectMem* out)
{
    if (in->getLineBytes() != out->getLineBytes()) {
        // TODO: Something is wrong here!
    }
    Xgl_usgn32 w = in->getWidth();
    Xgl_usgn32 h = in->getHeight();

    char* in_addr = (char*)in->getMemoryAddress(0,0);
    char* out_addr = (char*)out->getMemoryAddress(0,0);

    switch (channels) {
        case 1:
        {
#define XGLI_TXM_TYPE Xgl_usgn8*                    
             break;
         }
        case 2:
        {
#define XGLI_TXM_TYPE Xgl_usgn16*                    
             break;
         }
        case 4:
        {
#define XGLI_TXM_TYPE Xgl_usgn32*                    
             break;
         }
        default:
        {
             // TODO: Give an error
             break;
         }
    }
    Xgl_usgn32 line_bytes = in->getLineBytes();
    XGLI_TXM_TYPE  in_ptr = (XGLI_TXM_TYPE) in_addr;
    XGLI_TXM_TYPE  out_ptr = (XGLI_TXM_TYPE) out_addr;

    for (Xgl_usgn32 i = 0; i < h; i++) {
        for (Xgl_usgn32 j = 0; j < w; j++) {
            *out_ptr++ = *in_ptr++;
        }
        in_addr += line_bytes;
        in_ptr = (XGLI_TXM_TYPE) in_addr;

        out_addr += line_bytes;
        out_ptr = (XGLI_TXM_TYPE) out_addr;
    }
}
