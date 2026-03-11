/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_TRANSFORM_H
#define _XGLI_TRANSFORM_H

#pragma ident	"@(#)Transform.h	1.29	92/10/23 SMI"

#include "xgl/xgl.h"
#include "xgli/Object.h"

class XglSysState;

#ifdef XGL_INTERNAL
    //
    // Matrices for internal use only
    //
    typedef Xgl_sgn32  Xgli_matrix_i3x3 [3][3];	// 3x3 single-precision matrix
    typedef Xgl_sgn32  Xgli_matrix_i4x4 [4][4];	// 4x4 single-precision matrix
    typedef float      Xgli_matrix_f3x3 [3][3];	// 3x3 single-precision matrix
    typedef float      Xgli_matrix_f4x4 [4][4];	// 4x4 single-precision matrix
    typedef double     Xgli_matrix_d3x3 [3][3];	// 3x3 double-precision matrix
    typedef double     Xgli_matrix_d4x4 [4][4];	// 4x4 double-precision matrix

//
// Transform flags
//
typedef Xgl_usgn32	Xgli_trans_flags;

// Notify users when transform has been modified
const Xgli_trans_flags	XGLI_TRANS_NOTIFY_USERS		=  0x01;

// Transform is read-only at interface level
const Xgli_trans_flags	XGLI_TRANS_READ_ONLY		=  0x02;

// Transform's inverse is valid
const Xgli_trans_flags	XGLI_TRANS_INVERSE_VALID	=  0x04;

// Transform has no inverse
const Xgli_trans_flags	XGLI_TRANS_SINGULAR		=  0x08;

// Transform's external matrices are valid
const Xgli_trans_flags	XGLI_TRANS_EXTERN_MATRIX_VALID	=  0x10;

// Transform's external matrices are valid
const Xgli_trans_flags	XGLI_TRANS_MATRIX_NORM_VALID	=  0x20;


typedef union {
    Xgl_pt_f2d          *f2d;
    Xgl_pt_f2h          *f2h;
    Xgl_pt_f3d          *f3d;
    Xgl_pt_f3h          *f3h;
} Xgli_pt_position;

typedef struct {
    Xgl_pt_type          pt_type;        /* Type of point */
    Xgli_pt_position     pt;             /* Union of pointers to one point */
} Xgli_pt;

typedef struct {
    Xgl_pt_type          pt_type;        /* Type of point */
    Xgl_usgn32           num_pts;        /* num of point */
    Xgli_pt_position     pt;             /* Union of pointers to one point */
} Xgli_pt_list;

#endif  // XGL_INTERNAL


/****
 *
 * XglTransform is the C++ class that implements the API XGL_TRANS class.
 * It is a leaf node in the class hierarchy.
 *
 * XglTransform represents 2D and 3D transformations.  It maintains a
 * matrix and some additional data as well as transform utilities for 
 * operating on this data.
 *
 ***/

class XglTransform : public XglObject {
    friend class	XglSysState;

public:
  //
  // External Functions: Map to API
  //
  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    Xgl_data_type	getDataType () const;
    Xgl_trans_dimension	getDimension () const;

    void		setDataType (const Xgl_data_type);
    void		setDimension (const Xgl_trans_dimension);

    void		copy (const XglTransform* src);
    void		identity ();
    XglTransform*	invert (XglTransform* src);
    void		multiply (const XglTransform* left_src,
                		  const XglTransform* right_src);
    void		point (Xgl_pt* point);
    void		pointList (const Xgl_pt_list*	src_pt_list,
				   void*		dest_pts);
    void		print ();
    void		read (void* dest_matrix);
    void		rotate (const double		angle,
				const Xgl_axis&		axis,
				const Xgl_trans_update&	update);
    void		scale (const Xgl_pt*		scale_factors,
			       const Xgl_trans_update&	update);
    void		translate (const Xgl_pt*		offset,
				   const Xgl_trans_update&	update);
    void		transpose (const XglTransform*		src);
    void		writeSpecific (const void*		src_matrix,
				       const Xgl_trans_member	memberships);
  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_INTERNAL
  //
  // Internal type definitions 
  //

