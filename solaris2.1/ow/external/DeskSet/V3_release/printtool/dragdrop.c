#ifndef lint
static char sccsid[]="@(#)dragdrop.c	1.26 17 Aug 1992 Copyr 1987-1990 Sun Micro";
#endif

/*
 * Copyright (c) 1986, 1987, 1988 by Sun Microsystems, Inc.
 */

#include <sys/param.h> /* MAXPATHLEN (include types.h if removed) */
#ifdef SVR4
#include <dirent.h>
#include <netdb.h>
#else
#include <sys/dir.h>   /* MAXNAMLEN */
#endif SVR4
#include <sys/stat.h>

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <X11/X.h>
#include <xview/defaults.h>
#include <xview/font.h>
#include <xview/notice.h>
#include <xview/frame.h>
#include <xview/xview.h>
#include <xview/scrollbar.h>
#include <xview/panel.h>
#include <xview/dragdrop.h>
#include <xview/xv_xrect.h>
#include "../ce/ce.h"
#include "../ce/ce_err.h"
#include "printtool.h"

#define Min(a,b) (a > b ? b : a)
#define Max(a,b) (a > b ? a : b)

/* Temp buffer size for managing INCR transfers thru 
   the selection service */

#define XFER_BUFSIZ	5000

static Atom	current_type;

#define TARGET_RESPONSE         0x1
#define HOST_RESPONSE           0x2
#define TRANSPORT_RESPONSE      0x4
#define FILE_NAME_RESPONSE      0x8
#define DATA_LABEL_RESPONSE     0x10
#define BYTES_REQUESTED         0x20
#define BYTES_XFERRED           0x40


#define RESPONSE_LEVEL_1        0x1f
#define RESPONSE_LEVEL_2        0x7f


typedef struct {
		char	*data;
		int	alloc_size;
		int	bytes_used;
		} CHAR_BUF;

/* context structure for describing the current 
   drag/drop action */

typedef struct {
                Atom            *target_list;
                int             num_targets;
                Atom            *transport_list;
                int             num_transports;
                char            *data_label;
                int             object_count;
                char            *source_host;
                char            *source_filename;
                Atom            chosen_target;
                Atom            chosen_transport;
                int             transfer_state;
                int             processing_stream;
                int             state_mask;
                int             stop_hit;
                int             objects_transferred;
		char		tmpfile_name[20];
		FILE		*fd;
                } DND_CONTEXT;


static char		Hostname[MAXHOSTNAMELEN];
static DND_CONTEXT	*D;
static int		debug_on = 0;

#define DEBUG_FLAG debug_on
#include "debug.h"

typedef struct Printtool_Struct *PTO ;  /* printtool object */
extern PTO pto ; 		/* ptr to printtool object */

static Atom text_atom;
static Atom incr_atom;
static Atom targets_atom;
static Atom length_atom;
static Atom host_atom;
static Atom file_name_atom;
static Atom atm_file_name_atom;
static Atom delete_atom;
static Atom selection_end_atom;
static Atom data_label_atom;
static Atom alternate_transport_atom;
static Atom available_types_atom;
static Atom enumeration_count_atom;
static Atom enumeration_item_atom;
static Atom null_atom;


Xv_drop_site    	Drop_site;
Selection_requestor	Sel;
Xv_Server		My_server;

atom_in_list(atom, atom_list, length)

Atom	atom;
Atom	*atom_list;
int	length;

{
	int	i;

	if (!atom_list)
		return(False);

	for (i = 0; i < length; i++)
		if (atom_list[i] == atom)
			return(True);

	return(False);
}

/* Clears the context block in preparation for 
   a new drag/drop transaction */

clear_context(dnd_ptr, all_state)

DND_CONTEXT	*dnd_ptr;

