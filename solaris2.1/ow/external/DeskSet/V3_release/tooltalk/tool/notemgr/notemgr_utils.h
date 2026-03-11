/*
 * notemgr_utils.h - Utilities for the Note Manager.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_NOTEMGR_UTILS_H
#define	_NOTEMGR_UTILS_H

#include <xview/xview.h>
#include <tt_c.h>

#define NOTEMGR_DEBUG

#ifndef bool_t
#define bool_t int
#endif

/*
 * STRING_EQUAL() - Check 2 strings for equality safely.
 */
#define STRING_EQUAL(s1,s2) 					\
	(   (s1 == NULL)					\
	  ? (((s2 == NULL) || (*s2 == '\0')) ? TRUE : FALSE )	\
	  : ((s2 == NULL) ? FALSE : (strcmp( s1, s2 ) == 0)))

/*
 * IS_TT_ERR() - Is this Tt_status neither TT_OK nor a TT_WARN?
 */
#define IS_TT_ERR(err)	( err > TT_WRN_LAST )

/*
 * DIE() - abort() or exit(): you make the call
 */
#ifdef NOTEMGR_DEBUG
#define DIE(errcode)						\
	fprintf( stderr,					\
		 "%s: Staggering on after fatal error...\n",	\
		 our_process_name );
#else
#define DIE(errcode)						\
	fprintf( stderr,					\
		 "%s: Undocumented TT/LS error condition; "	\
		 "dumping core...\n", our_process_name );	\
	abort();
#endif

/* gross Reiserism, use # in ANSI C */
#define stringify(s) "s"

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

extern Tt_status err_noted;		// Used by note_err() macro.
extern Ls_status ls_err_noted;		// Used by note_ls_err() macro.
extern char	*ptr_returned;		// Used by note_ptr_err() macro.
extern void	*voidptr_returned;	// Used by note_voidptr_err() macro.
extern Tt_message msg_returned;		// Used by note_msg_err() macro.
extern int	 int_returned;		// Used by note_int_err() macro.
extern char     *our_process_name;
extern bool_t	 trace_msgs;

/*
 * Procedure declarations
 */

Tt_status	note_error(
			Tt_status		error,
			char		       *expression,
			char		       *file,
			int			line );
void		print_message( Tt_message msg );
char	       *basename( char *pathname );
char	       *string_duplicate( char *str );
bool_t		double_click( struct timeval *then, struct timeval *now );

char	       *enumname(Ls_status x);
char	       *enumname(Tt_filter_action x);
char	       *enumname(Tt_mode x);
char	       *enumname(Tt_scope x);
char	       *enumname(Tt_class x);
char	       *enumname(Tt_category x);
char	       *enumname(Tt_address x);
char	       *enumname(Tt_disposition x);
char	       *enumname(Tt_state x);

void		my_tt_free(caddr_t p);
void		my_tt_release(int mark);

#endif /* _NOTEMGR_UTILS_H */
