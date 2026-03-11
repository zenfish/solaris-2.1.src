/*
 * luis_utils.cc - Utilities for the Link Service UI server.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <ctype.h>
#include <memory.h>
#include <xview/xview.h>
#include <api/c/tt_c.h>
#include <api/c/ls_c.h>
#include <util/tt_enumname.h>
#include <util/ls_enumname.h>
#include "luis_utils.h"

/*
 * External Variables
 */
extern bool_t	exercise_status_msg_bug;

/*
 * Global Variables
 */
Tt_status 	err2check;		// Used by check_err() macro.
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
 * handle_error() - Report a failed ToolTalk call and exit.
 *	We assume here that error != TT_OK, because we're going to
 *	DIE() even if it's TT_OK.
 */
int
handle_error( Tt_status error, char *expression, char *file, int line )
{
	note_error( error, expression, file, line );
	DIE( (int)error );
	/*NOTREACHED*/
	return error;

}

/*
 * note_error() - Note a failed ToolTalk call on stderr.
 */
Tt_status
note_error( Tt_status error, char *expression, char *file, int line ) {
	static bool_t told_tt_status_msg_bug = FALSE;

	if ( (! print_warnings) && (! IS_TT_ERR(error))) {
		return error;
	}
	if (print_warnings) {
		fprintf( stderr,
			 "%s: %s:%d:%s => %s %s\n",
			 our_process_name, file, line, expression,
		         _ls_enumname((Ls_status)error),
		         (exercise_status_msg_bug ?
			     tt_status_message(error) : "" ));
	} else {
		if (exercise_status_msg_bug) {
			fprintf( stderr, "%s: %s\n", our_process_name,
				 tt_status_message(error));
		} else {
			if (! told_tt_status_msg_bug) {
				fprintf( stderr, "%s: %s (No error message "
					 "available)\n", our_process_name,
					 _ls_enumname((Ls_status)error));
				told_tt_status_msg_bug = TRUE;
			} else {
				fprintf( stderr, "%s: %s\n", our_process_name,
					 _ls_enumname((Ls_status)error));
			}
		}
	}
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
		        _tt_enumname(tt_message_state(msg)));
	(void) fprintf( stderr, "%s:    Message class=%s\n",
		        our_process_name,
		        _tt_enumname(tt_message_class(msg)));
	(void) fprintf( stderr, "%s:    Message disposition=%s\n",
		        our_process_name,
		        _tt_enumname(tt_message_disposition(msg)));
	(void) fprintf( stderr, "%s:    Message scope=%s\n",
		        our_process_name,
		        _tt_enumname(tt_message_scope(msg)));
	paradigm = tt_message_address(msg);
	(void) fprintf( stderr, "%s:    Message paradigm=%s\n",
		        our_process_name, _tt_enumname(paradigm));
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
							_ls_enumname(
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
 * remove_string_list_element() - Remove an element of a _Tt_string_list.
 */
Ui_status remove_string_list_element( _Tt_string_list_ptr string_list,
				       int nth_string )
{
	_Tt_string_list_cursor	element( string_list );
	int			index;

	if ((nth_string < 0) || (nth_string > string_list->count())) {
		return UI_OK;
	}
	for ( index = 0; index <= nth_string; index++ ) {
		if (! element.next()) {
			fprintf( stderr,
				 "%s: remove_string_list_element(): "
				 "Woah! I thought there were more "
				 "strings in my list!\n", our_process_name );
			return (Ui_status)TT_ERR_INTERNAL;
		}
	}
	element.remove();
	return UI_OK;
}

/*
 * replace_string_list_element() - Replace an element of a _Tt_string_list.
 */
Ui_status replace_string_list_element( _Tt_string_list_ptr string_list,
				       int nth_string, _Tt_string new_string )
{
	_Tt_string_list_cursor	element( string_list );
	int			index;

	if (nth_string < 0) {
		return UI_OK;
	}
	for ( index = 0; index <= nth_string; index++ ) {
		if (! element.next()) {
			fprintf( stderr,
				 "%s: replace_string_list_element(): "
				 "Woah! I thought there were more "
				 "strings in my list!\n", our_process_name );
			return (Ui_status)TT_ERR_INTERNAL;
		}
	}
	element.insert( new_string );
	if (! element.prev()) {
		return UI_OK;
	}
	element.remove();
	return UI_OK;
}

/*
 * string_list_encode() - Encode a Tt_string_list using ls_string_list_encode().
 */
int
string_list_encode( _Tt_string_list_ptr strings,
		    unsigned char **opaque_data_ptr )
{
	char  **list;
	int	num_strings;

	num_strings = strings->count();
	list = (char **)tt_malloc((size_t)(   (num_strings + 1)
					    * sizeof(char *)));
	_Tt_string_list_cursor	string_cursor( strings );
	for (int i = 0; i < num_strings; i++ ) {
		if (! string_cursor.next()) {
			// Should never happen!
			list[i] = NULL;
			continue;
		}
		int len = (*string_cursor).len();
		list[i] = (char *)tt_malloc((size_t)len + 1);
		memcpy(list[i], (char *)*string_cursor, len);
		list[i][len] = '\0';
	}
	list[num_strings] = NULL;
	return ls_string_list_encode( list, opaque_data_ptr );
}

/*
 * string_list_decode() - Decode into a Tt_string_list using
 *	ls_string_list_decode(), and return the number of strings
 *	put into the list.
 */
int
string_list_decode( const unsigned char *opaque_data, int opaque_data_len,
		    _Tt_string_list_ptr strings )
{
	char	      **the_strings;
	_Tt_string	temp_string;
	int		num_strings	= 0;

	if (! ls_string_list_decode( opaque_data, opaque_data_len,
				     &the_strings )) {
		return 0;
	}
	while (the_strings[ num_strings ] != NULL) {
		num_strings++;
	}
	/*
	 * Push the_strings onto strings from the back, to preserve order.
	 */
	for (int n = num_strings; n > 0; n--) {
		temp_string = the_strings[n - 1];
		strings->push( temp_string );
		my_tt_free( the_strings[n - 1] );
	}
	my_tt_free( (caddr_t)the_strings );
	return strings->count();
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
		the_basename++;		// Don't want the '/'
	}
	return the_basename;
}

