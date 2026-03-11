/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ARRAY_H
#define _XGLI_ARRAY_H

#pragma ident	"@(#)Arr.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: Arr.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Sep 27 15:56:40 1992 by Greg Schechter
 * Last Modified: Wed Jan 29 11:53:34 1992 by Srikanth Subramaniam
 *
 *   The XglArr class introduces the concept of a semi-static array.
 * An instance of this class allocates no storage (unless the initial dims
 * are specified).  When a user of the class specifies the 
 * desired dimensions of the array (for either a one or a two dimensional
 * array), the class checks to see if the previous dimensions satisfy the
 * memory needs for this class, and if so the existing space is used.  If 
 * not, then new memory is allocated to accommodate this larger array.
 *				    
 *   Because the dimensions are stored in the class instance, two
 * dimensional arrays with varying dimensions may be used.  The () 
 * indexing operators take the element size and the current dimensions into
 * account when returning an element pointer. Index checking also catches
 * a lot of run-time errors.
 *
 *   Macros are provided to efficiently cycle thru the elements of an array
 *   Eg:
 *   XglIntArr ia;          // Declare an array of integers (XglIntArr derived)
 *   ia.set_dim (10,10);   // Set the 2D dimensions to 10 x 10.  
 *   FOR_ARRAY (ia)        // Set each element to 5
 *      ia() = 5;          // ia() refers to CURRENT element of array
 *   END_FOR_ARRAY
 *
 *   There are two places in which this mechanism is expected to be used.
 * One is to define static XglArr's in functions and re-dimension them as
 * needed.  The other is to define them as member data in classes (not
 * static), and have member functions redefine their dimensions as
 * appropriate.				    
 *
 * In case static arrays are declared in function bodies, the storage that
 * is dynamically allocated needs to be freed. Hence the XglArr class
 * maintains a list of these static instances, which is freed when the
 * application stops using these functions
 *
 ************************************************************************/
				    

#include "NuGeomUtil.h"

// Keeping a record of static instances of arrays

struct Xgl_arr_static {  

   class XglArr *array;
   Xgl_arr_static *next;
};

typedef int (*Xgl_nu_arr_compare) (const void *, const void *);



class XglArr {

  public:

    // constructors
   
    XglArr ();
    XglArr ( int element_size );
    XglArr (const XglArr& other);	    // Copy creator

				    // Copy from ordinary array
    XglArr ( char *elements, int element_size, 
	    int dim_i, int dim_j=1 );

    XglArr& operator= (const XglArr& other);

    virtual ~XglArr();


    // Clear (make all elements 0)

    void clear();


    // Change the arrays dimensions, if second dimension isn't specified,
    // treat as a one dimensional array.
    void set_dim(int element_size,
		 int dim_i, int dim_j = 1,
		 Xgl_boolean do_copy = FALSE);
    void free (); // Free up existing storage

    // XglArr access

    // access as one dimensional array
    char *operator() (int i);

    // access as two dimensional array
    char *operator() (int i, int j);

    // Get the current element 
    char *operator() ();

    // Start an iteration at a particular element
    void goto_first () { curr = store; }
    void goto_last ()  { curr = last; };
    void goto_elem (int i); 
    void goto_elem (int i, int j);

    
    // Get the first, last or all elements
    char *first_elem() { return store; }
    char *last_elem()  { return last; }
    char *dump()       { return store; }
    
    // Incr or decr current element
    void goto_next ()       { curr += el_size; }
    void goto_prev ()       { curr -= el_size; }
    

    // Copy portion of array from another (starting from current element
    // of each)
    void copy (XglArr& other, int num_elem);

    
    // Sort all elements of the array
    void sort (Xgl_nu_arr_compare compare_method); // compare method supplied
    virtual void sort();                           // compare method implicit
                                                   // in derived class
    
    // Inquire dimensions
    int inq_dim_i () { return i_dim; } 
    int inq_dim_j () { return j_dim; }
    int inq_dim ()   { return dim; }


    // static memory management
    static XglArr *static_add (XglArr *arr);
    static void static_delete ();
    static Xgl_arr_static *static_array_list;

    
  protected:

    int	     	    el_size;	    // Element size in terms of chars
    int      	    nchars;	    // Current storage (in chars)
    char    	   *store;	    // Actual storage
    int     	    i_dim, j_dim;   // Dimensions of array
    int             dim;            // Total dimension
    char           *curr;           // Current element in an iteration
    char           *last;           // Last element. Useful for range check
    
};



