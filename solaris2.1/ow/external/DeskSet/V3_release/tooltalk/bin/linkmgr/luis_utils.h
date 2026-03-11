/*
 * luis_utils.h - Utilities for the Link Service UI server.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LUIS_UTILS_H
#define	_LUIS_UTILS_H

#include <xview/xview.h>
#include <api/c/tt_c.h>
#include <util/tt_string.h>
#include "user.h" 
#include "ui_status.h"

/*
 * Constants
 */

#define NAME_MAX_LEN_IN_LABEL	20	// How many characters of a node or
					//  link that we're willing to
					//  display on non-horizontally-
					//  scrolling UI elements

#define LINK_LIST_LABEL_MAX_LEN		NAME_MAX_LEN_IN_LABEL + 20

/*
 * STRING_EQUAL() - Check 2 strings for equality.
 */
#define STRING_EQUAL(s1,s2) ( strcmp( s1, s2 ) == 0 )

/*
 * NULL_OR_EMPTY() - Is this string ptr NULL or empty?
 */
#define NULL_OR_EMPTY(p) (( (char *)p == NULL ) || ( *(char *)p == '\0' ))

/*
 * IS_TT_ERR() - Is this Tt_status neither TT_OK nor a TT_WARN?
 */
#define IS_TT_ERR(err)	( err > TT_WRN_LAST )

/*
 * DIE() - abort() or exit(): which is preferred?
 */
#define DIE(errcode)							\
	if (exercise_new_bugs) {					\
		fprintf( stderr,					\
			 "%s: Undocumented TT/LS error condition; "	\
			 "dumping core...\n", our_process_name );	\
		abort();						\
	} else if (print_warnings) {					\
		fprintf( stderr,					\
			 "%s: Staggering on after fatal error...\n",	\
			 our_process_name );				\
	}

/*
 * check_err() - Call error handler if error code isn't TT_OK
 */
#if defined(SVR4)
#define stringify(s) #s
#else
/* gross Reiserism, use # in ANSI C */
#define stringify(s) "s"
#endif
#define check_err(func_call) \
	((void) (    ( TT_OK == ( err2check = (Tt_status)(func_call)))	\
		  || handle_error( err2check, stringify(func_call),	\
				   __FILE__, __LINE__ )))

/*
 * note_err() - Note any error corresponding to this Tt_status
 *	expression, returning the error code
 */
#define note_err(expression)					\
	(   ( TT_OK == ( err_noted = expression))		\
	  ? TT_OK						\
	  : note_error( err_noted, stringify(expression),	\
			__FILE__, __LINE__ ))

/*
 * note_ls_err() - Note any error corresponding to this Ls_status
 *	expression, returning the error code
 */
#define note_ls_err(expression)					\
	(   ( LS_OK == ( ls_err_noted = expression))		\
	  ? LS_OK						\
	  : note_error( (Tt_status)ls_err_noted, stringify(expression),	\
			__FILE__, __LINE__ ))

/*
 * note_ptr_err() - Assign the (char *) expression to ptr_returned,
 *	noting any error on stderr if error isn't TT_OK, and
 *	return the error code
 */
#define note_ptr_err(expression)					\
	(   (    TT_OK							\
	      == ( err_noted =		 				\
		   tt_pointer_error(ptr_returned = expression)))	\
	  ? TT_OK							\
	  : note_error( err_noted, stringify(expression),		\
			__FILE__, __LINE__ ))

/*
 * note_int_err() - Assign the (int) expression to int_returned,
 *	noting any error on stderr if error isn't TT_OK, and
 *	return the error code
 */
#define note_int_err(expression)					\
	(   (    TT_OK							\
	      == ( err_noted =		 				\
		   tt_int_error(int_returned = expression)))		\
	  ? TT_OK							\
	  : note_error( err_noted, stringify(expression),		\
			__FILE__, __LINE__ ))

/*
 * note_msg_err() - Assign the expression to msg_returned,
 *	noting any error on stderr if error isn't TT_OK, and
 *	return the error code
 */
#define note_msg_err(expression)					\
	(   (    TT_OK							\
	      == ( err_noted =		 				\
		   tt_pointer_error(msg_returned = expression)))	\
	  ? TT_OK							\
	  : note_error( err_noted, stringify(expression),		\
			__FILE__, __LINE__ ))

/*
 * note_voidptr_err() - Assign the expression to voidptr_returned,
 *	noting any error on stderr if error isn't TT_OK, and
 *	return the error code
 */
#define note_voidptr_err(expression)					\
	(   (    TT_OK							\
	      == ( err_noted =		 				\
		   tt_pointer_error(voidptr_returned = expression)))	\
	  ? TT_OK							\
	  : note_error( err_noted, stringify(expression),		\
			__FILE__, __LINE__ ))

/*
 * string_double_click() - Was this string double-clicked?
 */
#define string_double_click( s1, then, s2, now )	\
	( STRING_EQUAL(s1, s2) ? double_click( then, now ) : FALSE )

/*
 * opaque_double_click() - Was this Xv_opaque item double-clicked?
 */
#define opaque_double_click( item1, then, item2, now )	\
	( (item1 == item2) ? double_click( then, now ) : FALSE )

/*
 * Global Variables
 */

extern Tt_status err2check;		// Used by check_err() macro.
extern Tt_status err_noted;		// Used by note_err() macro.
extern Ls_status ls_err_noted;		// Used by note_ls_err() macro.
extern char	*ptr_returned;		// Used by note_ptr_err() macro.
extern void	*voidptr_returned;	// Used by note_voidptr_err() macro.
extern Tt_message msg_returned;		// Used by note_msg_err() macro.
extern int	 int_returned;		// Used by note_int_err() macro.
extern char     *our_process_name;
extern bool_t	 print_warnings;
extern bool_t	 exercise_all_bugs;
extern bool_t	 exercise_new_bugs;
extern bool_t	 exercise_tt_free_bug;

/*
 * Procedure declarations
 */

int		handle_error(
			Tt_status		error,
			char		       *expression,
			char		       *file,
			int			line );
Tt_status	note_error(
			Tt_status		error,
			char		       *expression,
			char		       *file,
			int			line );
void		print_message( Tt_message inmsg );
Ui_status	remove_string_list_element(
			_Tt_string_list_ptr	string_list,
			int			nth_string );
Ui_status	replace_string_list_element(
			_Tt_string_list_ptr	string_list,
			int			nth_string,
			_Tt_string		new_string );
int		string_list_encode(
			_Tt_string_list_ptr	strings,
			unsigned char	      **opaque_data_ptr );
int		string_list_decode(
			const unsigned char    *opaque_data,
			int			opaque_data_len,
			_Tt_string_list_ptr	strings );
char	       *basename( char *pathname );
					     
_Tt_string	node_name( _Tt_string node_id );
bool_t		double_click( struct timeval *then, struct timeval *now );
char           *random_node_name( void );

_Tt_string_list_ptr 	alpha_sort( _Tt_string_list_ptr list);
void		my_tt_free(caddr_t p);
void		my_tt_release(int mark);

#endif /* _LUIS_UTILS_H */
