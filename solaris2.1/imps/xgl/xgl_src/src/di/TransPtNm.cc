/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransPtNm.cc	1.9	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include <math.h>


// transform a point. Input point type can be f3d or f3h, 
// output point type can be f3d or f3h. It has the following 4 cases.
//
// 1. if both in and out are 3d points, w is ignored.
// 2. if in is 3d, out is 4d, use w = 1 for in point.
// 3. if both in and out are 4d points, w is used.
// 4. if in is 4d, out is 3d, don't compute out's w. This case occurs when
//     we first tranfrom non-rational (3d) points from MC to CC, resulting in 4d
//     point. Then we need to transform that 4d point from CC back to LC, which
//     should be 3d point. So we don't compute w, because it should be 1 anyway.
// 5. if in is 2d, out is 2d
// 6. if in is 2h, out is 2h

void XglTransform::transPt(const Xgli_pt* src, Xgli_pt* dest)
{

    Xgl_pt_f3d *sptr;
    Xgl_pt_f3d *dptr;
    Xgl_pt_f2d *sptr2;
    Xgl_pt_f2d *dptr2;
    float fx, fy, fz, fw;
    Xgl_boolean is_3d = FALSE;
    const Xgli_matrix_f4x4* m;
    const Xgli_matrix_f3x3* m2;

    if(src->pt_type == XGL_PT_F3D) {
	sptr = src->pt.f3d;
	is_3d = TRUE;
    }
    else if(src->pt_type == XGL_PT_F3H) {
	sptr = (Xgl_pt_f3d*)src->pt.f3h;
	is_3d = TRUE;
    }
    else if(src->pt_type == XGL_PT_F2D)
	sptr2 = src->pt.f2d;
    else if(src->pt_type == XGL_PT_F2H)
	sptr2 = (Xgl_pt_f2d*)src->pt.f2h;

    if(dest->pt_type == XGL_PT_F3D)
	dptr = dest->pt.f3d;
    else if(dest->pt_type == XGL_PT_F3H)
	dptr = (Xgl_pt_f3d*)dest->pt.f3h;
    else if(dest->pt_type == XGL_PT_F2D)
	dptr2 = dest->pt.f2d;
    else if(dest->pt_type == XGL_PT_F2H)
	dptr2 = (Xgl_pt_f2d*)dest->pt.f2h;

    if(is_3d) {
	m = (const Xgli_matrix_f4x4*) getMatrixFloat();
    }
    else {
	m2 = (const Xgli_matrix_f3x3*) getMatrixFloat();
    }

    Xgl_trans_group grp = getMemberRecord();

    if(grp & XGL_TRANS_GROUP_IDENTITY) {
	if(is_3d){
	    dptr->x = sptr->x;
	    dptr->y = sptr->y;
	    dptr->z = sptr->z;
	    if(dest->pt_type == XGL_PT_F3H) {
	        if(src->pt_type == XGL_PT_F3H)
	            ((Xgl_pt_f3h*)dptr)->w = ((Xgl_pt_f3h*)sptr)->w;
	        else
	            ((Xgl_pt_f3h*)dptr)->w = 1.0;
	    }
	}
	else{ 
            dptr2->x = sptr2->x;
            dptr2->y = sptr2->y;
	    if(dest->pt_type == XGL_PT_F2H) 
	        ((Xgl_pt_f2h*)dptr2)->w = ((Xgl_pt_f2h*)sptr2)->w;
	}
    }
    else {
	if(is_3d) {
            fx = sptr->x; 
            fy = sptr->y; 
            fz = sptr->z; 
 
            if(src->pt_type == XGL_PT_F3H && dest->pt_type == XGL_PT_F3H) 
                fw = ((Xgl_pt_f3h*)sptr)->w; 
            else    
                fw = 1.0; 
            dptr->x = fx * (*m)[0][0] + fy * (*m)[1][0] +
                fz * (*m)[2][0] + fw * (*m)[3][0];
            dptr->y = fx * (*m)[0][1] + fy * (*m)[1][1] +
                fz * (*m)[2][1] + fw * (*m)[3][1];
            dptr->z = fx * (*m)[0][2] + fy * (*m)[1][2] +
                fz * (*m)[2][2] + fw * (*m)[3][2];
            if(dest->pt_type == XGL_PT_F3H)
              ((Xgl_pt_f3h*)dptr)->w = fx * (*m)[0][3] + fy * (*m)[1][3] +
                    fz * (*m)[2][3] + fw * (*m)[3][3];
	}
	else {
            fx = sptr2->x;
            fy = sptr2->y;
            if(dest->pt_type == XGL_PT_F2H)
              fw = ((Xgl_pt_f2h*)sptr2)->w;
	    else
	      fw = 1.0;
            dptr2->x = fx * (*m2)[0][0] + fy * (*m2)[1][0] + fw * (*m2)[2][0];
            dptr2->y = fx * (*m2)[0][1] + fy * (*m2)[1][1] + fw * (*m2)[2][1];
            if(dest->pt_type == XGL_PT_F2H)
              ((Xgl_pt_f2h*)dptr2)->w = fx * (*m2)[0][2] + fy * (*m2)[1][2] +
                    fw * (*m2)[2][2];
	}
    }
}