{
	if (dnd_ptr->target_list)
		free(dnd_ptr->target_list);
	dnd_ptr->target_list = NULL;

	dnd_ptr->num_targets = 0;

	if (all_state)
	{
		dnd_ptr->objects_transferred = 0;
		dnd_ptr->object_count = 0;
	}

	if (dnd_ptr->transport_list)
		free(dnd_ptr->transport_list);
	dnd_ptr->transport_list = NULL;

	dnd_ptr->num_transports = 0;
	if (dnd_ptr->data_label)
		free(dnd_ptr->data_label);
	dnd_ptr->data_label = NULL;

	if (dnd_ptr->source_host)
		free(dnd_ptr->source_host);
	dnd_ptr->source_host = NULL;

	if (dnd_ptr->source_filename)
		free(dnd_ptr->source_filename);
	dnd_ptr->source_filename = NULL;

	dnd_ptr->chosen_target = 0;
	dnd_ptr->chosen_transport = 0;

	dnd_ptr->state_mask = 0;
	dnd_ptr->stop_hit = 0;
	dnd_ptr->processing_stream = 0;
	dnd_ptr->tmpfile_name[0] = 0;
	dnd_ptr->fd = 0;
}

CHAR_BUF *
buf_alloc()

{
	CHAR_BUF	*ptr;

	if (!(ptr = (CHAR_BUF *) calloc(1, sizeof(CHAR_BUF))))
		return(NULL);

	if (!(ptr->data = (char *) malloc(10000)))
	{
		free(ptr);
		return(NULL);
	}

	ptr->alloc_size = 10000;
	ptr->bytes_used = 0;

	return(ptr);
}

buf_append(ptr, data, bytes)

CHAR_BUF	*ptr;
char		*data;
int		bytes;

{
	int	increment;
	char	*new_block;

	if ((ptr->alloc_size - ptr->bytes_used) > bytes)
	{
		/* we have enough allocated memory space to 
		   just copy the bytes in */

		strncpy(&(ptr->data[ptr->bytes_used]), data, bytes);
		ptr->bytes_used += bytes;
		return(0);
	}
	else
	{
		/* we have to allocate enough memory */

		increment = Max(10000, bytes);
		new_block = (char *) realloc(ptr->data, ptr->alloc_size + increment);
		if (!new_block)
			return(1);
		else
		{
			ptr->data = new_block;
			strncpy(&(ptr->data[ptr->bytes_used]), data, bytes);
			ptr->bytes_used += bytes;
			ptr->alloc_size += increment;

			return(0);
		}
	}
}

buf_free(ptr)

CHAR_BUF	*ptr;

{
	if (!ptr)
		return;

	if (ptr->data)
		free(ptr->data);

	free(ptr);
}


/* Huge monolithic routine that processes all the replies 
   to the questions that I ask about the current drag/drop 
   selection.  These requests are made in groups, and the 
   routine contains a state machine whose current state is stored 
   in the D block.  This routine updates the 
   state machine as replies, or failed replies come in.  
   Changes in state may require issuing new requests for data, 
   which are processed by this same routine.  */

/*ARGSUSED*/
static void
printtool_reply_proc ( sel_req, target, type, replyBuf, len, format )