/*
 * node_name() - Return the name of a node.
 */
_Tt_string
node_name( _Tt_string node_id ) {
	_Tt_string	the_node_name;
	_Tt_string	no_name = "NO NAME!";
	int		first_ttmalloc;

	/*
	 * TO_DO: Calling tt_mark() and tt_release() here seems to free the
	 * storage I get back from ls_string_list_decode().
	 * But using tt_free() instead to deallocate stuff while that
	 * storage is live seems to work.  Bizaare.
	 */
	first_ttmalloc = tt_mark();
	note_ptr_err( tt_spec_prop( (char *)node_id, TT_OBJECT_NAME_PROPERTY, 0 ));
	switch (err_noted) {
	    case TT_OK:
		the_node_name = ptr_returned;
		break;
	    case TT_ERR_OBJID:
	    case TT_ERR_NUM:
	    case TT_ERR_DBAVAIL:
		the_node_name = no_name;
		break;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	my_tt_release( first_ttmalloc );
	return the_node_name;
}

/*
 * random_node_name() - Return a random node name.  For debugging purposes.
 */
char *
random_node_name( void ) {
	switch (rand() % 10) {
	    case 0: return "The Good, The Bad, and The Ugly";
	    case 1: return "For A Few Dollars More";
	    case 2: return "A Fistful Of Dollars";
	    case 3: return "High Plains Drifter";
	    case 4: return "Pale Rider";
	    case 5: return "Two Mules For Sister Sara";
	    case 6: return "Hang 'em High";
	    case 7: return "Clint Eastwood";
	    case 8: return "Sergio Leone";
	    case 9: return "Ennio Morricone";
	}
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

/*
 * alpha_sort() - Puts list of stings in alphabetical order using
 * insertion sort
 * Eventually we'll have to worry about internationalization.
 */
_Tt_string_list_ptr
alpha_sort( _Tt_string_list_ptr list)
{
	
	_Tt_string_list_ptr result = new _Tt_string_list;
	_Tt_string_list_cursor cr(result);

	_Tt_string_list_cursor cl(list);
	
	while (cl.next())  {
		if (result->is_empty()) 
			result->push(*cl);
		
		else {
			//move cursor to end of result 
			cr.reset(result);
			int inserted = 0;
			while ((cr.prev()) && !inserted)  {
				if (*cl >= *cr) {
					cr.insert(*cl);
					inserted = 1;
				}
			}
			if (!inserted)
				result->push(*cl);
		}
	}	


	return result;
}

/*
 * my_tt_free() - Wrap tt_free().
 */
void
my_tt_free( caddr_t p ) {
	if (exercise_tt_free_bug) {
		tt_free(p);
	}
}

/*
 * my_tt_release() - Wrap tt_release().
 */
void
my_tt_release( int mark ) {
	if (exercise_tt_free_bug) {
		tt_release(mark);
	}
}


