/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DMAPTEXTURE_H
#define _XGLI_DMAPTEXTURE_H

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/



#include "xgli/Dmap.h"

class XglDmapTexture : public XglDataMap {
    friend XglSysState;
public:
  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    Xgl_texture_param_type          getParamType() const {return paramType;}
    Xgl_usgn32                      getUIndex() const{return uIndex;}
    Xgl_usgn32                      getVIndex() const {return vIndex;}
    void                            getOrientMatrix(Xgl_matrix_f2d&) const;
    Xgl_usgn32                      getNumDesc() const { return numDesc;}
    void                            getDescriptors(Xgl_texture_desc[]) const;

    /////////////////////
    // Set() functions //
    /////////////////////

    void                      setParamType(Xgl_texture_param_type);
    void                      setUIndex(Xgl_usgn32);
    void                      setVindex(Xgl_usgn32);
    void 		      setOrientMatrix(const Xgl_matrix_f2d&);
    void                      setNumDesc(Xgl_usgn32);
    void                      setDescriptors(const Xgl_texture_desc []);

    virtual void receive(XglObject*, const XglMsg&);

private:
  //
  // Internal Functions
  //
    // The creation of a data map texture can be done only by the
    // friend XglSysState
    XglDmapTexture(XglSysState*);


    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    ~XglDmapTexture();

    Xgl_texture_param_type	paramType;
    Xgl_usgn32			uIndex;
    Xgl_usgn32                  vIndex;
    Xgl_matrix_f2d	        orientMatrix;
    Xgl_usgn32                  numDesc;
    Xgl_texture_desc*           textureDesc;

};


#endif  /* _XGLI_DMAPTEXTURE_H */