Selection_requestor  	sel_req;
Atom   			target;
Atom   			type;
Xv_opaque   		replyBuf;
unsigned long  		len;
int    			format;
{
	char	*atom_name;
	char	*target_name;
	int	*err_ptr = (int *) replyBuf;
	char	*char_buf = (char *) replyBuf;
	int	old_length;
	Event	event;
	int	end_enum_context = -1;
	int	print_file();

	/* try to turn the type and target atoms into 
	   some useful text for debugging. */

	if (debug_on)
	{
		if (type > 0)
			atom_name = XGetAtomName((Display *) xv_get(My_server, XV_DISPLAY), type);
		else
			atom_name = "[None]";
		if (target > 0)
			target_name = XGetAtomName((Display *) xv_get(My_server, XV_DISPLAY), target);
		else
			target_name = "[None]";

		DP(("printtool_reply_proc: type = %s/%d, target %s/%d\n",
			atom_name, type, target_name, target));
		DP(("                      len = %d, format = %d, buf = %d, state %x\n",
			len, format, err_ptr, D->state_mask));
	}

	/* Simply processing the return from the termination 
	   request.  No action necessary */

	if ((target == selection_end_atom) || (target == enumeration_item_atom))
		return;

	if ((len == SEL_ERROR) && ((*err_ptr) == SEL_BAD_CONVERSION))
	{
		/* a conversion of some type failed.  Mark
		   the state variable */

		if (target == targets_atom)
			D->state_mask |= TARGET_RESPONSE;
		else if (target == host_atom)
			D->state_mask |= HOST_RESPONSE;
		else if (target == alternate_transport_atom)
			D->state_mask |= TRANSPORT_RESPONSE;
		else if (target == file_name_atom)
			D->state_mask |= FILE_NAME_RESPONSE;
		else if (target == data_label_atom)
			D->state_mask |= DATA_LABEL_RESPONSE;
	}
	else if (len == SEL_ERROR)
	{
		/* Some internal error happened as a result of 
		   an earlier posted request.  Tell the user. */

		switch (*err_ptr) {
		case SEL_BAD_PROPERTY :
		        xv_set(pto->frame, FRAME_LEFT_FOOTER, "ReplyProc: Bad property!", 0);
          		break;
      		case SEL_BAD_TIME:
          		xv_set(pto->frame, FRAME_LEFT_FOOTER, "ReplyProc: Bad time!", 0);
          		break;
      		case SEL_BAD_WIN_ID:
          		xv_set(pto->frame, FRAME_LEFT_FOOTER, "ReplyProc: Bad window id!", 0);
          		break;
      		case SEL_TIMEDOUT:
          		xv_set(pto->frame, FRAME_LEFT_FOOTER, "ReplyProc: Timed out!", 0);
          		break;
      		case SEL_PROPERTY_DELETED:
          		xv_set(pto->frame, FRAME_LEFT_FOOTER, "ReplyProc: Property deleted!", 0);
          		break;
      		case SEL_BAD_PROPERTY_EVENT:
          		xv_set(pto->frame, FRAME_LEFT_FOOTER, "ReplyProc: Bad property event!", 0);
          		break;
		}
		stop_dragdrop();
		return;
	}
	else if (type == incr_atom)
		D->processing_stream = TRUE;
    	else if ((target == XA_STRING) || (target == text_atom))
	{
		/* data stream coming thru */

		if (len && !D->stop_hit)
		{
			/* The length is non-zero, so data, and 
			   not the end of transmission */

			if (!D->tmpfile_name[0])
			{
				strcpy(D->tmpfile_name, "/tmp/prtXXXXXX");
				mktemp(D->tmpfile_name);
				D->fd = fopen(D->tmpfile_name, "w");
			}

			fwrite(char_buf, 1, len, D->fd);

			if (!D->processing_stream)
			{

				fclose(D->fd);

				/*
                	 	 * we tell the source that we are all done.
                 		 */
 
DP(("should print object number %d of %d, data_label: %s, tmpfile: %s\n", 
					D->objects_transferred + 1, 
					D->object_count, 
					D->data_label,
					D->tmpfile_name));

				print_file(D->tmpfile_name, D->data_label ? D->data_label : (char *) -1);

				unlink(D->tmpfile_name);

				D->state_mask |= BYTES_XFERRED;
			}
		}
	    	else if (D->processing_stream)
		{
			/* The length was 0, so we have the 
			   end of a data transmission */

			fclose(D->fd);
 
		DP(("should print object number %d of %d, data_label: %s\n", 
				D->objects_transferred, 
				D->object_count, 
				D->data_label));

			print_file(D->tmpfile_name, D->data_label ? D->data_label : (char *) -1);

			unlink(D->tmpfile_name);

			D->state_mask |= BYTES_XFERRED;

		}
		else
		{
 
			stop_dragdrop();
			return;
		}
	}
	else if (target == targets_atom)
	{
		if (len)
		{
			if (D->target_list &&
				!D->processing_stream)
			{
				free(D->target_list);
				D->target_list = NULL;
			}

			if (!D->target_list)
			{
				D->target_list = (Atom *)
					malloc(len * sizeof(Atom));
				memcpy((char *) D->target_list, char_buf,
					len * sizeof(Atom));
				if (!D->processing_stream) {
					D->state_mask |=
						TARGET_RESPONSE;
				}
			}
			else
			{
				D->target_list = (Atom *)
					realloc(D->target_list,
					D->num_targets * sizeof(Atom) + len * sizeof(Atom));
				memcpy((char *) &D->target_list[
					D->num_targets - 1],
					char_buf, len * sizeof(Atom));
			}
		}
		else
		{
			D->state_mask |= TARGET_RESPONSE;
			D->processing_stream = FALSE;
		}

		D->num_targets += len;
	}
	else if (target == alternate_transport_atom)
	{
		if (len)
		{
			if (D->transport_list &&
				!D->processing_stream)
			{
				free(D->transport_list);
				D->transport_list = NULL;
			}

			if (!D->transport_list)
			{
				D->transport_list = (Atom *)
					malloc(len * sizeof(Atom));
				memcpy((char *) D->transport_list, char_buf,
					len * sizeof(Atom));
				if (!D->processing_stream) {
					D->state_mask |=
						TRANSPORT_RESPONSE;
				}
			}
			else
			{
				D->transport_list = (Atom *)
					realloc(D->transport_list,
					D->num_transports * sizeof(Atom) +
						len * sizeof(Atom));
				memcpy((char *) &D->
					transport_list[D->num_transports - 1],
					char_buf, len * sizeof(Atom));
			}
		}
		else
		{
			D->state_mask |= TRANSPORT_RESPONSE;
			D->processing_stream = FALSE;
		}

		D->num_transports += len;
	}
	else if (target == host_atom)
	{
		if (len)
		{
			if (D->source_host && !D->processing_stream)
			{
				free(D->source_host);
				D->source_host = NULL;
			}

			if (!D->source_host)
			{
				D->source_host = (char *)
					malloc(len + 1);
				memcpy(D->source_host, char_buf, len);
				D->source_host[len] = NULL;
				if (!D->processing_stream)
					D->state_mask |= HOST_RESPONSE;
			}
			else
			{
				old_length = strlen(D->source_host);
				D->source_host = (char *) realloc(D->source_host, old_length + len + 1);
				memcpy(&D->source_host[old_length], char_buf, len);
				D->source_host[old_length + len] = NULL;
			}
		}
		else
		{
			D->state_mask |= HOST_RESPONSE;
			D->processing_stream = FALSE;
		}
	}
	else if (target == file_name_atom)
	{
		if (len)
		{
			if (D->source_filename && !D->processing_stream)
			{
				free(D->source_filename);
				D->source_filename = NULL;
			}

			if (!D->source_filename)
			{
				D->source_filename = (char *)
					malloc(len + 1);
				memcpy(D->source_filename, char_buf, len);
				D->source_filename[len] = NULL;
				if (!D->processing_stream)
					D->state_mask |= FILE_NAME_RESPONSE;
			}
			else
			{
				old_length = strlen(D->source_filename);
				D->source_filename = (char *) realloc(D->source_filename, old_length + len + 1);
				memcpy(&D->source_filename[old_length], char_buf, len);
				D->source_filename[old_length + len] = NULL;
			}
		}
		else
		{
			D->state_mask |= FILE_NAME_RESPONSE;
			D->processing_stream = FALSE;
		}
	}
	else if (target == data_label_atom)
	{
		if (len)
		{
			if (D->data_label && !D->processing_stream)
			{
				free(D->data_label);
				D->data_label = NULL;
			}

			if (!D->data_label)
			{
				D->data_label = (char *)
					malloc(len + 1);
				memcpy(D->data_label, char_buf, len);
				D->data_label[len] = NULL;
				if (!D->processing_stream)
					D->state_mask |= DATA_LABEL_RESPONSE;
			}
			else
			{
				old_length = strlen(D->data_label);
				D->data_label = (char *) realloc(D->data_label, old_length + len + 1);
				memcpy(&D->data_label[old_length], char_buf, len);
				D->data_label[old_length + len] = NULL;
			}
		}
		else
		{
			D->state_mask |= DATA_LABEL_RESPONSE; 
			D->processing_stream = FALSE;
		}
	}
	else
		return;

	if (D->state_mask == RESPONSE_LEVEL_1)
	{
		DP(("first batch of replies processed, asking for second\n"));

                if ((!atom_in_list(XA_STRING, D->target_list, D->num_targets)) &&
                    (!atom_in_list(atm_file_name_atom, D->transport_list, D->num_transports)) &&
                    (!atom_in_list(text_atom, D->target_list, D->num_targets)))

		{
			notice_prompt(pto->frame, &event,
				NOTICE_MESSAGE_STRINGS,
				MGET("The sourcing application cannot\nsend data that Print Tool can operate on.\nThe drop operation has been cancelled."),
				0,
				NOTICE_BUTTON_NO, "Continue",
				0);
			
			stop_dragdrop();
			return;
		}

		if (!atom_in_list(XA_STRING, D->target_list, D->num_targets))
			D->chosen_target = text_atom;
		else
			D->chosen_target = XA_STRING;
	
		/* determine what sort of data we have coming */
		/* get the host name to go with the file name */
	
		if (atom_in_list(atm_file_name_atom, D->transport_list, D->num_transports) && 
		   D->source_filename)
		{
			if (!strcoll(Hostname, D->source_host))
			{
				/* life is hunky dory.  Use the 
				   file name in place. */

 
				print_file(D->source_filename, NULL);

		DP(("should print object number %d of %d, host: %s, name: %s\n",
					D->objects_transferred, 
					D->object_count, 
					D->source_host, 
					D->source_filename));

				D->objects_transferred++;
				if (D->objects_transferred < D->object_count)
				{
					clear_context(D, FALSE);
					begin_item_transfer();
					return;
				}
				else
				{
					stop_dragdrop();
					return;
				}
			}
		}
		/* we have to deal with a data stream */
	
		DP(("asking for data stream, target %d (%s)\n",
			D->chosen_target,
			xv_get(My_server, SERVER_ATOM_NAME,
			D->chosen_target)));

		xv_set(Sel,
			SEL_REPLY_PROC, printtool_reply_proc,
			SEL_TYPES, 
				enumeration_item_atom,
				D->chosen_target, 
				enumeration_item_atom,
				0,

			SEL_TYPE_INDEX, 0,
				SEL_PROP_TYPE, XA_INTEGER,
				SEL_PROP_DATA, &D->objects_transferred,
				SEL_PROP_FORMAT, 32,
				SEL_PROP_LENGTH, 1,
			SEL_TYPE_INDEX, 2,
				SEL_PROP_TYPE, XA_INTEGER,
				SEL_PROP_DATA, &end_enum_context,
				SEL_PROP_FORMAT, 32,
				SEL_PROP_LENGTH, 1,

			0 );
	
		sel_post_req(Sel);

		D->state_mask |= BYTES_REQUESTED;

	}
	else if (D->state_mask == RESPONSE_LEVEL_2)
	{

		D->objects_transferred++;
		if (D->objects_transferred < D->object_count)
		{
			clear_context(D, FALSE);
			begin_item_transfer();
		}
		else
		{
			stop_dragdrop();
			return;
		}
	}

}