  //
  // Internal Functions
  //
    Xgli_trans_flags	getFlag () const;
    Xgl_trans_group	getMemberRecord () const;
    double		getIsotropicScale () const;
    const float*	getMatrix ();
    const float*	getMatrixFloat ();
    const double*	getMatrixDouble () const;
    const Xgl_sgn32*	getMatrixInt ();
    double		getNorm();
    double		getNormInverse();
    void		copyConvert ();

    void		transPt(const Xgli_pt*, Xgli_pt*);
    void		transPtList(const Xgli_pt_list*, Xgli_pt_list*);
    void		transNormal(const Xgl_pt_f3d*, Xgl_pt_f3d*);
    void		transUnitNormal(const Xgl_pt_f3d*, Xgl_pt_f3d*);
    void		transUnitNormalDouble(const Xgl_pt_d3d*, Xgl_pt_d3d*);

#endif  // XGL_INTERNAL

#ifdef	XGL_CORE

    // Use setFlag with great caution!
    //
    void		setFlag (Xgli_trans_flags new_flag);

    // Functions for allowing changes to read-only transforms
    //
    void		disableReadOnly (Xgli_trans_flags& flag_save);
    void		restoreReadOnly (const Xgli_trans_flags flag_save);

    // Functions for initializing flags in transforms
    //
    void		setReadOnly ();
    void		clearNotifyUsers ();

#endif  // XGL_CORE

private:
    XglTransform(XglSysState*);
    virtual ~XglTransform();

  //
  // Attributes
  //
    Xgl_data_type	dataType;
    Xgl_trans_dimension	dimension;

  //
  // Cached Data
  //
    // General flags:  Useful bits of information and some control state.
    //
    Xgli_trans_flags	flag;

    // Membership record to matrix groups:  Each bit corresponds to a group
    // in the formal sense as defined by group theory.  Each group has special 
    // properties.  XGL takes advantage of these for more efficient operations 
    // including inversion, multiplication of two matrices, multiplication 
    // of a matrix by points, and multiplication of a matrix by normal vectors.
    // For more information, see this paper:
    //      Kevin Wu, "Fast Matrix Inversion", in Graphics Gems II, 
    //      Jim Arvo, ed., Academic Press, 1991, pp. 342-350.
    //
    Xgl_trans_group	memberRecord;

    // Isotropic scale factor:  This is the norm of the matrix when
    // XGL_TRANS_GROUP_ANGLE_PRESERV is set in "memberRecord".  Otherwise,
    // the value is undefined.
    //
    double		isotropicScale;

    // Transform's matrix:  For 2D, this points to Xgli_matrix_d3x3.  For 3D,
    // this points to Xgli_matrix_d4x4.  This is the internal representation
    // of the matrix because double-precession floating point is required
    // to reduce roundoff errors that accumulate quickly with matrix multi-
    // plication and inversion.
    //
    double*		matrix;

    // Inverse of transform's matrix:  For 2D, this points to Xgli_matrix_d3x3.
    // For 3D, this points to Xgli_matrix_d4x4.  The value is valid only when
    // XGLI_TRANS_INVERSE_VALID is set in "flag".  It may be NULL if it has
    // not been used yet.
    //
    double*		inverseDouble;

    // Transform's matrix in single-precision floating point.  For 2D, this
    // points to Xgli_matrix_f3x3.  For 3D, this points to Xgli_matrix_f4x4.
    // Most pipelines can only handle single-precision floating-point data
    // this is always allocated, although Transforms created by the application
    // may not use it.
    //
    float*		matrixFloat;

