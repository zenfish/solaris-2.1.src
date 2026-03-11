#ifndef lint
static  char sccsid[] = "@(#)dragdrop.c 1.16 91/11/15 Copyr 1991 Sun Microsystems, Inc.";
#endif

/*
 * Copyright (c) 1986, 1987, 1988 by Sun Microsystems, Inc.
 */

#include <sys/param.h> /* MAXPATHLEN (include types.h if removed) */
#include <sys/stat.h>

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#ifdef SVR4
#include <netdb.h>
#include <sys/utsname.h> /* SYS_NMLN */
#include <sys/systeminfo.h>
#else
#include <sys/dir.h>   /* MAXNAMLEN */
#endif "SVR4"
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
#include "util.h"
#include "calendar.h"
#include "gettext.h"

#define Min(a,b) (a > b ? b : a)
#define Max(a,b) (a > b ? a : b)

/* Temp buffer size for managing INCR transfers thru 
   the selection service */

#define TARGET_RESPONSE         0x1
#define HOST_RESPONSE           0x2
#define TRANSPORT_RESPONSE      0x4
#define FILE_NAME_RESPONSE      0x8
#define BYTES_REQUESTED         0x10
#define BYTES_XFERRED           0x20


#define RESPONSE_LEVEL_1        0xf
#define RESPONSE_LEVEL_2        0x3f


/* context structure for describing the current 
   drag/drop action */