/* Stop the drag and drop operation.  Converts _SUN_SELECTION_END 
   on the current selection, signaling the end, and then 
   puts the rest of the application back to normal. */

stop_dragdrop()

{
	DP(("stop_dragdrop called\n"));

	/* Signal termination of transaction */

	xv_set(Sel,
		SEL_REPLY_PROC, printtool_reply_proc,
		SEL_TYPES, 
			selection_end_atom, 
			0,
		0 );

	sel_post_req(Sel);

	clear_context(D, TRUE);

	/* taken out the code to put drop site method back - 2/26/92 */
}


begin_item_transfer()

{
	int	end_enum_context = -1;

	xv_set(Sel,
		SEL_REPLY_PROC, printtool_reply_proc,
		SEL_TYPES, 
			enumeration_item_atom,
			targets_atom,
			host_atom,
			alternate_transport_atom, 
			file_name_atom,
			data_label_atom,    
			enumeration_item_atom,
			0,

		SEL_TYPE_INDEX, 0,
			SEL_PROP_TYPE, XA_INTEGER,
			SEL_PROP_DATA, &D->objects_transferred,
			SEL_PROP_FORMAT, 32,
			SEL_PROP_LENGTH, 1,
		SEL_TYPE_INDEX, 6,
			SEL_PROP_TYPE, XA_INTEGER,
			SEL_PROP_DATA, &end_enum_context,
			SEL_PROP_FORMAT, 32,
			SEL_PROP_LENGTH, 1,

		0 );

	sel_post_req(Sel); 
}

