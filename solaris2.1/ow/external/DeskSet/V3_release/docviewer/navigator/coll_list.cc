#ident "@(#)coll_list.cc	1.8 5/23/91 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "coll_list.h"
#include <doc/toklist.h>
#include <xview/font.h>
#include <xview/notice.h>
#include <doc/notify.h>
#include <doc/composite.h>

COLL_LIST::COLL_LIST()
{
	DbgFunc("COLL_LIST::COLL_LIST\n");

	frame         = NULL;
	load_cb.proc = NULL;
	load_cb.arg  = NULL;
	notify 	= NULL;
	
	is_inited = BOOL_FALSE;
}

COLL_LIST::~COLL_LIST()
{
	DbgFunc("COLL_LIST::~COLL_LIST\n");

	if (notify)
		delete (notify);
	
	if (frame)
		xv_destroy_safe(frame);

}

STATUS
COLL_LIST::Init(Xv_opaque owner)
{
	int	x;
	int	fontsize;

	DbgFunc("COLL_LIST::Init\n");

	if (IsInited())
		return(STATUS_OK);


	/*
	 * Create collection list frame.
	 */
	frame = xv_create(owner, FRAME_PROPS,
			XV_LABEL,    gettext("Load Collection"),
			FRAME_SHOW_FOOTER,		TRUE,
			FRAME_SHOW_RESIZE_CORNER,	TRUE,
			NULL);

	if (frame == NULL)
		return(STATUS_FAILED);

	if ((panel = xv_get(frame, FRAME_CMD_PANEL))  ==  NULL)
		return(STATUS_FAILED);


	// init notify object for this frame
	if ((notify = new NOTIFY(frame)) == NULL)
		return(STATUS_FAILED);
	
	/*
	 * Initialize panel.
	 */
	xv_set(panel,
//XXX			XV_HELP_DATA,		SEARCH_PROPS_HELP,
			PANEL_LAYOUT,		PANEL_VERTICAL,
			NULL);

	// get the fontsize
	fontsize = (int) xv_get(xv_get (panel, XV_FONT), FONT_SIZE);
	
	/*
	 * Create collection list
	 */
  	c_list = xv_create(panel, PANEL_LIST,
			XV_X,			xv_col(panel, 0),
	  		PANEL_CLIENT_DATA,	this,
			PANEL_LAYOUT,		PANEL_VERTICAL,
			PANEL_LABEL_STRING,
			       gettext("List of Collections:"),
	  		PANEL_LIST_DISPLAY_ROWS, 7,
	  		PANEL_READ_ONLY,	FALSE,
	  		PANEL_CHOOSE_ONE,	TRUE,
	  		PANEL_CHOOSE_NONE,	FALSE,
			PANEL_INACTIVE,		FALSE,
			PANEL_LIST_WIDTH,	25 * fontsize,
//XXX			XV_HELP_DATA,		SEARCH_PROPS_SCOPE_LIST_HELP,
	  		NULL);

	/*
	 * Create Load button
	 */
	load_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Load"),
			PANEL_CLIENT_DATA,	(caddr_t) this,
			PANEL_NOTIFY_PROC,	CollLoad,
//XXX			XV_HELP_DATA,		SEARCH_PROPS_LOAD_BUTTON_HELP,
			NULL);

	xv_set(panel, PANEL_LAYOUT, PANEL_HORIZONTAL, NULL);

	/*
	 * Make sure it's all there.
	 */
	if (c_list        == NULL  ||
	    load_button      == NULL ) {
		notify->Warning(gettext("Out of memory"));
		return(STATUS_FAILED);
	}


	/*
	 * Fit panel and frame around props widgets.
	 */
	window_fit(panel);
	window_fit(frame);


	/*
	 * Make the coll list as wide as the page.
	 */
	xv_set(c_list,
		PANEL_LIST_WIDTH,	(int)xv_get(panel, XV_WIDTH) - 25,
		NULL);


	/*
	 * Position the Load button just where we want it.
	 */
	x  = (int) xv_get(panel, XV_WIDTH) / 2;
	x -= (int) xv_get(load_button, XV_WIDTH) / 2;
	xv_set(load_button, XV_X, x, NULL);

	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