typedef struct {
                Atom            *target_list;
                int             num_targets;
                Atom            *transport_list;
                int             num_transports;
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

typedef struct {
		Atom text;
		Atom incr;
		Atom targets;
		Atom length;
		Atom host;
		Atom file_name;
		Atom atm_file_name;
		Atom delete;
		Atom selection_end;
		Atom alternate_transport;
		Atom available_types;
		Atom enumeration_count;
		Atom enumeration_item;
		Atom null;
		}Atom_list;

static Atom_list	*A;

extern Calendar        *calendar;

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


/* Huge monolithic routine that processes all the replies 
   to the questions that I ask about the current drag/drop 
   selection.  These requests are made in groups, and the 
   routine contains a state machine whose current state is stored 
   in the D block.  This routine updates the 
   state machine as replies, or failed replies come in.  
   Changes in state may require issuing new requests for data, 
   which are processed by this same routine.  */

/* ARGSUSED */
static void
cm_reply_proc ( sel_req, target, type, replyBuf, len, format )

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

	/* try to turn the type and target atoms into 
	   some useful text for debugging. */

	if (debug_on)
	{
		if (type > 0)
			atom_name = XGetAtomName((Display*)xv_get(My_server, XV_DISPLAY), type);
		else
			atom_name = "[None]";
		if (target > 0)
			target_name = XGetAtomName((Display*)xv_get(My_server, XV_DISPLAY), target);
		else
			target_name = "[None]";

		printf("entered reply proc, type name  = %s, type atom = %d\n target_name = %s, target atom = %d\n len = %d, format = %d, buf = %d\nstate = %d\n",
		atom_name, type, target_name, target, len, format, err_ptr, D->state_mask);
	}

	/* Simply processing the return from the termination 
	   request.  No action necessary */

	if ((target == A->selection_end) || (target == A->enumeration_item))
		return;

	if ((len == SEL_ERROR) && ((*err_ptr) == SEL_BAD_CONVERSION))
	{
		/* a conversion of some type failed.  Mark
		   the state variable */

		if (target == A->targets)
			D->state_mask |= TARGET_RESPONSE;
		else if (target == A->host)
			D->state_mask |= HOST_RESPONSE;
		else if (target == A->alternate_transport)
			D->state_mask |= TRANSPORT_RESPONSE;
		else if (target == A->file_name)
			D->state_mask |= FILE_NAME_RESPONSE;
	}
	else if (len == SEL_ERROR)
	{
		/* Some internal error happened as a result of 
		   an earlier posted request.  Tell the user. */

		switch (*err_ptr) {
		case SEL_BAD_PROPERTY :
		        xv_set(calendar->frame, FRAME_LEFT_FOOTER,  EGET("ReplyProc: Bad property!") , 0);
          		break;
      		case SEL_BAD_TIME:
          		xv_set(calendar->frame, FRAME_LEFT_FOOTER,  EGET("ReplyProc: Bad time!") , 0);
          		break;
      		case SEL_BAD_WIN_ID:
          		xv_set(calendar->frame, FRAME_LEFT_FOOTER,  EGET("ReplyProc: Bad window id!") , 0);
          		break;
      		case SEL_TIMEDOUT:
          		xv_set(calendar->frame, FRAME_LEFT_FOOTER,  EGET("ReplyProc: Timed out!") , 0);
          		break;
      		case SEL_PROPERTY_DELETED:
          		xv_set(calendar->frame, FRAME_LEFT_FOOTER,  EGET("ReplyProc: Property deleted!") , 0);
          		break;
      		case SEL_BAD_PROPERTY_EVENT:
          		xv_set(calendar->frame, FRAME_LEFT_FOOTER,  EGET("ReplyProc: Bad property event!") , 0);
          		break;
		}
		stop_dragdrop();
		return;
	}
	else if (type == A->incr)
		D->processing_stream = TRUE;
    	else if ((target == XA_STRING) || (target == A->text))
	{
		/* data stream coming thru */

		if (len && !D->stop_hit)
		{
			/* The length is non-zero, so data, and 
			   not the end of transmission */

			if (!D->tmpfile_name[0])
			{
				cm_strcpy(D->tmpfile_name, "/tmp/cmmXXXXXX");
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
 
				drag_load_proc(D->tmpfile_name);

				unlink(D->tmpfile_name);

				D->state_mask |= BYTES_XFERRED;
			}
		}
	    	else if (D->processing_stream)
		{
			/* The length was 0, so we have the 
			   end of a data transmission */

			fclose(D->fd);
 
			drag_load_proc(D->tmpfile_name);
			unlink(D->tmpfile_name);
 
			D->state_mask |= BYTES_XFERRED;

		}
		else
		{
 
			stop_dragdrop();
			return;
		}
	}
	else if (target == A->targets)
	{
		if (len)
		{
			if (D->target_list && !D->processing_stream)
			{
				free(D->target_list);
				D->target_list = NULL;
			}

			if (!D->target_list)
			{
				D->target_list = (Atom *) malloc(len * 4);
				memcpy((char*)D->target_list, (char*)replyBuf, len * 4);
				if (!D->processing_stream)
					D->state_mask |= TARGET_RESPONSE;
			}
			else
			{
				D->target_list = (Atom *) realloc(D->target_list, D->num_targets * 4 + len * 4);
				memcpy((char*)&D->target_list[D->num_targets - 1], (char*)replyBuf, len * 4);
			}
		}
		else
		{
			D->state_mask |= TARGET_RESPONSE;
			D->processing_stream = FALSE;
		}

		D->num_targets += len;
	}
	else if (target == A->alternate_transport)
	{
		if (len)
		{
			if (D->transport_list && !D->processing_stream)
			{
				free(D->transport_list);
				D->transport_list = NULL;
			}

			if (!D->transport_list)
			{
				D->transport_list = (Atom *) malloc(len * 4);
				memcpy((char*)D->transport_list, (char*)replyBuf, len * 4);
				if (!D->processing_stream)
					D->state_mask |= TRANSPORT_RESPONSE;
			}
			else
			{
				D->transport_list = (Atom *) realloc(D->transport_list, D->num_transports * 4 + len * 4);
				memcpy((char*)&D->transport_list[D->num_transports - 1], (char*)replyBuf, len * 4);
			}
		}
		else
		{
			D->state_mask |= TRANSPORT_RESPONSE;
			D->processing_stream = FALSE;
		}

		D->num_transports += len;
	}
	else if (target == A->host)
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
				D->source_host = (char *) malloc(len + 1);
				memcpy(D->source_host, (char*)replyBuf, len);
				D->source_host[len] = NULL;
				if (!D->processing_stream)
					D->state_mask |= HOST_RESPONSE;
			}
			else
			{
				old_length = cm_strlen(D->source_host);
				D->source_host = (char *) realloc(D->source_host, old_length + len + 1);
				memcpy(&D->source_host[old_length], (char*)replyBuf, len);
				D->source_host[old_length + len] = NULL;
			}
		}
		else
		{
			D->state_mask |= HOST_RESPONSE;
			D->processing_stream = FALSE;
		}
	}
	else if (target == A->file_name)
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
				D->source_filename = (char *) malloc(len + 1);
				memcpy(D->source_filename, (char*)replyBuf, len);
				D->source_filename[len] = NULL;
				if (!D->processing_stream)
					D->state_mask |= FILE_NAME_RESPONSE;
			}
			else
			{
				old_length = cm_strlen(D->source_filename);
				D->source_filename = (char *) realloc(D->source_filename, old_length + len + 1);
				memcpy(&D->source_filename[old_length], (char*)replyBuf, len);
				D->source_filename[old_length + len] = NULL;
			}
		}
		else
		{
			D->state_mask |= FILE_NAME_RESPONSE;
			D->processing_stream = FALSE;
		}
	}
	else
		return;

	if (D->state_mask == RESPONSE_LEVEL_1)
	{
		if (debug_on)
			printf("first batch of replies processed, asking for second\n");

                if ((!atom_in_list(XA_STRING, D->target_list, D->num_targets)) &&
                    (!atom_in_list(A->atm_file_name, D->transport_list, D->num_targets)) &&
                    (!atom_in_list(A->text, D->target_list, D->num_targets)))

		{
			notice_prompt(calendar->frame, &event,
				NOTICE_MESSAGE_STRINGS,
				 MGET("The sourcing application cannot\nsend data that Calendar Manager can operate on.\nThe drop operation has been cancelled.") ,
				0,
				NOTICE_BUTTON_NO,  LGET("Continue") ,
				0);
			
			stop_dragdrop();
			return;
		}

		if (!atom_in_list(XA_STRING, D->target_list, D->num_targets))
			D->chosen_target = A->text;
		else
			D->chosen_target = XA_STRING;
	
		/* determine what sort of data we have coming */
		/* get the host name to go with the file name */
	
		if (atom_in_list(A->atm_file_name, D->transport_list, D->num_transports) && 
		   D->source_filename)
		{
			if (!strcmp(Hostname, D->source_host))
			{
				/* life is hunky dory.  Use the 
				   file name in place. */

 
				drag_load_proc(D->source_filename);

				D->objects_transferred++;
				if (D->objects_transferred < D->object_count)
				{
					clear_context(D, FALSE);
					begin_item_transfer();
					return;
				}
				stop_dragdrop();
				return;
			}
		}
		/* we have to deal with a data stream */
	
		if (debug_on)
			printf("asking for data stream\n");

		xv_set(Sel,
			SEL_REPLY_PROC, cm_reply_proc,
			SEL_TYPES, 
				A->enumeration_item,
				D->chosen_target, 
				A->enumeration_item,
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
			return;
		}
		stop_dragdrop();
		return;
	}

}