/*ARGSUSED*/
load_from_dragdrop(server, event)

Xv_Server	server;
Event		*event;

{
	int	length, format;
	int	*count_ptr;

	if (debug_on) {
		printf("load_from_dragdrop: called\n");
	}


	/* clear the left footer for new response status */

	xv_set(pto->frame, FRAME_LEFT_FOOTER, "", 0);

	/* taken out the code to save the user method since it's not needed - 2/26/92 */

	clear_context(D, TRUE);

	xv_set(Sel, SEL_TYPE, enumeration_count_atom, 0);

	count_ptr = (int *) xv_get(Sel, SEL_DATA, &length, &format);

	if ((length <= 0) || !count_ptr)
	{
		/* not supporting enumeration count is not necessarily 
		   fatal.  We just assume 1. */

		D->object_count = 1;
	}
	else
	{
		D->object_count = *count_ptr;
	}

	if (debug_on)
		printf("holder had %d items\n", D->object_count);

	begin_item_transfer();

	if (debug_on) {
		printf("load_from_dragdrop: after sel_post_req\n");
	}

}


/*ARGSUSED*/
int
load_event_proc(item, value, event)

Panel_item              item;
unsigned int		value;
Event                   *event;

{
       	Xv_Server       server = XV_SERVER_FROM_WINDOW(event_window(event));

	switch (event_action(event)) {

	case ACTION_DRAG_COPY:
	case ACTION_DRAG_MOVE:

                /* If the user dropped over an acceptable
                 * drop site, the owner of the drop site will
                 * be sent an ACTION_DROP_{COPY, MOVE} event.
                 */

		event->action = ACTION_DRAG_COPY;

                /* To acknowledge the drop and to associate the                                 * rank of the source's selection to our
                 * requestor selection object, we call
                 * dnd_decode_drop().
                 */

        	if (value != XV_ERROR) 
		{
 			/*We can use the macro dnd_site_id() to access
                         * the site id of the drop site that was
                         * dropped on.
                         */

               	   load_from_dragdrop(server, event);

        	} 
		else
		{
			if (debug_on)
            			printf ("drop error\n");
			return (XV_OK);
		}
	}
	return(XV_ERROR);
}