// Inline functions
				    
// Fast array access (no index checking)

// TODO: ifndef XGL_DBG_NURBS
// But keep index checking on until FCS at least.

// inline char *XglArr::operator() (int i)
//    { return store + i * el_size; }
// inline char *XglArr::operator() (int i, int j)
//    { return store + (i * j_dim + j) * el_size; }
// inline char *XglArr::operator() ()
//    { return curr; }				    

// TODO: endif XGL_DBG_NURBS

inline void XglArr::goto_elem (int i) { curr = (*this)(i); };
inline void XglArr::goto_elem (int i, int j) { curr = (*this)(i,j); };


				      
				      
//
// Sample derived class of an Array. Just use this macro, and add special
// member functions, if any. If the general member functions are different,
// make a copy of the following and modify
//
// NOTE: To avoid compiler warnings, we make it mandatory to define a
// virtual destructor for every derived class of XglArr. This should be done
// in a .cc file, even if it is a dummy one!
//

#define ARRAY_CONSTRUCTORS(XglSampleArr,Sample)                               \
									      \
      XglSampleArr() 							      \
	 : XglArr (sizeof(Sample)) {};					      \
      virtual ~XglSampleArr();                                                \
                                                                              \
      XglSampleArr (Sample *samples, int num)                                 \
         : XglArr ((char *)samples, sizeof(Sample), num) {};                  \
      									      \
      void set_dim (int dim_i, int dim_j = 1, Xgl_boolean do_copy = FALSE)    \
	 { XglArr::set_dim (sizeof (Sample), dim_i, dim_j, do_copy); };       \

	 
      
#define ARRAY_MEMBER_FUNCTIONS(XglSampleArr,Sample)                           \
									      \
      Sample& operator() ()						      \
        { return  * (Sample *) (*(XglArr *)this)(); }			      \
      									      \
      Sample& operator() (int i)					      \
        { return  * (Sample *) (*(XglArr *)this)(i); }			      \
									      \
      Sample& operator() (int i, int j)					      \
        { return  * (Sample *) (*(XglArr *)this)(i, j); }                     \
									      \
      Sample& first_elem()						      \
         { return * (Sample *) XglArr::first_elem (); };		      \
				    					      \
      Sample& last_elem()						      \
         { return * (Sample *) XglArr::last_elem (); };			      \
                                                                              \
      Sample *dump()                                                          \
         { return &first_elem(); };                                           \


	 

#define ARRAY_MEMBERS(XglSampleArr,Sample)                                    \
      ARRAY_CONSTRUCTORS (XglSampleArr,Sample)                                \
      ARRAY_MEMBER_FUNCTIONS (XglSampleArr, Sample)                           \
      


#define ARRAY(XglSampleArr,Sample,special_members)                            \
				                                              \
class XglSampleArr : public XglArr {					      \
									      \
   public:								      \
                                                                              \
      ARRAY_MEMBERS(XglSampleArr,Sample)                                      \
      special_members                                                         \
};


#define ARRAY_VIRTUAL_FUNCTIONS(XglSampleArr,Sample)                          \
      XglSampleArr::~XglSampleArr () {};                                      \

				    

// For loop

#define FOR_ARRAY(array) {						      \
   array.goto_first();			     				      \
   for (register int i=0; i < array.inq_dim(); i++, array.goto_next()) {      \

#define FOR_ARRAY1(array,i) {						      \
   array.goto_first();							      \
   for (register int i=0; i < array.inq_dim_i(); i++, array.goto_next()) {

#define FOR_ARRAY2(array,i,j) {						      \
   array.goto_first();							      \
   for (register int i=0; i < array.inq_dim_i(); i++)	      	              \
       for (register int j=0; j < array.inq_dim_j();                          \
	    j++, array.goto_next()) {

	  
#define FOR_ARRAY_RANGE(array,start,end) {				      \
   array.goto_elem (start);						      \
   for (register int i=start; i <= end; i++, array.goto_next()) {
      
	  
#define END_FOR_ARRAY }}
				    

// Declare a static array within a function body

#define STATIC_ARRAY(XglSampleArr,variable) 				      \
   static XglSampleArr& variable =					      \
       *(XglSampleArr *)(XglArr::static_add (new XglSampleArr));	      \

       
#endif  /* _XGLI_ARRAY_H */