/* Stop the drag and drop operation.  Converts _SUN_SELECTION_END 
   on the current selection, signaling the end, and then 
   puts the rest of the application back to normal. */

stop_dragdrop()

{
	if (debug_on)
			printf("stop_dragdrop called\n");

	/* Signal termination of transaction */

	xv_set(Sel,
		SEL_REPLY_PROC, cm_reply_proc,
		SEL_TYPES, 
			A->selection_end, 
			0,
		0 );

	sel_post_req(Sel);

	/* reactivate the drop site */

	drop_site_on();
 	
	clear_context(D, TRUE);
}


drop_site_on()

{
	Rect	*canvas_rect = (Rect *) xv_get(calendar->canvas, WIN_RECT);
	Rect	absolute_rect;

	absolute_rect.r_left = 0;
	absolute_rect.r_top = 0;
	absolute_rect.r_width = canvas_rect->r_width;
	absolute_rect.r_height = canvas_rect->r_height;

	xv_set(Drop_site,
		DROP_SITE_DELETE_REGION, NULL,
	 	DROP_SITE_REGION, &absolute_rect,
		0);
}

begin_item_transfer()

{
	int	end_enum_context = -1;

	xv_set(Sel,
		SEL_REPLY_PROC, cm_reply_proc,
		SEL_TYPES, 
			A->enumeration_item,
			A->targets,
			A->host,
			A->alternate_transport, 
			A->file_name,
			A->enumeration_item,
			0,

		SEL_TYPE_INDEX, 0,
			SEL_PROP_TYPE, XA_INTEGER,
			SEL_PROP_DATA, &D->objects_transferred,
			SEL_PROP_FORMAT, 32,
			SEL_PROP_LENGTH, 1,
		SEL_TYPE_INDEX, 5,
			SEL_PROP_TYPE, XA_INTEGER,
			SEL_PROP_DATA, &end_enum_context,
			SEL_PROP_FORMAT, 32,
			SEL_PROP_LENGTH, 1,

		0 );

	sel_post_req(Sel); 
}

