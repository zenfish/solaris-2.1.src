/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIM_H
#define _XGLI_GCACHEPRIM_H

#pragma ident	"@(#)GcachePrim.h	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/DbgObject.h"

class XglContext;
class XglContext3d;
class XglGcache;

enum XgliGcachePrimType {
    XGL_GCACHE_PRIM,
    XGL_GCACHE_PRIM_PT_LIST,
    XGL_GCACHE_PRIM_MARKER,
    XGL_GCACHE_PRIM_MPLINE,
    XGL_GCACHE_PRIM_TEXT,
    XGL_GCACHE_PRIM_FACET_LIST,
    XGL_GCACHE_PRIM_PGON,
    XGL_GCACHE_PRIM_MSPG,
    XGL_GCACHE_PRIM_TSTRIP,
    XGL_GCACHE_PRIM_NURBS_CURVE,
    XGL_GCACHE_PRIM_NURBS_SURF,
    XGL_GCACHE_PRIM_MELLA,		// Mella = multi elliptical arc
};

class XglGcachePrim : public XglDbgObject {
  private:

  protected:
    XglGcache*		gcache_obj;	    /* Api obj controlling this cache*/
    Xgl_primitive_type	orig_prim_type;	    /* type of original data */
    Xgl_primitive_type	render_prim_type;   /* type of prim used when
					     * rendering cached geometry.
					     * if this is NONE, then gcache
					     * is empty.
					     */
    Xgl_boolean		saved_ctx_is_3d;

    // Support for model clipping planes
    Xgl_plane*		saved_planes;
    Xgl_usgn32		num_saved_planes;
    Xgl_usgn32		num_alloced_planes;
    Xgl_boolean		model_clipped;    /*TRUE if model clipping was used*/


  public:
    XglGcachePrim(XglGcache* gc);
    ~XglGcachePrim();

    // Returns the number of clipping planes
    Xgl_usgn32 	saveModelClippingState(XglContext3d* ctx);
    
    // Returns TRUE if the clipping state is the same as in ctx
    Xgl_boolean	validateModelClippingState(XglContext3d* ctx);

    
    virtual void	display(XglContext*) = 0;
    virtual Xgl_boolean	validate(XglContext* ctx) = 0;
    virtual void	deallocate() = 0;

    // Each primitive type has a member function, cache, which
    // builds a di cached representation of the primitive.


    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);

    Xgl_primitive_type	getOrigPrimType()const {return orig_prim_type;}
    Xgl_primitive_type	getDisplayPrimType()const {return render_prim_type;}
    Xgl_boolean		getSavedCtxIs3d()const {return saved_ctx_is_3d;}
    Xgl_boolean		wasModelClipped()const {return model_clipped;}
};

#endif  /* _XGLI_GCACHEPRIM_H */
