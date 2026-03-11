/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_MIPMAP_TEXTURE_H
#define _XGLI_MIPMAP_TEXTURE_H

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/Texture.h"

class XglRasterMem;
class XglPixRectMem;
class XglPixRectMemAllocated;



typedef struct {
    Xgl_usgn32      number;
    Xgl_pt_i2d      *xy;
 } Xgli_texture_i2d_list;

typedef enum {
   XGLI_STENCIL_QUAD,
   XGLI_STENCIL_CROSS
}Xgli_filter_stencil_type;


typedef enum {
    XGLI_FILTER_GAUSS,
    XGLI_FILTER_MITCHEL,
    XGLI_FILTER_UNIFORM
}Xgli_filter_type;


typedef enum {
    XGLI_ARITHMETIC_MEAN,
    XGLI_GEOMETRIC_MEAN
} Xgli_averaging_type;


										                                      
class XglMipMapTexture:public XglTexture {
    friend XglSysState;
public:
  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////


    Xgl_usgn32          getDepth() const  {return channels * 8;}
    Xgl_usgn32          getHeight() const {return height;}
    Xgl_usgn32          getWidth() const  {return width;}
    Xgl_usgn32          getLevels() const {return levels;}
    void                getMemRasList(XglRasterMem* []);



    /////////////////////
    // Set() functions //
    /////////////////////

    void                setLevels(Xgl_usgn32);
    void                setMemRasList(XglRasterMem* const[]);
    

    ////////////////////////
    // operator functions //
    ////////////////////////
    void build(XglRasterMem*, Xgl_texture_boundary, Xgl_texture_boundary);

    
private:
    Xgl_usgn32                      levels;
    Xgl_usgn32                      channels;
    Xgl_usgn32                      height;
    Xgl_usgn32                      width;
    XglPixRectMemAllocated**        mipmap;

  //
  // Internal Functions
  //
    // The creation of a texture map can be done only by the
    // friend XglSysState
    XglMipMapTexture(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglMipMapTexture();

    //
    // Function that generates the next level of mipmap
    //
    void averaging2D(XglPixRectMem*,
                     XglPixRectMem*,
                     Xgli_averaging_type,
	             Xgli_texture_i2d_list&,
                     float*            ,
		     Xgl_texture_boundary ,
                     Xgl_texture_boundary );

    // Function to obtain the stencil for mipmap generation
    void getStencil(Xgli_filter_stencil_type, Xgl_usgn32, 
                    Xgli_texture_i2d_list&);

    // Function to obtain the filter weights for mipmap generation
    void getFilter(Xgli_filter_type, Xgli_filter_stencil_type, Xgl_usgn32, 
                   float*);
    void copy(XglPixRectMem*, XglPixRectMem*);

    // Get() and Set() a value in a particular channel
    Xgl_usgn8 getChannel(Xgl_usgn32, Xgl_usgn32);
    void  setChannel(Xgl_usgn32, Xgl_usgn8, Xgl_usgn32&);
  //
  // Cached data
  //

};

inline Xgl_usgn8 XglMipMapTexture::getChannel(Xgl_usgn32 i, Xgl_usgn32 val)
{
    return Xgl_usgn8(val >> i * 8);
}

inline void  XglMipMapTexture::setChannel(Xgl_usgn32 i, Xgl_usgn8 chan_val, Xgl_usgn32& val)
{
    val |= chan_val << i*8; 
}

#endif  /* _XGLI_MIPMAP_TEXTURE_H */