/* ARGSUSED */
load_from_dragdrop(server, event)

Xv_Server	server;
Event		*event;

{
	int	length, format;
	int	*count_ptr;


	if (debug_on) {
		printf("load_from_dragdrop: called\n");
	}


	/* deactivate the drop site */

	xv_set(Drop_site,
		DROP_SITE_DELETE_REGION, NULL,
		0);

	/* clear the left footer for new response status */

	xv_set(calendar->frame, FRAME_LEFT_FOOTER, "", 0);

	clear_context(D, TRUE);

	xv_set(Sel, SEL_TYPE, A->enumeration_count, 0);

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

load_event_proc(event)

Event                   *event;

{
        /* If the user dropped over an acceptable
         * drop site, the owner of the drop site will
         * be sent an ACTION_DROP_{COPY, MOVE} event.
         */

        /* To acknowledge the drop and to associate the
         * rank of the source's selection to our
         * requestor selection object, we call
         * dnd_decode_drop().
         */

	if (debug_on)
		printf("entered load_event_proc\n");

       	if (dnd_decode_drop(Sel, event) != XV_ERROR) 
	{
 		/*We can use the macro dnd_site_id() to access
                        * the site id of the drop site that was
                        * dropped on.
                        */

       		if (dnd_site_id(event) == 1)
               		load_from_dragdrop(My_server, event);

       	} 
	else
	{
		if (debug_on)
       			printf ("drop error\n");
	}
}
init_dragdrop()

{

	My_server = XV_SERVER_FROM_WINDOW(calendar->frame);
#ifdef SVR4
        (void)sysinfo(SI_HOSTNAME, Hostname, MAXHOSTNAMELEN);
#else
	(void)gethostname(Hostname, MAXHOSTNAMELEN);
#endif "SVR4"

	A = (Atom_list *) malloc(sizeof(Atom_list));

	A->text = xv_get(My_server, SERVER_ATOM, "TEXT");
	A->incr = xv_get(My_server, SERVER_ATOM, "INCR");
	A->targets = xv_get(My_server, SERVER_ATOM, "TARGETS");
	A->length = xv_get(My_server, SERVER_ATOM, "LENGTH");
	A->host = xv_get(My_server, SERVER_ATOM, "_SUN_FILE_HOST_NAME");
	A->file_name = xv_get(My_server, SERVER_ATOM, "FILE_NAME");
	A->atm_file_name = xv_get(My_server, SERVER_ATOM, "_SUN_ATM_FILE_NAME");
	A->delete = xv_get(My_server, SERVER_ATOM, "DELETE");
	A->selection_end = xv_get(My_server, SERVER_ATOM, "_SUN_SELECTION_END");
	A->alternate_transport = xv_get(My_server, SERVER_ATOM, "_SUN_ALTERNATE_TRANSPORT_METHODS");
	A->available_types = xv_get(My_server, SERVER_ATOM, "_SUN_AVAILABLE_TYPES");
	A->enumeration_count = xv_get(My_server, SERVER_ATOM, "_SUN_ENUMERATION_COUNT");
	A->enumeration_item = xv_get(My_server, SERVER_ATOM, "_SUN_ENUMERATION_ITEM");
	A->null = xv_get(My_server, SERVER_ATOM, "NULL");

	D = (DND_CONTEXT *) malloc(sizeof(DND_CONTEXT));
	memset((char*)D, NULL, sizeof(DND_CONTEXT));

	
    	Drop_site = xv_create(calendar->canvas, DROP_SITE_ITEM,
		DROP_SITE_DEFAULT,	TRUE,
                DROP_SITE_ID,           1,
                DROP_SITE_EVENT_MASK,
                                DND_MOTION | DND_ENTERLEAVE,
                0);


	Sel = xv_create(calendar->canvas, SELECTION_REQUESTOR, 0);

	drop_site_on();
}