// Transform a point list. It is optimized if M is identity, translation, scale
//     and window(translation and scale)

void XglTransform::transPtList(const Xgli_pt_list* src, 
				     Xgli_pt_list* dest)
{
    int offset;

    register float fw, fx, fy, fz;
    Xgl_usgn32 i = src->num_pts;
    Xgl_trans_group grp = getMemberRecord();
    Xgl_boolean is_3d = FALSE;
    const Xgli_matrix_f4x4* m;
    const Xgli_matrix_f3x3* m2;

    if(src->pt_type == XGL_PT_F3D || src->pt_type == XGL_PT_F3H) {
	is_3d = TRUE;
        m = (const Xgli_matrix_f4x4*) getMatrixFloat();
    }
    else
	m2 = (const Xgli_matrix_f3x3*) getMatrixFloat();

    if(grp & XGL_TRANS_GROUP_IDENTITY) {
	if(!is_3d) {
	    if(src->pt_type == XGL_PT_F2D) {
                Xgl_pt_f2d *sptr = src->pt.f2d;
                Xgl_pt_f2d *dptr = dest->pt.f2d;
                while(i--) {
                    dptr->x = sptr->x;
                    dptr++->y = sptr++->y;
                }
	    }
	    else {
                Xgl_pt_f2h *sptr = src->pt.f2h;
                Xgl_pt_f2h *dptr = dest->pt.f2h;
                while(i--) {
                    dptr->x = sptr->x;
                    dptr->y = sptr->y;
                    dptr++->w = sptr++->w;
                }
	    }
	}
	else if(dest->pt_type == XGL_PT_F3H && src->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3h *sptr = src->pt.f3h;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
	    while(i--) {
	        dptr->x = sptr->x;
	        dptr->y = sptr->y;
	        dptr->z = sptr->z;
	        dptr++->w = sptr++->w;
	    }
	}
	else if(dest->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3d *sptr = src->pt.f3d;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
	    while(i--) {
	        dptr->x = sptr->x;
	        dptr->y = sptr->y;
	        dptr->z = sptr++->z;
	        dptr++->w = 1.0;
	    }
	}
	else {
            Xgl_pt_f3d *dptr = dest->pt.f3d;
	    Xgl_pt_f3d *sptr;
    	    if(src->pt_type == XGL_PT_F3H) {
                sptr = (Xgl_pt_f3d*)src->pt.f3h;
		offset = sizeof(Xgl_pt_f3h);
	    }
	    else {
                sptr = src->pt.f3d;
		offset = sizeof(Xgl_pt_f3d);
	    }
            while(i--) {
                dptr->x = sptr->x;
                dptr->y = sptr->y;
                dptr++->z = sptr->z;
                sptr = (Xgl_pt_f3d*)((char*)sptr + offset);
            }
	}
    }
    else if(grp & XGL_TRANS_GROUP_TRANSLATION) {
        if(!is_3d) {
            if(src->pt_type == XGL_PT_F2D) {
                Xgl_pt_f2d *sptr = src->pt.f2d;
                Xgl_pt_f2d *dptr = dest->pt.f2d;
                while(i--) {
                    dptr->x = sptr->x + (*m2)[2][0];
                    dptr++->y = sptr++->y + (*m2)[2][1];
                }
            }    
            else {
                Xgl_pt_f2h *sptr = src->pt.f2h;
                Xgl_pt_f2h *dptr = dest->pt.f2h;
                while(i--) {
                    fw = sptr->w; 
  
                    dptr->x = sptr->x + fw * (*m2)[2][0]; 
                    dptr->y = sptr++->y + fw * (*m2)[2][1]; 
                    dptr++->w = fw * (*m2)[2][2]; 
                }
            }                           
        }
        else if(dest->pt_type == XGL_PT_F3H && src->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3h *sptr = src->pt.f3h;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
                fw = sptr->w;

                dptr->x = sptr->x + fw * (*m)[3][0];
                dptr->y = sptr->y + fw * (*m)[3][1];
                dptr->z = sptr++->z + fw * (*m)[3][2];
                dptr++->w = fw * (*m)[3][3];
            }
	}
        else if(dest->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3d *sptr = src->pt.f3d;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
                dptr->x = sptr->x + (*m)[3][0];
                dptr->y = sptr->y + (*m)[3][1];
                dptr->z = sptr++->z + (*m)[3][2];
                dptr++->w = (*m)[3][3];
            }
	}
        else {
            Xgl_pt_f3d *dptr = dest->pt.f3d;
	    Xgl_pt_f3d *sptr;
    	    if(src->pt_type == XGL_PT_F3H) {
                sptr = (Xgl_pt_f3d*)src->pt.f3h;
		offset = sizeof(Xgl_pt_f3h);
	    }
	    else {
                sptr = src->pt.f3d;
		offset = sizeof(Xgl_pt_f3d);
	    }
            while(i--) { 
                dptr->x = sptr->x + (*m)[3][0]; 
                dptr->y = sptr->y + (*m)[3][1]; 
                dptr++->z = sptr->z + (*m)[3][2]; 
                sptr = (Xgl_pt_f3d*)((char*)sptr + offset);
            } 
	}
    }
    else if(grp & XGL_TRANS_GROUP_SCALE) {
        if(!is_3d) {
            if(src->pt_type == XGL_PT_F2D) {
                Xgl_pt_f2d *sptr = src->pt.f2d;
                Xgl_pt_f2d *dptr = dest->pt.f2d;
                while(i--) {
                    dptr->x = sptr->x * (*m2)[0][0];
                    dptr++->y = sptr++->y * (*m2)[1][1];
                }
            }    
            else {
                Xgl_pt_f2h *sptr = src->pt.f2h;
                Xgl_pt_f2h *dptr = dest->pt.f2h;
                while(i--) {
                    dptr->x = sptr->x * (*m2)[0][0];
                    dptr->y = sptr->y * (*m2)[1][1];
                    dptr++->w = sptr++->w;
                }
            }                           
        }
        else if(dest->pt_type == XGL_PT_F3H && src->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3h *sptr = src->pt.f3h;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
                dptr->x = sptr->x * (*m)[0][0];
                dptr->y = sptr->y * (*m)[1][1];
                dptr->z = sptr->z * (*m)[2][2];
                dptr++->w = sptr++->w;
            }
	}
        else if(dest->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3d *sptr = src->pt.f3d;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
                dptr->x = sptr->x * (*m)[0][0];
                dptr->y = sptr->y * (*m)[1][1];
                dptr->z = sptr++->z * (*m)[2][2];
                dptr++->w = 1.0;
            }
	}
        else {
            Xgl_pt_f3d *dptr = dest->pt.f3d;
            Xgl_pt_f3d *sptr;
            if(src->pt_type == XGL_PT_F3H) {
                sptr = (Xgl_pt_f3d*)src->pt.f3h;
                offset = sizeof(Xgl_pt_f3h);
            }
            else {
                sptr = src->pt.f3d;
                offset = sizeof(Xgl_pt_f3d);
            }
            while(i--) { 
                dptr->x = sptr->x * (*m)[0][0];
                dptr->y = sptr->y * (*m)[1][1]; 
                dptr++->z = sptr->z * (*m)[2][2];
                sptr = (Xgl_pt_f3d*)((char*)sptr + offset); 
            } 
	}
    }
    else if(grp & XGL_TRANS_GROUP_WINDOW) {
        if(!is_3d) {
            if(src->pt_type == XGL_PT_F2D) {
                Xgl_pt_f2d *sptr = src->pt.f2d;
                Xgl_pt_f2d *dptr = dest->pt.f2d;
                while(i--) {
                    dptr->x = sptr->x * (*m2)[0][0] + (*m2)[2][0];
                    dptr++->y = sptr++->y * (*m2)[1][1] + (*m2)[2][1];
                }
            }    
            else {
                Xgl_pt_f2h *sptr = src->pt.f2h;
                Xgl_pt_f2h *dptr = dest->pt.f2h;
                while(i--) {
		    fw = sptr->w;
                    dptr->x = sptr->x * (*m2)[0][0] + fw * (*m2)[2][0];
                    dptr->y = sptr->y * (*m2)[1][1] + fw * (*m2)[2][1];
                    dptr++->w = sptr->x * (*m2)[0][2] + sptr++->y * (*m2)[1][2] +
                                fw * (*m2)[2][2];
                }
            }                           
        }
        else if(dest->pt_type == XGL_PT_F3H && src->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3h *sptr = src->pt.f3h;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
		fw = sptr->w;
                dptr->x = sptr->x * (*m)[0][0] + fw * (*m)[3][0];
                dptr->y = sptr->y * (*m)[1][1] + fw * (*m)[3][1];
                dptr->z = sptr->z * (*m)[2][2] + fw * (*m)[3][2];
                dptr++->w = sptr->x * (*m)[0][3] + sptr->y * (*m)[1][3] +
                      sptr++->z * (*m)[2][3] + fw * (*m)[3][3];
            }
	}
        else if(dest->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3d *sptr = src->pt.f3d;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
                dptr->x = sptr->x * (*m)[0][0] + (*m)[3][0];
                dptr->y = sptr->y * (*m)[1][1] + (*m)[3][1];
                dptr->z = sptr->z * (*m)[2][2] + (*m)[3][2];
                dptr++->w = sptr->x * (*m)[0][3] + sptr->y * (*m)[1][3] +
                      sptr++->z * (*m)[2][3] + (*m)[3][3];
            }
	}
        else {
	    Xgl_pt_f3d *dptr = dest->pt.f3d;
            Xgl_pt_f3d *sptr;
            if(src->pt_type == XGL_PT_F3H) {
                sptr = (Xgl_pt_f3d*)src->pt.f3h;
                offset = sizeof(Xgl_pt_f3h);
            }
            else {
                sptr = src->pt.f3d;
                offset = sizeof(Xgl_pt_f3d);
            }
            while(i--) { 
                dptr->x = sptr->x * (*m)[0][0] + (*m)[3][0];
                dptr->y = sptr->y * (*m)[1][1] + (*m)[3][1]; 
                dptr++->z = sptr->z * (*m)[2][2] + (*m)[3][2];
                sptr = (Xgl_pt_f3d*)((char*)sptr + offset); 
            } 
	}
    }
    else {
        if(!is_3d) {
            if(src->pt_type == XGL_PT_F2D) {
                Xgl_pt_f2d *sptr = src->pt.f2d;
                Xgl_pt_f2d *dptr = dest->pt.f2d;
                while(i--) {
                    dptr->x = sptr->x * (*m2)[0][0] + sptr->y * (*m2)[1][0] + 
			      (*m2)[2][0];
                    dptr++->y = sptr->x * (*m2)[0][1] + sptr++->y * (*m2)[1][1] +
				(*m2)[2][1];
                }
            }    
            else {
                Xgl_pt_f2h *sptr = src->pt.f2h;
                Xgl_pt_f2h *dptr = dest->pt.f2h;
                while(i--) {
                    fx = sptr->x; 
                    fy = sptr->y; 
                    fw = sptr++->w; 
                    dptr->x = fx * (*m2)[0][0] + fy * (*m2)[1][0] +
                              fw * (*m2)[2][0];
                    dptr->y = fx * (*m2)[0][1] + fy * (*m2)[1][1] +
                              fw * (*m2)[2][1];   
                    dptr++->w = fx * (*m2)[0][2] + fy * (*m2)[1][2] +
                  		fw * (*m2)[2][2];
                }
            }                           
        }
        else if(dest->pt_type == XGL_PT_F3H && src->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3h *sptr = src->pt.f3h;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
                fx = sptr->x;
                fy = sptr->y;
                fz = sptr->z;
                fw = sptr++->w;
                dptr->x = fx * (*m)[0][0] + fy * (*m)[1][0] +
                  fz * (*m)[2][0] + fw * (*m)[3][0];
                dptr->y = fx * (*m)[0][1] + fy * (*m)[1][1] +
                  fz * (*m)[2][1] + fw * (*m)[3][1];
                dptr->z = fx * (*m)[0][2] + fy * (*m)[1][2] +
                  fz * (*m)[2][2] + fw * (*m)[3][2];
                dptr++->w = fx * (*m)[0][3] + fy * (*m)[1][3] +
                  fz * (*m)[2][3] + fw * (*m)[3][3];
            }
	}
        else if(dest->pt_type == XGL_PT_F3H) {
            Xgl_pt_f3d *sptr = src->pt.f3d;
            Xgl_pt_f3h *dptr = dest->pt.f3h;
            while(i--) {
                fx = sptr->x;
                fy = sptr->y;
                fz = sptr++->z;
                dptr->x = fx * (*m)[0][0] + fy * (*m)[1][0] +
                  fz * (*m)[2][0] + (*m)[3][0];
                dptr->y = fx * (*m)[0][1] + fy * (*m)[1][1] +
                  fz * (*m)[2][1] + (*m)[3][1];
                dptr->z = fx * (*m)[0][2] + fy * (*m)[1][2] +
                  fz * (*m)[2][2] + (*m)[3][2];
                dptr++->w = fx * (*m)[0][3] + fy * (*m)[1][3] +
                  fz * (*m)[2][3] + (*m)[3][3];
            }
	}
        else {
            Xgl_pt_f3d *dptr = dest->pt.f3d;
            Xgl_pt_f3d *sptr;
            if(src->pt_type == XGL_PT_F3H) {
                sptr = (Xgl_pt_f3d*)src->pt.f3h;
                offset = sizeof(Xgl_pt_f3h);
            }
            else {
                sptr = src->pt.f3d;
                offset = sizeof(Xgl_pt_f3d);
            }
            while(i--) { 
                fx = sptr->x; 
                fy = sptr->y;
                fz = sptr->z; 
                sptr = (Xgl_pt_f3d*)((char*)sptr + offset); 
  
                dptr->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
                  fz * (*m)[2][0] + (*m)[3][0]; 
                dptr->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
                  fz * (*m)[2][1] + (*m)[3][1]; 
                dptr++->z = fx * (*m)[0][2] + fy * (*m)[1][2] + 
                  fz * (*m)[2][2] + (*m)[3][2]; 
            } 
	}
    }
}

