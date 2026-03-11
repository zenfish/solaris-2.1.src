/*
 * notemgr_utils.cc - Utilities for the Link Service UI server.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <ctype.h>
#include <xview/xview.h>
#include <tt_c.h>
#include <ls_c.h>

#include "notemgr_utils.h"

/*
 * External Variables
 */
extern bool_t	use_msg_catalog;

/*
 * Global Variables
 */
Tt_status 	err_noted;		// Used by note_err() macro.
Ls_status 	ls_err_noted;		// Used by note_ls_err() macro.
char	       *ptr_returned;		// Used by note_ptr_err() macro.
void	       *voidptr_returned;	// Used by note_voidptr_err() macro.
Tt_message 	msg_returned;		// Used by note_msg_err() macro.
int	 	int_returned;		// Used by note_int_err() macro.

#define make_printable_on_1_line( cp )				\
	while (*cp != '\0') {					\
		if (    (*cp == '\n')				\
		     || (*cp == '\r')				\
		     || (! isprint((unsigned char)*cp)))	\
		{						\
			*cp = '_';				\
		}						\
		cp++;						\
	}

/*
 * note_error() - Note a failed ToolTalk call on stderr.
 */
Tt_status
note_error( Tt_status error, char *expression, char *file, int line ) {
	if (! IS_TT_ERR(error)) {
		return error;
	}
#ifdef NOTEMGR_DEBUG
	fprintf( stderr, "%s: %s:%d:%s => %s %s\n",
		 our_process_name, file, line, expression,
		 enumname((Ls_status)error),
		 (use_msg_catalog ? tt_status_message(error) : "")
	       );
#else
	fprintf( stderr, "%s: %s\n",
		 (   use_msg_catalog
		   ? tt_status_message(error) : enumname((Ls_status)error))
	       );
#endif /* NOTEMGR_DEBUG */
	return error;
}

/*
 * print_message() - Print a ToolTalk message on stderr.
 */
void
print_message( Tt_message msg )
{
	int		msg_nargs; 
	int		bytes_len;
	unsigned char  *bytes;
	char	      **strings;
	Tt_address	paradigm;
	int		first_ttmalloc;

	if (msg == NULL) {
		(void) fprintf( stderr, "%s:    Message is NULL!\n",
			        our_process_name );
		return;
	}

	first_ttmalloc = tt_mark();
	(void) fprintf( stderr, "%s:    Message op=\"%s\"\n", our_process_name,
		        tt_message_op( msg ) );
	(void) fprintf( stderr, "%s:    Message state=%s\n",
		        our_process_name,
		        enumname(tt_message_state(msg)));
	(void) fprintf( stderr, "%s:    Message class=%s\n",
		        our_process_name,
		        enumname(tt_message_class(msg)));
	(void) fprintf( stderr, "%s:    Message disposition=%s\n",
		        our_process_name,
		        enumname(tt_message_disposition(msg)));
	(void) fprintf( stderr, "%s:    Message scope=%s\n",
		        our_process_name,
		        enumname(tt_message_scope(msg)));
	paradigm = tt_message_address(msg);
	(void) fprintf( stderr, "%s:    Message paradigm=%s\n",
		        our_process_name, enumname(paradigm));
	if (paradigm == TT_OBJECT) {
		note_ptr_err( tt_message_object(msg) );
		if (! IS_TT_ERR(err_noted)){
			if (ptr_returned != NULL) {
				char *cp = ptr_returned;
				make_printable_on_1_line( cp );
			}
			(void) fprintf( stderr, "%s:    Message object="
				        "<%s>\n", our_process_name,
				        ptr_returned );
		}
	}

	msg_nargs = tt_message_args_count( msg );
	for ( int arg=0; arg < msg_nargs; arg++ ) {
		(void) fprintf( stderr,"%s:    arg[%d] = ",
			        our_process_name, arg );
		if ( STRING_EQUAL( TT_STRING_MSG_ARG_TYPE,
				   tt_message_arg_type( msg, arg )))
		{
			note_ptr_err((char *)tt_message_arg_val(msg, arg));
			if (! IS_TT_ERR(err_noted)){
				if (ptr_returned != NULL) {
					char *cp = ptr_returned;
					make_printable_on_1_line( cp );
				}
				(void) fprintf( stderr, "\"%s\"\n",
					        ptr_returned );
			}
		} else if ( STRING_EQUAL( TT_INT_MSG_ARG_TYPE,
					  tt_message_arg_type( msg, arg )))
		{
			int	n = 0;
			note_err(tt_message_arg_ival( msg, arg, &n ));
			if (! IS_TT_ERR(err_noted)) {
				(void) fprintf( stderr, "%d", n );
				if ((n >= LS_OK) && (n <= LS_STATUS_LAST)) {
					(void) fprintf( stderr, "  (%s?)",
							enumname(
								(Ls_status)n));
				}
				(void) fprintf( stderr, "\n" );
			}
		} else if ( STRING_EQUAL( LS_STRING_LIST_MSG_ARG_TYPE,
					  tt_message_arg_type( msg, arg )))
		{
			(void) fprintf( stderr, "%s:\n",
				        LS_STRING_LIST_MSG_ARG_TYPE );
			note_err(tt_message_arg_bval(msg,arg,&bytes,&bytes_len));
			if (! IS_TT_ERR(err_noted)) {
				ls_string_list_decode( bytes, bytes_len,
						       &strings );
				int i = 0;
				while (strings[i] != NULL) {
					char *cp = strings[i];
					make_printable_on_1_line( cp );
					(void)fprintf( stderr,
						       "%s:       \"%s\"\n",
						       our_process_name,
						       strings[i] );
					i++;
				}
			}
		} else {
			(void) fprintf( stderr, "Unknown type \"%s\"\n",
				        tt_message_arg_type( msg, arg ));
		}
	}
	my_tt_release( first_ttmalloc );
}

