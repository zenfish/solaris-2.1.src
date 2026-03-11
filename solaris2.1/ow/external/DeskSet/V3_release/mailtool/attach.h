/*	@(#)attach.h 2.27 IEI SMI	*/

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*
 * Attachment list #defines and data types
 */

#ifndef _mt_attach_h
#define _mt_attach_h

#include <xview/dragdrop.h>
#include <desktop/tt_c.h>

 /*
  * Stuff defined elsewhere.  Remove when integrated with mailtool
  */
#define DAMPING	7

#define MT_ATTACH_ICON_W	32
#define MT_ATTACH_ICON_H	32
#define MT_ATTACH_MIN_X_GAP	30

/*
 * Classing Engine types -- these have no file namespace entries.
 * MT_CE_TEXT_TYPE is used for data comming out of textsws. MT_CE_DEFAULT_TYPE
 * is used when we can't find a match in the classing engine.
 */
#define MT_CE_TEXT_TYPE		"text"
#define MT_CE_DEFAULT_TYPE	"default"
#define MT_CE_APPLICATION_TYPE	"default-app"
#define MT_CE_AUDIO_TYPE	"audio-file"

/*
 * Stuff that should go in a more general .h file
 */

/*
 * Pointer to a function which returns an int
 */
typedef int (*Function)();

/*
 * Is x,y within the rectangle described by target_ coordinates?
 */
#define mt_within(x, y, target_x, target_y, target_h, target_w) \
	(x >= target_x && x <= target_x + target_w && \
	 y >= target_y && y <= target_y + target_h)
	
/*
 * Each attachment in the attachment list is represented by a attach_node
 */
typedef struct attach_node {
	struct attach	*an_at;		/* Msg attachment handle */
	struct attach_node *an_next;	/* Next file in list */
	Server_image	an_icon;	/* Image to display */
	char	*an_open_tt;		/* TT open method if any */
	Tt_message an_pending_ttmsg;	/* Pending TT request if any */
	Tt_status an_ttstate;		/* State of pending request */
	char	*an_handler_id;		/* TT app currently displaying data */
	char	*an_application;	/* Objects action */
	struct msg *an_msg;		/* Tmp msg for recusive viewing */
	char	*an_buffer;		/* Buffer for tmp msg */
	short	an_ttnretries;		/* Number of launch retries */
	short	an_label_width;		/* Pixel width of label */
	short	an_label_length;	/* # of characters in label */
	short	an_x;			/* x,y location of icon */
	short	an_y;		
	short	an_number;		/* Position # used for display only */
	short	an_ndelete;		/* Delete number */
	char	an_selected;		/* TRUE if object is selected */
} Attach_node;


/*
 * Attachment list. 
 */
typedef struct attach_list {
	struct header_data *al_hd;	/* For recursive message body part */
	Canvas	al_canvas;		/* Canvas to paint attachments in */
	Panel	al_panel;		/* Control panel for attachments */
	Panel_item	al_msg_item;	/* Item for message in attach panel */
	Frame	al_frame;		/* Owner of attachment panel */
	Frame	al_errorframe;		/* where to put error footer msgs */
	Frame	al_headerframe;		/* where the message header window is */
	Display		*al_display;	/* Xlib drawing info */
	Drawable	al_drawable;
	Xv_drop_site	al_drop_site;	/* xview id for canvas drop site */
	Xv_Font	al_font;		/* Font to render attachmt labels in */
	GC	al_gc;			/* GC to render attachments in */
	GC	al_cleargc;
	struct msg *al_msg;
	Attach_node	*al_audio_an;	/* Node for audio button */
	short	al_w;			/* Width, height of selection hot spt */
	short	al_h;
	short	al_x_gap;		/* Gaps between icons when displayed */
	short	al_y_gap;
	short	al_delete_cnt;		/* Number of deleted nodes */
	short	oversize_notice;	/* flag to make sure we don't flood user
					 * with 2 oversize notices (attachment,
					 * message)
					 */
} Attach_list;


Attach_node	*mt_add_attachment();
void		mt_add_attach_node();
char		*mt_attach_data_file();
Canvas		mt_create_attach_canvas();
Panel		mt_create_attach_panel();
void		mt_delete_attach_node();
void		mt_destroy_attach_list();
void		mt_destroy_attach_node();
Attach_node	*mt_find_attach_node();
void		mt_free_attach_node();
void		mt_free_attach_memory();
Attach_node	*mt_get_attach_node();
void		mt_init_attach_list();
void		mt_layout_attach_display();
void		mt_repaint_attach_canvas();
int		mt_set_attach_display_xgap();
void		mt_set_attach_canvas_height();
void		mt_show_attach_list();
void		mt_traverse_attach_list();

Attach_list	*mt_get_attach_list();
void		mt_set_attach_list();

extern int	mt_attach_list_visible();
extern void	mt_layout_attach_panels();

extern void	mt_set_attach_msg();
extern Attach_list	*mt_create_attach_list();

#endif /* !_mt_attach_h */
