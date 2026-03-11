/*-*-C++-*-
 *
 * ptr.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 */

#if !defined(_PTR_H)
#define _PTR_H
#include <generic.h>
#include <util/tt_new.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include <util/tt_new_ptr.h>

#define ptr_to(t) name2(t,_ptr)

#define include_ref_counts(TYPE)  friend class ptr_to(TYPE)
//
// MUST be called in every constructor for a refcounted object!!!
//
#define clear_ref_count() (_refcount_ = 0)
#define constructor_of(t) name2(t,_maker)
#define xdrfn_of(t) name2(t,_xdr)
#define declare_ptr_to(TYPE)						     \
class TYPE;								     \
TYPE *constructor_of(TYPE)();						     \
class ptr_to(TYPE): public _Tt_new_ptr {				     \
      public:								     \
	ptr_to(TYPE) (TYPE *s) : _Tt_new_ptr((_Tt_new *)s) {}	     	     \
	ptr_to(TYPE) ();						     \
	ptr_to(TYPE) (const ptr_to(TYPE) &x) : _Tt_new_ptr(x) {};	     \
	virtual ~ptr_to(TYPE) () ;					     \
	int 	       is_null() const { return((TYPE *)sb == (TYPE *)0); }  \
	int	       is_eq(ptr_to(TYPE) &x) const { return(sb==x.sb);}     \
	ptr_to(TYPE) & operator=(const ptr_to(TYPE) &x) {		     \
		return (ptr_to(TYPE)&)_Tt_new_ptr::operator=(x);	     \
	}								     \
	ptr_to(TYPE) & operator=(TYPE *x) {				     \
	   return (ptr_to(TYPE)&)_Tt_new_ptr::operator=((_Tt_new *)x); 	     \
        }								     \
	TYPE &	       operator *() const {return *((TYPE *)sb);}	     \
	TYPE *	       operator ->() const {return (TYPE *)sb;}		     \
	TYPE *         c_pointer() const {return (TYPE *)sb;}		     \
	bool_t	       xdr(XDR *xdrs);					     \
};

#define declare_derived_ptr_to(TYPE,PTYPE)				     \
class TYPE;								     \
TYPE *constructor_of(TYPE)();						     \
class ptr_to(TYPE) : public ptr_to(PTYPE) {				     \
      public:								     \
	ptr_to(TYPE) (TYPE *s) : ptr_to(PTYPE)((PTYPE *)s) {}		     \
	ptr_to(TYPE) ();						     \
	ptr_to(TYPE) (ptr_to(TYPE) &x) : ptr_to(PTYPE)(x) {}		     \
	virtual ~ptr_to(TYPE) (); 					     \
	int 	       is_null() const { return(sb == 0); }		     \
	int	       is_eq(ptr_to(TYPE) &x) const			     \
			{ return((TYPE *)sb==(TYPE *)x.sb);}		     \
	ptr_to(TYPE) & operator=(const ptr_to(TYPE) &x) {		     \
               return (ptr_to(TYPE)&)_Tt_new_ptr::operator=(x);		     \
        }								     \
	ptr_to(TYPE) & operator=( TYPE *x) {				     \
		return (ptr_to(TYPE)&)_Tt_new_ptr::operator=((_Tt_new *)x); \
	}								     \
	TYPE &	       operator *() const {return *(TYPE *)sb;}		     \
	TYPE *	       operator ->() const {return (TYPE *)sb;}		     \
	TYPE *         c_pointer() const {return (TYPE *)sb;}		     \
	bool_t	       xdr(XDR *xdrs);					     \
};

#define implement_ptr_to(TYPE)						     \
ptr_to(TYPE)::								     \
~ptr_to(TYPE)()								     \
{									     \
}									     \
									     \
ptr_to(TYPE)::								     \
ptr_to(TYPE)()								     \
{									     \
}									     \
                                                                             \
TYPE *									     \
constructor_of(TYPE)()							     \
{									     \
	return new TYPE;						     \
}									     \
									     \
bool_t									     \
xdrfn_of(TYPE)(XDR *xdrs, _Tt_new *p)					     \
{									     \
	return ((TYPE *)p)->xdr(xdrs);					     \
}									     \
									     \
bool_t ptr_to(TYPE)::							     \
xdr(XDR *xdrs)								     \
{									     \
	return _Tt_new_ptr::xdr(xdrs,					     \
				(_Tt_new_xdrfn)xdrfn_of(TYPE),		     \
				(_Tt_new *(*)())constructor_of(TYPE));	     \
}							


#define implement_derived_ptr_to(TYPE,PTYPE)   implement_ptr_to(TYPE)

#endif


