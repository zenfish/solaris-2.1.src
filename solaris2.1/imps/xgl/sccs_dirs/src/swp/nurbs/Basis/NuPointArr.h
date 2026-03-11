/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPOINTARR_H
#define _XGLI_NUPOINTARR_H

#pragma ident	"@(#)NuPointArr.h	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPointArr.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 12:52:20 1992 by Srikanth Subramaniam
 * Last Modified: Fri Mar 13 12:29:23 1992 by Srikanth Subramaniam
 *
 * An array of control points
 *
 * XglArr ---> XglNuPointArr
 *
 * The array is actually stored as an array of floats. For example, if the
 * points are 2D non-rational, they are stored as [xyxy...]. While cycling 
 * the points in the array, the correct offset is applied.
 *
 * The XglNuPointArr also maintains a point dimension and rationality.
 * Before performing any operations on individual points, it sets the global
 * XglNuPoint rationality and dimension to these.
 *
 ************************************************************************/


#include "Arr.h"
#include "NuPoint.h"
#include "NuError.h"
class XglNuPtF3dArr;



class XglNuPointArr : public XglArr {

  public:

   // Ctrs
   
    XglNuPointArr ();
    XglNuPointArr ( const int pt_dim, const Xgl_nu_rat pt_rat,
		   XglNuPoint *points, int dim_i, int dim_j=1 );
    XglNuPointArr (const XglNuPointArr& other);

    XglNuPointArr (const int pt_dim, const Xgl_nu_rat pt_rat,
		   float *coords, int dim_i, int dim_j=1);

    void set_dim (int pt_dim, Xgl_nu_rat pt_rat, int dim_i, int dim_j=1,
		  Xgl_boolean do_copy = FALSE);

    virtual ~XglNuPointArr();

    XglNuPointArr& operator= (const XglNuPointArr& other);
    void set_points (XglNuPointArr& points) { (*this) = points; }

    ARRAY_MEMBER_FUNCTIONS (XglNuPointArr, XglNuPoint)
    
#ifdef XGL_DBG_NURBS
    // write in sof format
    void sof_write (ofstream&);

    friend ostream& operator<< ( ostream&, XglNuPointArr& );
#endif /* XGL_DBG_NURBS */
    
    // Inquire and set rationality and dimension
    int inq_pt_dim () { return pt_dim; };
    Xgl_nu_rat inq_rat () { return rat; };
    void set_pt_dim (int pt_dim1) { pt_dim = pt_dim1; };
    void set_rat (Xgl_nu_rat rat1) { rat = rat1; };

    // Set the global XglNuPoint dim and Xgl_nu_rat
    void set_pt_dim_rat ()
	{ XglNuPoint::set_pt_dim_rat (inq_pt_dim(), inq_rat()); }
    

    // Check the sign of rational weights
    void check_sign_weights (Xgl_nu_error_enum err);

    
  protected:

    int pt_dim;		// dimension of the points in the array
    Xgl_nu_rat rat;		// their rationality

};


#endif  /* _XGLI_NUPOINTARR_H */