/*
 * basename() - Return the last component of a pathname.
 */
char *basename( char *pathname ) {
	char *the_basename;
	
	the_basename = strrchr( pathname, '/' );
	if (the_basename == NULL) {
		the_basename = pathname;
	} else {
		the_basename++;		/* Don't want the '/' */
	}
	return the_basename;
}

/*
 * string_duplicate() - return a malloc'd copy of this string.
 */
char *
string_duplicate( char *str )
{
	if (str == NULL) {
		return NULL;
	}
	char *new_str = (char *)malloc( strlen( str ) + 1 );
	strcpy( new_str, str );
	return new_str;
}

/*
 * double_click() - Check for a double click on a ui element.
 */
bool_t
double_click( struct timeval *then, struct timeval *now )
{
	struct timeval	delta;
	int		timeout = 4;
	extern int	defaults_get_integer( char *, char *, int );

	/*
	 * TO_DO: xview C++ bug: can't include defaults.h
	 */
	//timeout = defaults_get_integer( "openwindows.multiclicktimeout",
	//			        "OpenWindows.MultiClickTimeout", 4 );
	timeout *= 100000;

	delta.tv_sec = now->tv_sec - then->tv_sec;
	delta.tv_usec = now->tv_usec - then->tv_usec;
	if (delta.tv_usec < 0) {
		delta.tv_usec += 1000000;
		delta.tv_sec -= 1;
	}

	return (    (delta.tv_sec * (float)1000000) + delta.tv_usec
		 <= timeout );
}

#define RETURN_STRING(s) case s: return "s"

/*
 * enumname()
 */