void
COLL_LIST::Show()
{
	assert(IsInited());
	DbgFunc("COLL_LIST::Show\n");
	EVENTLOG("search props");

	xv_set(frame, XV_SHOW, TRUE, NULL);
}



/*
 * Update the coll list to match the current collection selection.
 */
void
COLL_LIST::SetCollList(COLLECTIONS *collections, STRING	&active_coll)
{
	int		i;
	STRING		this_coll_id;
	STRING		this_coll_title;
	char		*coll_str;
	int		selected;

	assert(IsInited());
	DbgFunc("COLL_LIST::SetCollList\n");


	my_collections = collections;
	
	TOKLIST	id_list(my_collections->bookids, ':');
	TOKLIST title_list(my_collections->titles, ':');
	
	this_coll_id = id_list.First();
	this_coll_title = title_list.First();
	i = 0;
	
	while (this_coll_id)	{
		if (this_coll_id == active_coll)
			selected = TRUE;
		else
			selected = FALSE;
		
		coll_str = (char *) strdup ((char *)this_coll_title);
		
		xv_set(c_list,
			PANEL_LIST_INSERT,	i,
			PANEL_LIST_STRING,	i,	coll_str,
			PANEL_LIST_SELECT,	i,	selected,
			NULL);		
		this_coll_id = id_list.Next();
		this_coll_title = title_list.Next();
		
		i++;
	}


}

/*
 * Notify callback function for `load_button'.
 */
int
CollLoad(Panel_item item, Event *)
{
	COLL_LIST	*cl = (COLL_LIST *) xv_get(item,PANEL_CLIENT_DATA);
	int		count;
	STRING		this_coll_id, this_coll_title;
	LOAD_STATUS	ret_status;


#ifdef DEBUG
COMPOSITE_STRING	for_debug_only;

	cout << "Debug check; # of composites = "
					<< for_debug_only.get_count() << endl;
#endif
	
	assert(cl != NULL);
	DbgFunc("CollLoad\n");

	count = (int) xv_get(cl->c_list, PANEL_LIST_NROWS);

	TOKLIST id_list(cl->my_collections->bookids, ':');
	TOKLIST title_list(cl->my_collections->titles, ':');
	
	this_coll_id = id_list.First();
	this_coll_title = title_list.First();
	
	for (int i = 0;i < count; i++) {

		if ((int) xv_get(cl->c_list, PANEL_LIST_SELECTED, i) == TRUE) {
			break;
		} else {
			this_coll_id = id_list.Next();
			this_coll_title = title_list.Next();
		}
	}
	ret_status = LOAD_OK;

	cl->notify->Busy(gettext ("Loading collection ..."));
	
	if (cl->load_cb.proc != NULL)
		(*cl->load_cb.proc) (cl->load_cb.arg, this_coll_id, &ret_status);

	switch (ret_status)	{
	case	LOAD_OK:
	case LOAD_SAME_COLLECTION:
		cl->notify->Done();
		return (XV_OK);		
	case LOAD_FAILED_BAD_COLLECTION:
		cl->notify->Done();
		cl->notify->Warning (gettext("Error loading collection: %s. Collection database does not exist."),
				(char *) this_coll_id);
		(void)xv_set (item, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
		return (XV_ERROR);
	case LOAD_FAILED_INT_ERROR:
		cl->notify->Done();
		cl->notify->Warning (gettext("Error loading collection: %s. Internal InfoView Error."),
				(char *) this_coll_id);
		(void)xv_set (item, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
		return (XV_ERROR);
	default:
		cl->notify->Done();
		cl->notify->Warning (gettext("Error loading collection: %s.") ,
				(char *) this_coll_id);
		(void)xv_set (item, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
		return (XV_ERROR);
	}
	
}