// Transform a normal. 
// The weights and translation factors of M are ignored. 

void XglTransform::transNormal(const Xgl_pt_f3d* src, Xgl_pt_f3d* dest)
{
    const Xgli_matrix_f4x4* m;
    float fx = src->x;
    float fy = src->y;
    float fz = src->z;

    m = (const Xgli_matrix_f4x4*) getMatrixFloat();

    dest->x = (*m)[0][0] * fx + (*m)[0][1] * fy+ (*m)[0][2] * fz;
    dest->y = (*m)[1][0] * fx + (*m)[1][1] * fy+ (*m)[1][2] * fz;
    dest->z = (*m)[2][0] * fx + (*m)[2][1] * fy+ (*m)[2][2] * fz;
}


// Transform a unit normal and return a unit normal. 
// The weights and translation factors of M are ignored. 

void XglTransform::transUnitNormal(const Xgl_pt_f3d* src, 
					 Xgl_pt_f3d* dest)
{
    const Xgli_matrix_f4x4* m;
    float fx = src->x;
    float fy = src->y;
    float fz = src->z;

    m = (const Xgli_matrix_f4x4*) getMatrixFloat();

    dest->x = (*m)[0][0] * fx + (*m)[0][1] * fy+ (*m)[0][2] * fz;
    dest->y = (*m)[1][0] * fx + (*m)[1][1] * fy+ (*m)[1][2] * fz;
    dest->z = (*m)[2][0] * fx + (*m)[2][1] * fy+ (*m)[2][2] * fz;

    if (!(memberRecord & XGL_TRANS_GROUP_LENGTH_PRESERV)) {
	if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
	    dest->x /= isotropicScale;
	    dest->y /= isotropicScale;
	    dest->z /= isotropicScale;
	}
	else {
	    float length;
	    length = sqrt (fx * fx + fy * fy + fz * fz);
	    dest->x /= length;
	    dest->y /= length;
	    dest->z /= length;
	}
    }
}


// Transform a unit normal and return a unit normal. 
// The weights and translation factors of M are ignored. 

void XglTransform::transUnitNormalDouble(const Xgl_pt_d3d* src, 
					       Xgl_pt_d3d* dest)
{
    const Xgli_matrix_d4x4* m;
    double fx = src->x;
    double fy = src->y;
    double fz = src->z;

    m = (const Xgli_matrix_d4x4*) getMatrixDouble();

    dest->x = (*m)[0][0] * fx + (*m)[0][1] * fy+ (*m)[0][2] * fz;
    dest->y = (*m)[1][0] * fx + (*m)[1][1] * fy+ (*m)[1][2] * fz;
    dest->z = (*m)[2][0] * fx + (*m)[2][1] * fy+ (*m)[2][2] * fz;

    if (!(memberRecord & XGL_TRANS_GROUP_LENGTH_PRESERV)) {
	if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
	    dest->x /= isotropicScale;
	    dest->y /= isotropicScale;
	    dest->z /= isotropicScale;
	}
	else {
	    double length;
	    length = sqrt (fx * fx + fy * fy + fz * fz);
	    dest->x /= length;
	    dest->y /= length;
	    dest->z /= length;
	}
    }
}