char *
enumname( Ls_status the_status )
{
	switch ((int)the_status) {
		RETURN_STRING( LS_OK );
		RETURN_STRING( TT_WRN_NOTFOUND );
		RETURN_STRING( TT_WRN_STALE_OBJID );
		RETURN_STRING( TT_WRN_STOPPED );
		RETURN_STRING( TT_WRN_SAME_OBJID );
		RETURN_STRING( TT_WRN_START_MESSAGE );
		RETURN_STRING( TT_ERR_CLASS );
		RETURN_STRING( TT_ERR_DBAVAIL );
		RETURN_STRING( TT_ERR_DBEXIST );
		RETURN_STRING( TT_ERR_FILE );
		RETURN_STRING( TT_ERR_INVALID );
		RETURN_STRING( TT_ERR_LTYPE );
		RETURN_STRING( TT_ERR_MODE );
		RETURN_STRING( TT_ERR_AVAIL1 );
		RETURN_STRING( TT_ERR_NOMP );
		RETURN_STRING( TT_ERR_NOTHANDLER );
		RETURN_STRING( TT_ERR_NUM );
		RETURN_STRING( TT_ERR_OBJID );
		RETURN_STRING( TT_ERR_OP );
		RETURN_STRING( TT_ERR_OTYPE );
		RETURN_STRING( TT_ERR_ADDRESS );
		RETURN_STRING( TT_ERR_PATH );
		RETURN_STRING( TT_ERR_POINTER );
		RETURN_STRING( TT_ERR_PROCID );
		RETURN_STRING( TT_ERR_PROPLEN );
		RETURN_STRING( TT_ERR_PROPNAME );
		RETURN_STRING( TT_ERR_PTYPE );
		RETURN_STRING( TT_ERR_DISPOSITION );
		RETURN_STRING( TT_ERR_SCOPE );
		RETURN_STRING( TT_ERR_SESSION );
		RETURN_STRING( TT_ERR_VTYPE );
		RETURN_STRING( TT_ERR_NO_VALUE );
		RETURN_STRING( TT_ERR_INTERNAL );
		RETURN_STRING( TT_ERR_READONLY );
		RETURN_STRING( TT_ERR_NO_MATCH );
		RETURN_STRING( TT_ERR_UNIMP );
		RETURN_STRING( LS_WRN_STOPPED );
		RETURN_STRING( LS_ERR );
		RETURN_STRING( LS_ERR_NO_NODES_IN_MSG );
		RETURN_STRING( LS_ERR_STRING_ARG_TYPE );
		RETURN_STRING( LS_ERR_BAD_NOTIFICATION_OP );
		RETURN_STRING( LS_ERR_CANCEL );
		RETURN_STRING( LS_ERR_NO_SESSION_LINK );
		RETURN_STRING( LS_ERR_UNIMP );
	    default:
		return "Unknown Ls_status";
	}
}

char *
enumname( Tt_scope the_scope )
{
	switch (the_scope) {
		RETURN_STRING( TT_SCOPE_NONE );
		RETURN_STRING( TT_SESSION );
		RETURN_STRING( TT_FILE );
		RETURN_STRING( TT_BOTH );
		RETURN_STRING( TT_FILE_IN_SESSION );
	    default:
		return "Unknown Tt_scope";
	}
}

char *
enumname( Tt_class the_class )
{
	switch (the_class) {
		RETURN_STRING( TT_CLASS_UNDEFINED );
		RETURN_STRING( TT_NOTICE );
		RETURN_STRING( TT_REQUEST );
	    default:
		return "Unknown Tt_scope";
	}
}

char *
enumname( Tt_address the_address )
{
	switch (the_address) {
		RETURN_STRING( TT_PROCEDURE );
		RETURN_STRING( TT_OBJECT );
		RETURN_STRING( TT_HANDLER );
		RETURN_STRING( TT_OTYPE );
	    default:
		return "Unknown Tt_address";
	}
}

char *
enumname(Tt_disposition the_disposition)
{
	switch (the_disposition) {
	    case TT_DISCARD:
		return "TT_DISCARD";
	    case TT_QUEUE:
		return "TT_QUEUE";
	    case TT_START:
		return "TT_START";
	    case TT_QUEUE+TT_START:
		return "TT_QUEUE+TT_START";
	    default:
		return "Unknown Tt_disposition";
	}
}

char *
enumname( Tt_state the_state )
{
	switch (the_state) {
		RETURN_STRING( TT_CREATED );
		RETURN_STRING( TT_SENT );
		RETURN_STRING( TT_HANDLED );
		RETURN_STRING( TT_FAILED );
		RETURN_STRING( TT_QUEUED );
		RETURN_STRING( TT_STARTED );
		RETURN_STRING( TT_REJECTED );
	    default:
		return "Unknown Tt_state";
	}
}

/*
 * my_tt_free() - Wrap tt_free().
 */
void
my_tt_free( caddr_t /* p */ ) {
#ifndef NOTEMGR_DEBUG
	tt_free(p);
#endif
}

/*
 * my_tt_release() - Wrap tt_release().
 */
void
my_tt_release( int /* mark */ ) {
#ifndef NOTEMGR_DEBUG
	tt_release(mark);
#endif
}