init_dragdrop()

{
	My_server = XV_SERVER_FROM_WINDOW(pto->frame);
	gethostname(Hostname, MAXHOSTNAMELEN);

	text_atom = xv_get(My_server, SERVER_ATOM, "TEXT");
	incr_atom = xv_get(My_server, SERVER_ATOM, "INCR");
	targets_atom = xv_get(My_server, SERVER_ATOM, "TARGETS");
	length_atom = xv_get(My_server, SERVER_ATOM, "LENGTH");
	host_atom = xv_get(My_server, SERVER_ATOM, "_SUN_FILE_HOST_NAME");
	file_name_atom = xv_get(My_server, SERVER_ATOM, "FILE_NAME");
	atm_file_name_atom = xv_get(My_server, SERVER_ATOM, "_SUN_ATM_FILE_NAME");
	delete_atom = xv_get(My_server, SERVER_ATOM, "DELETE");
	selection_end_atom = xv_get(My_server, SERVER_ATOM, "_SUN_SELECTION_END");
	data_label_atom = xv_get(My_server, SERVER_ATOM, "_SUN_DATA_LABEL");
	alternate_transport_atom = xv_get(My_server, SERVER_ATOM, "_SUN_ALTERNATE_TRANSPORT_METHODS");
	available_types_atom = xv_get(My_server, SERVER_ATOM, "_SUN_AVAILABLE_TYPES");

	enumeration_count_atom = xv_get(My_server, SERVER_ATOM, "_SUN_ENUMERATION_COUNT");
	enumeration_item_atom = xv_get(My_server, SERVER_ATOM, "_SUN_ENUMERATION_ITEM");
	null_atom = xv_get(My_server, SERVER_ATOM, "NULL");
	current_type = NULL;

	D = (DND_CONTEXT *) malloc(sizeof(DND_CONTEXT));
	memset((char *) D, NULL, sizeof(DND_CONTEXT));

	
	Sel = (Selection_requestor) 
			xv_get (pto->drop_site_i, PANEL_DROP_SEL_REQ);

}

