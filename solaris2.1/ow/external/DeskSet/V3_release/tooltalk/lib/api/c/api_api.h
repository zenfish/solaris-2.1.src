/*-*-C++-*-
 *
 * api_api.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Declarations for "pure api" functions.
 */
#if !defined(_TT_API_API_H)
#define _TT_API_API_H
#include "api/c/tt_c.h" 
extern char _tt_api_status_page[(int)TT_STATUS_LAST];

int		 _tt_mark(void);
void		 _tt_release(int mark);
caddr_t		 _tt_malloc(size_t s);
char		*_tt_strdup(const char * s);
char		*_tt_strdup(const char * s, int len);
void		 _tt_free(caddr_t p);
caddr_t		 _tt_take(caddr_t p);
char		*_tt_status_message(Tt_status ttrc);
Tt_status	 _tt_pointer_error(void *pointer);
Tt_status	 _tt_int_error(int n);
void		*_tt_error_pointer(Tt_status s);
int		 _tt_error_int(Tt_status s);
#define error_pointer(ttrc) ((void *)(_tt_api_status_page+(int)(ttrc)))
#define error_int(ttrc) (-(int)(ttrc))

//
// Macro to commit the default_procid to its default session. Should
// be called before any operation that requires communicating with the
// default session.
//
#define PCOMMIT \
if (_tt_mp->default_c_procid()->commit() != TT_OK) \
   return(TT_ERR_SESSION);

#define PTR_PCOMMIT(tcast) \
if (_tt_mp->default_c_procid()->commit() != TT_OK) \
   return((tcast)error_pointer(TT_ERR_SESSION));

//
// Macros to check for proper initialization before doing api calls.
// The three versions are for different return types. These macros
// should be at the beginning of every api call that expects the mp to
// be initialized and a default procid to be set. 
//
#define INITCHECK \
if (! _tt_mp) \
  return(TT_ERR_NOMP); \
if (_tt_mp->default_procid().is_null()) \
  return(TT_ERR_PROCID);

// cpp complains about using (char *) as an argument to a macro
typedef char *char_ptr;
#define PTR_INITCHECK(tcast) \
if (! _tt_mp) \
  return(( tcast )error_pointer(TT_ERR_NOMP)); \
if (_tt_mp->default_procid().is_null()) \
  return(( tcast )error_pointer(TT_ERR_PROCID));

#define INT_INITCHECK \
if (! _tt_mp) \
  return(error_int(TT_ERR_NOMP)); \
if (_tt_mp->default_procid().is_null()) \
  return(error_int(TT_ERR_PROCID));

#define ENUM_INITCHECK(tcast) \
if (! _tt_mp) \
  return((tcast)error_int(TT_ERR_NOMP)); \
if (_tt_mp->default_procid().is_null()) \
  return((tcast)error_int(TT_ERR_PROCID));

#define PROPNAME_CHECK(propname) \
if (strlen(propname) > TT_SPEC_PROPNAME_MAX_LEN) \
  return(TT_ERR_PROPNAME);

#define PTR_PROPNAME_CHECK(propname, tcast) \
if (strlen(propname) > TT_SPEC_PROPNAME_MAX_LEN) \
  return(( tcast )error_pointer(TT_ERR_PROPNAME));

#define INT_PROPNAME_CHECK(propname) \
if (strlen(propname) > TT_SPEC_PROPNAME_MAX_LEN) \
  return(error_int(TT_ERR_PROPNAME));

#endif
