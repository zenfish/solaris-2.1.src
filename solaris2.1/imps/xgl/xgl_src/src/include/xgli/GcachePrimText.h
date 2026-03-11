/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMTEXT_H
#define _XGLI_GCACHEPRIMTEXT_H

#pragma ident	"@(#)GcachePrimText.h	1.2	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/GcachePrimPtList.h"

class XglSfont;
class XglContext;


class XglGcachePrimText : public XglGcachePrimPtList {
  private:
    XglSfont*                 savedSfont0;
    XglSfont*                 savedSfont1;
    XglSfont*                 savedSfont2;
    XglSfont*                 savedSfont3;
    Xgl_char_encoding         savedStextCharEncoding;
    float                     savedStextCharExpansionFactor;
    float                     savedStextCharHeight;
    float                     savedStextCharSlantAngle;
    float                     savedStextCharSpacing;
    Xgl_pt_f2d		      savedStextCharUpVector;
    Xgl_stext_align_horiz     savedStextAlignHoriz;
    Xgl_stext_align_vert      savedStextAlignVert;
    Xgl_stext_path            savedStextPath;
    Xgl_stext_precision       savedStextPrecision;
    Xgl_usgn32		      savedModelClipPlaneNum;
    
  public:
    XglGcachePrimText(XglGcache* gc) : XglGcachePrimPtList(gc) {};
    
    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);

    void    cache(XglContext* ctx,
		  void* str,
		  Xgl_pt_f3d* spot,
		  Xgl_pt_f3d dir[]);
    
    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);
};


#endif  /* _XGLI_GCACHEPRIMTEXT_H */