    // Integer matrix:  This is allocated only when "dataType" is 
    // XGL_DATA_INT.  For 2D, this points to Xgli_matrix_i3x3.  For 3D, 
    // int is not supported.  The internal matrix operations
    // are done in double, then converted to int and stored here.  
    // Multiplication of points by an int matrix should be done with this 
    // auxiliary matrix.
    //
    Xgl_sgn32*		matrixInt;

    // Matrix norm:  This is defined as the square root of the largest
    // eigenvalue of (M)(M^T), where M is the matrix and M^T is the
    // transpose of the matrix.  The norm is a measure of the maximum
    // amount that a matrix scales points.
    //
    double		norm;

    // Inverse of matrix norm: 1.0 / norm
    //
    double		normInverse;


#ifdef XGL_INTERNAL

    double evalNorm();

#endif  // XGL_INTERNAL

#ifdef XGL_CORE

  //
  // Internal Functions
  //
    double* getInverseDouble ();
    void pointListI2d (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListI2h (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListF2d (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListF2h (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListF3d (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListF3h (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListD2d (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListD2h (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListD3d (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    void pointListD3h (const Xgl_pt_list*  src_pt_list,
			     void*	   dest_pts,
		       const Xgl_usgn32    size);
    const Xgl_pt* floatPoint (const Xgl_pt* pt_in, 
			      double& fx, double& fy, double& fz);
    Xgl_boolean luDecomposition (double**	matrix0, 
				 Xgl_usgn32	dimen, 
				 Xgl_usgn32	row_perm[],
				 Xgl_sgn32*	even_row_xchg);
    void luBacksubstitution (double**		matrix,
			     Xgl_usgn32		dimen,
			     Xgl_usgn32		row_perm[],
			     double		col_vec[]);
#ifndef	XGLI_GENERAL_INVERSE_D4X4
    Xgl_boolean luDecompositionD4x4 (Xgli_matrix_d4x4	matrix0, 
				     Xgl_usgn32		row_perm[4],
				     Xgl_sgn32*		even_row_xchg);
    void luBacksubstitutionD4x4 (Xgli_matrix_d4x4	matrix1,
				 Xgl_usgn32		row_perm[4],
				 Xgli_matrix_d4x4	matrix2);
#endif  // XGLI_GENERAL_INVERSE_D4X4

#ifndef XGLI_GENERAL_INVERSE_D3X3
    Xgl_boolean luDecompositionD3x3 (Xgli_matrix_d3x3	matrix0, 
				     Xgl_usgn32		row_perm[3],
				     Xgl_sgn32*		even_row_xchg);
    void luBacksubstitutionD3x3 (Xgli_matrix_d3x3	matrix1,
				 Xgl_usgn32		row_perm[3],
				 Xgli_matrix_d3x3	matrix2);
#endif  // XGLI_GENERAL_INVERSE_D3X3

#ifdef	XGLI_SPECIAL_INVERSE_D3X3
    Xgl_boolean luDecompositionSpecD3x3 (Xgli_matrix_d4x4	matrix0,
					 Xgl_usgn32		row_perm[4],
					 Xgl_sgn32*		even_row_xchg);
    void luBacksubstitutionSpecD3x3 (Xgli_matrix_d4x4		matrix1,
				     Xgl_usgn32			row_perm[4],
				     Xgli_matrix_d4x4		matrix2);
#endif  // XGLI_SPECIAL_INVERSE_D3X3

#endif  // XGL_CORE

private:
    // XglTransform is a leaf node; do not need to reserve space for
    // possible future addition of features and preservation of forward
    // link compatibility:
    //
    // void* transformReserved;
};



//
// External Functions: Map to API
//
inline Xgl_data_type XglTransform::getDataType() const
{
    TRACE("XglTransform::getDataType");

    return dataType;
}


inline Xgl_trans_dimension XglTransform::getDimension () const
{
    TRACE("XglTransform::getDimension");

    return dimension;
}


//
// Internal Functions
//

#ifdef XGL_INTERNAL

inline Xgli_trans_flags XglTransform::getFlag () const 
{
    return flag; 
}

inline Xgl_trans_group XglTransform::getMemberRecord () const 
{
    return memberRecord; 
}

inline double XglTransform::getIsotropicScale () const 
{
    return isotropicScale; 
}

inline const float* XglTransform::getMatrix ()
{
    if (!(flag & XGLI_TRANS_EXTERN_MATRIX_VALID)) {
	copyConvert();
    }

    // Most devices can only handle single-precision floating point data
    // so getMatrix() returns this format.
    //
    return matrixFloat; 
}

inline const float* XglTransform::getMatrixFloat ()
{
    if (!(flag & XGLI_TRANS_EXTERN_MATRIX_VALID)) {
	copyConvert();
    }
    return matrixFloat; 
}

inline const double* XglTransform::getMatrixDouble () const
{
    return matrix; 
}

inline const Xgl_sgn32* XglTransform::getMatrixInt ()
{
    if ((dataType == XGL_DATA_INT) && 
	!(flag & XGLI_TRANS_EXTERN_MATRIX_VALID)) {
	copyConvert();
    }

    // Return NULL if data type is not int.
    //
    return matrixInt; 
}

inline double XglTransform::getNorm()
{
    if (!(flag & XGLI_TRANS_MATRIX_NORM_VALID)) {
	evalNorm();
	flag &= ~XGLI_TRANS_MATRIX_NORM_VALID;
    }
    return norm;
}

inline double XglTransform::getNormInverse()
{
    if (!(flag & XGLI_TRANS_MATRIX_NORM_VALID)) {
	evalNorm();
	flag &= ~XGLI_TRANS_MATRIX_NORM_VALID;
    }
    return normInverse;
}

#endif  // XGL_INTERNAL


#ifdef	XGL_CORE

inline void XglTransform::setFlag (Xgli_trans_flags new_flag) 
{
    flag = new_flag; 
}

inline void XglTransform::disableReadOnly (Xgli_trans_flags& flag_save)
{
    flag_save = getFlag() & XGLI_TRANS_READ_ONLY; 
    setFlag(getFlag() & ~XGLI_TRANS_READ_ONLY);
}

inline void XglTransform::restoreReadOnly (const Xgli_trans_flags flag_save)
{
    setFlag(getFlag() | flag_save);
}

inline double* XglTransform::getInverseDouble () 
{ 
    if (!inverseDouble) {
	if (dimension == XGL_TRANS_2D) {
	    inverseDouble = (double *) new Xgli_matrix_d3x3;
	}
	else {
	    inverseDouble = (double *) new Xgli_matrix_d4x4;
	}
    }
    return inverseDouble; 
}

inline void XglTransform::setReadOnly ()
{
    setFlag(getFlag() | XGLI_TRANS_READ_ONLY);
}

inline void XglTransform::clearNotifyUsers ()
{
    setFlag(getFlag() & ~XGLI_TRANS_NOTIFY_USERS);
}

#endif  // XGL_CORE

//
// Internal transform constants
//

#ifdef XGL_INTERNAL

//
// Maximum dimension of array that can be handled by LU decomposition.
// You can set this as large as you need.
//
const Xgl_usgn32	XGLI_MATRIX_MAX_DIMEN		= 8;

#endif  // XGL_INTERNAL

#ifdef XGL_CORE

//
// TODO: Change macros to inline functions or templates
//

//
// Internal macro for copying matrices.
//
#define XGLI_MATRIX_COPY(dest, src, num, type) \
do {					\
    register  type		*d;	\
    register  const type	*s;	\
    register  Xgl_usgn32	i;	\
    d = (type *) (dest);		\
    s = (const type *) (src);		\
    i = (num);				\
    while (i--) {			\
	*(d++) = *(s++);		\
    }					\
} while(0)

#endif  // XGL_CORE

#endif  // _XGLI_TRANSFORM_H
