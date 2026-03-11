/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)parser.c	1.31	92/05/28 SMI"


/*
 *	File:		parser.c
 *
 *	Description:	This file contains the TCL extensions
 *			which provide access to the window system.
 *
 */


#include "parser.h"
#include "common.h"
#include "tcl.h"
#include "admdb.h"
#include <netdb.h>

	/* XXX These definitions stolen from /classes/system/name_service.t */
#define	UFS	"None"
#define	NIS	"NIS"
#define	NISPLUS	"NIS+"

#define	COPYATTRS(src, dest)	\
	{		\
		for (i = 0; src[i] != (Attr)NULL; i++) {	\
			if (src[i] == (Attr)-1) 	\
				dest[i] = NULL;	\
			else			\
				dest[i] = src[i];	\
		} \
		dest[i] = NULL;	\
	}

#define	CHECK_SET_ATTR	if (option->set_attr == NOOP) break
#define	CHECK_GET_ATTR	if (option->get_attr == NOOP) return (NULL)


#define	CHECK_ATTR_VECTOR(n)	\
if (n >= (ATTR_STANDARD_SIZE-1)) { \
	++vec_size; \
	if (attr_vector == NULL) \
		attr_vector = (Attr **)malloc(vec_size * sizeof (Attr *)); \
	else \
		attr_vector = (Attr **)realloc(attr_vector, \
					vec_size * sizeof (Attr *)); \
	if (attr_list != NULL) \
		attr_list[i++] = NULL; \
	attr_list = (Attr *)malloc(ATTR_STANDARD_SIZE * sizeof (Attr)); \
	attr_vector[vec_size-1] = attr_list; \
	i = 0; \
}


#define	FREE_ATTR_VECTOR \
	for (j = 0; j < vec_size; j++) \
		free(attr_vector[j]); \
	free(attr_vector)


extern Tool_object	*tool_head;
extern Tool_object	*tool_tail;
extern Widget		*widgets[];

extern Notify_value	frame_interpose();
extern Tool_object	*find_obj_byname();
extern Tool_object	*find_obj_byhandle();
extern Tool_object	*find_obj_bywindow();
extern Tool_object	*new_tool_object();
extern int		adopt_child();
extern int		orphan_child();
extern	void		split_list();
extern	char		*merge_list();
extern	char		*get_errorinfo();

static int		getsopt();
static Widget		*get_type();
static char		errorbuf[300];

Tool_object		*tool_main = NULL;



flush_display()
{
	if (tool_main != NULL) {
		XFlush((Display *)xv_get(tool_main->handle, XV_DISPLAY));
		return;
	}
	if (tool_head != NULL) {
		XFlush((Display *)xv_get(tool_head->handle, XV_DISPLAY));
		return;
	}
}



char *
get_display_name()
{
	Display	*dpy;

	dpy = (Display *)xv_get(tool_head->handle, XV_DISPLAY);
	return (dpy->display_name);
}

/*
 *	Load Database and Display
 *
 *	This replaces 
 *		A call to apm to get the list
 *		TCL calls to trim the list of "attr_name=" and all
 *			values but hosts
 *		TCL call to xvset
 *
 *	usage: load_n_display panel_list name_service execution_host domain
 *	argv[] 0	      1		 2	      3		     4
 */

int
load_db_n_display(int argc, char **argv)
{
	int table_size = 0;
	ulong_t	name_service = 0;
	char *host = (char *)NULL;
	char *domain = (char *)NULL;
	Tool_object	*this;
	ulong_t t_flags = 0;

	int i;
	int j;
	int av_i;
	int err;	/* Status code */
	char *results = (char *)NULL;	/* to return results to application */
	char *end_of_buff, *end_of_results;
	long buff_len = 0;
	long res_len = 0;
	char line[1024];

/* #define	BUFF_LEN	8192 */
#define	BUFF_LEN	1030
#define HOST_NAME_LEN	1024
	char buff[BUFF_LEN];

	Attr attr_v[ATTR_STANDARD_SIZE];

	char *	host_name;	/* String to hold Host Name */
	Db_error *db_err;

	static Table *tbl = (Table *)NULL;

	buff[0] = (char)0;
	if (argc < 3)	{
		name_service = DB_NS_NISPLUS;
	} else {
		/* Decode name service */
		if (strcmp(argv[2], UFS) == 0)
			name_service = DB_NS_UFS;
		else if (strcmp(argv[2], NIS) == 0)
			name_service = DB_NS_NIS;
		else if (strcmp(argv[2], NISPLUS) == 0)
			name_service = DB_NS_NISPLUS;

		if (argc >= 4)	{
			host = argv[3];
			
			if (argc >= 5)	{
				domain = argv[4];
			}
		}
	}	

/*
	if (tbl != NULL)	{
		free_table(tbl);
		tbl = NULL;
	}
 */
	/*
	 * Ownership for the memory allocated for the results will
	 * be transferred to the TCL system, which will free it at
	 * the appropriate time.  Thus, we initially allocate
	 * 1 byte for the results, in case there are none.
	 */
	results = (char *)strdup("");

	if ((tbl = table_of_type(DB_HOSTS_TBL)) == NULL) {
		results = (char *)strdup("Unable to create table structure");
		sprintf(line, "%d", -1);
		setvar("errno", line);
		set_result(results, TCL_DYNAMIC);
		return (0);
	}

	table_size = list_table(name_service, host, domain, DB_SORT_LIST,
	    &db_err, tbl);

	/* Get the xv_handle */
	this = find_obj_byname(tool_head, argv[1]);
	if (!this) {
		sprintf(errorbuf, "widget id `%s' not found", argv[1]);
		set_result(errorbuf, TCL_VOLATILE);
		return (1);
	}

	if (table_size < 1) {
		sprintf(errorbuf, "Could not load database: %s", db_err->msg);
		results = (char *)strdup(errorbuf);
		sprintf(line, "%d", -1);
		setvar("errno", line);
		set_result(results, TCL_DYNAMIC);
		return (0);
	}

	delete_panel_list(this);	

	/* Make the panel invisible */	
	xv_set(this->handle, XV_SHOW, FALSE, NULL);

	/* Could speed up loop below in the initial case */
	av_i = 0;

	for (i = 0; i < table_size; i++)	{
	
		err = get_next_entry(&db_err, tbl, NULL, &host_name, 
		    NULL, NULL);
		/* Are we out of data? */
		if (err == 0)
			break;
		else if (err < 0) {
			if (db_err->msg != (char *)NULL)	{
				sprintf(errorbuf, 
				    "Could not get next db entry: %s",
				    db_err->msg);
			} else {
				sprintf(errorbuf, 
				    "Could not get next db entry");
			}
			sprintf(line, "%d", err);
			setvar("errno", line);
			results = (char *)strdup(errorbuf);
			set_result(results, TCL_DYNAMIC);
			return (0);
		}

		if (host_name != (char *)NULL)	{
			attr_v[av_i++] = PANEL_LIST_STRING;
			attr_v[av_i++] = (Attr)i;
			attr_v[av_i++] = (Attr)strdup(host_name);
		
			/* add a host name to the buffer */
			end_of_buff = buff + buff_len;
			strcat(end_of_buff, host_name);
			buff_len = buff_len + strlen(host_name);
			
			/* Add space to end of buffer */
			end_of_buff = buff + buff_len;
			strcat(end_of_buff, " ");
			buff_len++;

			/* Is the buffer almost full? */
			if (buff_len > (size_t)(BUFF_LEN-MAXHOSTNAMELEN)-2) {
				if (results == (char *)NULL) {
					results = strdup(buff);
				} else {
					results = (char *)realloc(results, 
					    res_len + buff_len + 1);
					if (results) {
						end_of_results = 
						    results + res_len;
						strcat(end_of_results, buff);
						res_len = res_len + buff_len;
					} /* else catch error below */
				}
				buff_len = 0;
				buff[0] = (char)0;

				/* Did realloc or strdup fail? */
				if (results == (char *)NULL) {
					sprintf(errorbuf, 
					    "Could not allocate memory");
					results = (char *)strdup(errorbuf);
					sprintf(line, "%d", -1);
					setvar("errno", line);
					set_result(results, TCL_DYNAMIC);
					return (0);
				}
			}
		}

		if (av_i > (ATTR_STANDARD_SIZE - 4))	{
			attr_v[av_i] = NULL;
			xv_set(this->handle, ATTR_LIST, attr_v, NULL);
			av_i = 0;
		}
	}

	/* Take care of the rest of the xv buffer */
	if (av_i > 0)	{
		attr_v[av_i] = NULL;
		xv_set(this->handle, ATTR_LIST, attr_v, NULL);
		av_i = 0;
	}
	
	/* Make the panel visible */	
	xv_set(this->handle, XV_SHOW, TRUE, NULL);

	/* Add the last batch of host names to the result buffer */
	if (buff_len > (size_t)0)	{
		if (results == (char *)NULL) {
			results = strdup(buff);
		} else {
			results = (char *)realloc(results, res_len 
			    + buff_len + 1);
			if (results) {
				end_of_results = results + res_len;
				strcat(end_of_results, buff);
				res_len = res_len + buff_len;
			} /* else catch error below */
		}

		/* Did realloc or strdup fail? */
		if (results == (char *)NULL) {
			sprintf(errorbuf, "Could not allocate memory");
			results = (char *)strdup(errorbuf);
			sprintf(line, "%d", -1);
			setvar("errno", line);
			set_result(results, TCL_DYNAMIC);
			return (0);
		}
	}

	set_result(results, TCL_DYNAMIC);

	setvar("errno", "0");		/* No errors */
	return 0;

}



/*
 *	xvset:
 *
 *	XView driver for xv_create() & xv_set().  It's main task is
 *	to parse command options and map them to specific XView
 *	attributes via table lookup (see xlate.c).
 *
 *	This routine can be a bit tricky for XView novices, so some
 *	explanation is in order.  The basic scheme is to pack as many
 *	attributes & values as possible into the fewest number of calls
 *	to XView as possible.
 *
 *	For performance reasons, we ALWAYS want to bundle as many attributes
 *	as possible into ONE call to XView, be that xv_create() or xv_set().
 *	Thus, we use the ATTR_LIST attribute, and an attribute buffer.
 *	All specified options are mapped to appropriate XView attributes,
 *	which are then appended to an attribute buffer.  When all
 *	attributes are converted, the buffer is NULL-terminated, and the
 *	appropriate call to XView is made, specifying the buffer as an
 *	argument to the attribute ATTR_LIST.
 *
 *	Now, because we buffer attributes, there exists the possibility
 *	we may have more than the maximum of ATTR_STANDARD_SIZE attributes
 *	and values that XView can handle in one operation.  This is
 *	especially the case when dealing with panel scrolling lists.  Thus,
 *	we manage a vector (array) of attribute buffers, each of which can
 *	be ATTR_STANDARD_SIZE in length.  Prior to each code block that
 *	wants to append to the current buffer, the macro CHECK_ATTR_VECTOR
 *	is invoked with the total number of attributes & values the code
 *	block wants to append.  CHECK_ATTR_VECTOR will automatically check
 *	for buffer overrun, and if needed, will allocate a new buffer
 *	and make it the currently active one.
 *
 *	The array "attr_list" will always be the currently active buffer.
 *	The array "attr_vector" contains pointers to all the allocated
 *	attribute buffers, and at a minimum is of length 1.
 */

int
xvset(op, argc, argv)
	int		op;
	int		argc;
	char		**argv;
{
	int		c, j;

	/*
	 * Current index into the currently active attribute buffer,
	 * namely, attr_list.  DON'T MUK WITH THIS!!  Don't try to
	 * to use it as general purpose index.
	 */
	int		i;

	/* # of attribute buffers in attribute vector */
	int		vec_size;

	Option		*option;
	Widget 		*w;
	Attr		**attr_vector = NULL;	/* attribute buffer vector */
	Attr		*attr_list = NULL;	/* active attribute buffer */
	Attr		*attrs;
	Attr		attr;
	Xv_opaque	xv_owner = NULL;
	Xv_opaque	obj;
	char		*s;
	Tool_object	*this, *t;
	char		*fg, *bg;
	char		*optarg;
	int		optind;
	int		l_argc;
	char		**l_argv;
	int		n, fit;
	int		default_font_size;
	Xv_font		font;
	Frame		root = NULL;

	fg = bg = NULL;
	i = vec_size = 0;

	CHECK_ATTR_VECTOR(ATTR_STANDARD_SIZE);

	if (op == XV_CREATE) {
		w = get_type(argv[1]);
		if (!w) {
			sprintf(errorbuf, "widget `%s' is not supported",
				argv[1]);
			set_result(errorbuf, TCL_VOLATILE);
			return (1);
		}
		this = new_tool_object();
		this->widget = w;

		if (w->required)
			COPYATTRS(w->required, attr_list);
	} else {
		this = find_obj_byname(tool_head, argv[1]);
		if (!this) {
			sprintf(errorbuf, "widget id `%s' not found", argv[1]);
			set_result(errorbuf, TCL_VOLATILE);
			return (1);
		}
		w = this->widget;
	}

	optind = 2;
	while ((c = getsopt (op, argc, argv, w->options, &optind,
	    &optarg, &option)) != EOF) {
		if (c == '?')
			return (1);

		switch (option->type) {

#ifdef BROWSER_ENABLED
		case (VITEM_GLYPHS) :
			CHECK_SET_ATTR;
			attr_list[i++] = option->set_attr;
			split_list(optarg, &l_argc, &l_argv);
			for (j = 0; j < l_argc; j++) {
				t = find_obj_byname(tool_head, l_argv[j]);
				if (!t) {
					sprintf(errorbuf, "widget id `%s' not found",
						l_argv[j]);
					set_result(errorbuf, TCL_VOLATILE);
					delete_tool_object(this);
					return (1);
				}
				attr_list[i++] = (Attr)(t->handle);
			}
			attr_list[i++] = NULL;
			free(l_argv);
			break;

		case (VITEM_STRINGS) :
			CHECK_SET_ATTR;
			attr_list[i++] = option->set_attr;
			split_list(optarg, &l_argc, &l_argv);
			for (j = 0; j < l_argc; j+=2) {
				t = find_obj_byname(tool_head, l_argv[j]);
				if (!t) {
					sprintf(errorbuf, "widget id `%s' not found",
						l_argv[j]);
					set_result(errorbuf, TCL_VOLATILE);
					delete_tool_object(this);
					return (1);
				}
				attr_list[i++] = (Attr)(t->handle);
				attr_list[i++] = (Attr)(strdup(l_argv[j+1]));
			}
			attr_list[i++] = NULL;
			free(l_argv);
			break;
#endif

		case (VPIN_WINDOW) :
			t = find_obj_byname(tool_head, optarg);
			if (!t) {
				sprintf(errorbuf, "widget id `%s' not found",
						optarg);
				set_result(errorbuf, TCL_VOLATILE);
				delete_tool_object(this);
				return (1);
			}
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+3);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)(t->handle);
			if (option->set_attr == MENU_GEN_PIN_WINDOW)
				attr_list[i++] = (Attr)strdup(argv[optind++]);
			break;

		case VIMAGE_LOAD:
			this->handle = (Xv_opaque)icon_load_svrim(optarg,
							errorbuf);
			if (this->handle == NULL) {
				set_result(errorbuf, TCL_VOLATILE);
				return (1);
			}
			op = 99;
			break;

		case VINT:
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+2);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)atoi(optarg);
			break;

		case VINTPAIR:
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+3);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)atoi(optarg);
			attr_list[i++] = (Attr)atoi(argv[optind++]);
			break;

		case VSTRING:
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+2);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)strdup(optarg);
			break;

		case VNSTRING :
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+3);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)atoi(optarg);
			attr_list[i++] = (Attr)strdup(argv[optind++]);
			break;

		case VSTRINGINT :
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+3);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)optarg;
			attr_list[i++] = (Attr)atoi(argv[optind++]);
			break;

		case VKEYSTRING:
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+3);
			attr_list[i++] = XV_KEY_DATA;
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)(strdup(optarg));
			break;

		case VSTRINGS :
		case VINTS :
			CHECK_SET_ATTR;

			/*
			 * Determine non-vector attribute, in case there
			 * are more values than we can fit into an
			 * attribute buffer.
			 */
			switch (option->set_attr) {

			case PANEL_CHOICE_STRINGS:
				attr = PANEL_CHOICE_STRING;
				break;

			case PANEL_CHOICE_XS:
				attr = PANEL_CHOICE_X;
				break;

			case PANEL_CHOICE_YS:
				attr = PANEL_CHOICE_Y;
				break;

			case PANEL_LIST_STRINGS:
				/*
				 * For panel lists, we implicitly nuke
				 * old entries that might already exist.
				 */
				delete_panel_list(this);

				attr = PANEL_LIST_STRING;
				break;

			case PANEL_LIST_CLIENT_DATAS:
				attr = PANEL_LIST_CLIENT_DATA;
				break;

			case MENU_STRINGS:
				attr = MENU_STRING;
				break;

			case NOTICE_MESSAGE_STRINGS:
				break;
			}

			/* Put list in "argv" vector format */
			split_list(optarg, &l_argc, &l_argv);

			/*
			 * Determine how many will fit into the current
			 * attribute buffer (attr_list).  Allow for how much
			 * is already in the buffer, plus 1 for attribute
			 * name, plus 1 for the attribute list NULL
			 * terminator, plus 1 for the buffer NULL terminator
			 * which gets inserted after this "while" loop
			 * terminates.
			 */
			fit = ATTR_STANDARD_SIZE - i - 3;

			/*
			 * Determine how many we'll actually insert into
			 * the current attribute buffer.
			 */
			if (l_argc <= fit)
				n = l_argc;
			else
				n = fit;

			/*
			 * Insert the values that will fit into the "vector"
			 * portion of this operation.  That is, do as many
			 * as will fit into one call to XView.  Then
			 * NULL-terminate the vector.
			 */
			attr_list[i++] = option->set_attr;
			for (j = 0; j < n; j++) {
				if (option->type == VSTRINGS)
					attr_list[i++] =
					    (Attr)strdup(l_argv[j]);
				else
					attr_list[i++] =
					    (Attr)atoi(l_argv[j]);
			}
			attr_list[i++] = NULL;


			/*
			 * Whatever's left over that couldn't be squeezed
			 * into the value vector, we'll have to do
			 * individually.  That is, now we have to supply
			 * the attribute and index for EACH value.
			 */
			for (j = n; j < l_argc; j++) {
				CHECK_ATTR_VECTOR(i+3);
				attr_list[i++] = attr;
				attr_list[i++] = (Attr)j;
				attr_list[i++] = (Attr)strdup(l_argv[j]);
			}

			free(l_argv);


			/*
			 * For scrolling lists, we enforce use of a
			 * fixed-width font so that multi-column
			 * scroll lists are easy.  I know, this is
			 * a policy, but to do otherwise is messy for
			 * any TCL script, and hard to implement as an
			 * option in this driver.
			 *
			 * XView makes you set the font for each list
			 * entry, so again, the key is to be able to do
			 * this as fast as possible, bundling as many
			 * font settings as possible into as few XView
			 * calls as possible.
			 */
			if (option->set_attr != PANEL_LIST_STRINGS)
				break;

			attr_list[i++] = NULL;

			font = (Xv_font)xv_get(this->owner->handle, XV_FONT);
			default_font_size = (int)xv_get(font, FONT_SIZE);
			font = (Xv_font)xv_find(this->owner->handle, FONT,
				FONT_FAMILY, FONT_FAMILY_DEFAULT_FIXEDWIDTH,
				FONT_SIZE,   default_font_size,
				NULL);

			CHECK_ATTR_VECTOR(ATTR_STANDARD_SIZE);
			attr_list[i++] = PANEL_LIST_FONTS;
			for (j = 0; j < n; j++)
				attr_list[i++] = (Attr)font;
			attr_list[i++] = NULL;

			for (j = n; j < l_argc; j++) {
				CHECK_ATTR_VECTOR(i+3);
				attr_list[i++] = PANEL_LIST_FONT;
				attr_list[i++] = (Attr)j;
				attr_list[i++] = (Attr)font;
			}

			break;

		case ID:
			if (find_obj_byname(tool_head, optarg)) {
				sprintf(errorbuf,
					"widget id `%s' already exists",
					optarg);
				set_result(errorbuf, TCL_VOLATILE);
				delete_tool_object(this);
				return (1);
			}
			this->id = strdup(optarg);
			break;

		case OWNER:
			this->owner = find_obj_byname(tool_head, optarg);
			if (this->owner) {
				xv_owner = this->owner->handle;
				adopt_child(this->owner, this);
			}
			break;

		case VATTACH:
			CHECK_SET_ATTR;
			t = find_obj_byname(tool_head, optarg);
			if (t) {
				CHECK_ATTR_VECTOR(i+2);
				attr_list[i++] = option->set_attr;
				attr_list[i++] = (Attr)t->handle;
			}
			break;

		case VFORE_COLOR:
			fg = optarg;
			break;

		case VBACK_COLOR:
			bg = optarg;
			break;

		case VINTERPOSER:
			this->notify = strdup(optarg);
			break;

		case VCALLBACK:
			this->notify = strdup(optarg);
			/* FALLTHROUGH */

		case VIMPLIED:
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+2);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = option->value;
			break;

		case VNIMPLIED:
			CHECK_SET_ATTR;
			CHECK_ATTR_VECTOR(i+3);
			attr_list[i++] = option->set_attr;
			attr_list[i++] = (Attr)atoi(optarg);
			attr_list[i++] = option->value;
			break;

		case VCUSTOM:
			CHECK_SET_ATTR;
			break;

		case VDISPLAY:
			CHECK_SET_ATTR;
			break;

		case VNTH_MENUITEM:
			if (op == XV_CREATE)
				break;
			CHECK_SET_ATTR;
			xv_set((Menu_item)xv_get(this->handle,
					MENU_NTH_ITEM, atoi(optarg)),
				option->set_attr,
				option->value,
				NULL);

			op = 99;
			break;

		default:
			/* Should never reach here */
			break;

		}
	}

	if (!strcmp(w->type, "notice"))
		op = XV_NOTICE;

	switch (op) {

	case XV_CREATE :
		if (w->client_data != (Attr)NULL) {
			CHECK_ATTR_VECTOR(i+2);
			attr_list[i++] = w->client_data;
			attr_list[i++] = (Attr)this;
		}

		attr_list[i++] = NULL;


		/* For objects in popup, parent is really the panel */
		if (this->owner &&
		    (this->owner->widget->xv_class == FRAME_CMD))
			xv_owner = (Panel)xv_get(xv_owner, FRAME_CMD_PANEL);

		/*
		 * Create the object.  Popup frames have an implied
		 * panel, so for popups we need to apply frame-only
		 * attributes to the subframe, and panel-only
		 * attributes to the panel.
		 * Note, we have to create the popup first, then
		 * apply the panel-only attributes.
		 */
		if (this->widget->xv_class == FRAME_CMD) {

			/*
			 * Extract frame-only attributes, then create
			 * the subframe.
			 */
			get_attrs((Xv_opaque)FRAME, attr_list, &attrs);
			this->handle =
				xv_create(xv_owner, w->xv_class,
					ATTR_LIST, attrs,
					NULL);

			/*
			 * Now extract the panel-only attributes, then
			 * apply them to the subframe's implied panel.
			 */
			get_attrs((Xv_opaque)PANEL, attr_list, &attrs);
			xv_set((Panel)xv_get(this->handle, FRAME_CMD_PANEL),
				ATTR_LIST, attrs,
				NULL);

			/*
			 * Hint server to keep backing store for this window,
			 * so that repaints can happen when application is
			 * bogged down in data processing.  Gotta do this
			 * manually for panels of FRAME_CMDs.  Other windows
			 * have this set as a required attribute (see xlate.c).
			 */
			xv_set((Panel)xv_get(this->handle, FRAME_CMD_PANEL),
				WIN_RETAINED, TRUE,
				NULL);

		} else {

			/* Object creation for everything else */
			this->handle =
				xv_create(xv_owner, w->xv_class,
					ATTR_LIST, attr_vector[0],
					NULL);

			for (j = 1; j < vec_size; j++)
				xv_set(this->handle,
					ATTR_LIST, attr_vector[j],
					NULL);
		}

		if (w->xv_class == FRAME)
			notify_interpose_event_func(this->handle,
				frame_interpose, NOTIFY_SAFE);

		if (w->xv_class == SCROLLABLE_PANEL)
			xv_create(this->handle, SCROLLBAR, NULL);

		this->xv_window = NULL;

		if (w->events && this->xv_window) {
			COPYATTRS(w->events, attr_list);
			xv_set(this->xv_window, ATTR_LIST, attr_list, NULL);
		}

		FREE_ATTR_VECTOR;
		break;

	case XV_SET :

		attr_list[i++] = NULL;

		/*
		 * Set object attributes.  Popup frames have an implied
		 * panel, so for popups we need to apply frame-only
		 * attributes to the subframe, and panel-only
		 * attributes to the panel.
		 * Note, we have to set the panel-only attributes first,
		 * then apply the frame-only attributes.
		 */
		if (this->widget->xv_class == FRAME_CMD) {

			/*
			 * Extract the panel-only attributes, then
			 * apply them to the subframe's implied panel.
			 */
			get_attrs((Xv_opaque)PANEL, attr_list, &attrs);
			xv_set((Panel)xv_get(this->handle, FRAME_CMD_PANEL),
				ATTR_LIST, attrs,
				NULL);
			/*
			 * Now extract frame-only attributes, then
			 * apply them to the subframe.
			 */
			get_attrs((Xv_opaque)FRAME, attr_list, &attrs);
			xv_set(this->handle, ATTR_LIST, attrs, NULL);

		} else {

			/* Set attributes for everything else */
			xv_set(this->handle, ATTR_LIST, attr_vector[0], NULL);

			for (j = 1; j < vec_size; j++)
				xv_set(this->handle,
					ATTR_LIST, attr_vector[j],
					NULL);
		}

		FREE_ATTR_VECTOR;
		break;

	case XV_NOTICE :
		attr_list[i++] = (Attr)NOTICE_STATUS;
		attr_list[i++] = (Attr)(&i);
		/* Ok to use 'i' */
		attr_list[i++] = (Attr)XV_SHOW;
		attr_list[i++] = (Attr)TRUE;
		attr_list[i++] = NULL;
		if (xv_owner == NULL) {
			root = (Frame)xv_create(NULL, FRAME,
				XV_SHOW, FALSE, NULL);
			xv_owner = root;
		}
 		i = NOTICE_YES;	/* default */
		xv_create(xv_owner, NOTICE,
		    ATTR_LIST, attr_vector[0],
		    NULL);
		/* if we created a fake root, destroy it */
		if (root) {
			xv_destroy(root);
			root = NULL;
			xv_owner = NULL;	/* delete dangling reference */
		}
 		/* 
 		 * currently no handling for possibility of too 
 		 * many entries in attr_list - could loop through
 		 * attr_vector[1-j], calling xv_set for each
 		 */
		delete_tool_object(this);
		FREE_ATTR_VECTOR;
		return (i);
		break;

	default :
		break;
	}

#ifdef OWV2
	if (bg || fg)
		gcm_initialize_colors(this->handle, bg, fg);
#endif

	set_result("0", TCL_VOLATILE);
	return (0);
}



/*
 *	get_attrs:
 *
 *	Given a set of attributes in `src', filter out only
 *	those attributes that apply to the given class,
 *	and return a handle to filtered attributes in `*dest'.
 *
 *	This routine is ONLY used for extracting frame-only
 *	and panel-only attributes intended for a popup window (FRAME_CMD).
 *	It ain't a general purpose thing!
 */

get_attrs(class, src, dest)
	Xv_pkg		*class;
	Attr		src[];
	Attr		**dest;
{
	static Attr	attrs[ATTR_STANDARD_SIZE];
	int		i, j, k;
	Widget		*w;
	Option		*opts;

	/* Find the top-level structure for the specified class pkg. */
	for (i = 0; widgets[i]; i++)
		if (class == widgets[i]->xv_class)
			break;
	w = widgets[i];

	/*
	 * For each attribute in the src buffer, see it's used by
	 * the specified class pkg.
	 */
	i = j = 0;
	while (src[i] != NULL) {

		/* Get attribute set used by this class */
		opts = w->options;

		/* Bump src index if attribute is XV_KEY_DATA */
		k = i;
		if (src[i] == XV_KEY_DATA)
			k++;

		/* Check for match of current atttribute with class attr set */
		while ((opts->option) && (src[k] != opts->set_attr)) {
			opts++;
		}

		/* If match found, copy attribute & value(s) to destination */
		if (src[k] == opts->set_attr) {
			switch (opts->type) {
			case VKEYSTRING:
			case VNIMPLIED:
				attrs[j++] = src[i++];
				/* FALLTHROUGH */
			default :
				attrs[j++] = src[i++];
				attrs[j++] = src[i++];
				break;
			}
		} else
			i += 2;
	}

	/* Set destination buffer, NULL-terminate it */
	attrs[j++] = NULL;
	*dest = attrs;
}



/*
 *	get_type:
 *
 *	Return a pointer to the (Widget *) structure for
 *	the named widget.
 */

static Widget *
get_type(s)
	char	*s;
{
	int	i;

	for (i = 0; widgets[i]; i++)
		if (!strcmp(s, widgets[i]->type))
			return (widgets[i]);
	return (NULL);
}




/*
 *	getsopt:
 *
 *	Like getopt(), except acts upon the Option structures
 *	defined in xlate.c.
 */

#define	ERR(msg, arg)	\
	sprintf(errorbuf, "%s%s%s", argv[0], msg, arg); \
	set_result(errorbuf, TCL_VOLATILE);

static int
getsopt(op, argc, argv, opts, optind, optarg, option)
	int		op;
	int		argc;
	char		**argv;
	Option  	*opts;
	int		*optind;
	char		**optarg;
	Option		**option;
{
	short	arg;

	*option = NULL;
	if ((*optind >= argc) || (argv[*optind][0] != '-') ||
	    (argv[*optind][1] == '\0'))
		return (EOF);

	while (opts->option) {
		if (!strcmp(&argv[*optind][1], opts->option))
			break;
		opts++;
	}
	if (opts->option == NULL) {
		ERR(": illegal option -- ", &argv[*optind][1]);
		++*optind;
		return ('?');
	}

	switch (opts->type) {
	case VIMPLIED:
		arg = 0;
		break;

	case VNSTRING:
	case VNIMPLIED:
	case VSUBSTRING:
		arg = 1;
		break;

	default:
		arg = (op != XV_GET) ? 1 : 0;
		break;
	}

	if (arg) {
		if (argv[*optind+1] != '\0')
			*optarg = argv[++*optind];
		else if (++*optind >= argc) {
			ERR(": option requires an argument -- ",
				&argv[*optind][1]);
			return ('?');
		}
		++*optind;
	} else {
		++*optind;
		*optarg = NULL;
	}
	*option = opts;
	return (0);
}




/*
 *	xvget:
 *
 *	XView driver for xv_get().  It's main task is
 *	to parse command options and map them to specific XView
 *	attributes via table lookup (see xlate.c).
 *
 *	Returns 0 upon success, 1 upon failure.  Results are
 *	returned via the set_result() call.
 */

int
xvget(argc, argv)
	int	argc;
	char	**argv;
{
	Option		*option;
	Widget 		*w;
	Tool_object	*this, *t, *owner;
	Xv_opaque	obj;
	char		*optarg;
	int		optind, c;
	int		l_argc;
	char		**l_argv;
	int		(*func)();
	static char	buf[20];
	char		*buf1;
	Display		*dpy;

	this = find_obj_byname(tool_head, argv[1]);
	if (!this) {
		sprintf(errorbuf, "widget id `%s' not found", argv[1]);
		set_result(errorbuf, TCL_VOLATILE);
		return (1);
	}
	w = this->widget;

	optind = 2;
	while ((c = getsopt (XV_GET, argc, argv, w->options, &optind,
	    &optarg, &option)) != EOF) {
		if (c == '?') continue;

		switch (option->type) {

		case VINT:
			CHECK_GET_ATTR;
			sprintf(buf, "%d", (char *)xv_get(this->handle,
					option->get_attr));
			set_result(buf, TCL_VOLATILE);
			return (0);

		case VNSTRING:
			CHECK_GET_ATTR;
			set_result((char *)xv_get(this->handle,
					option->get_attr, atoi(optarg)),
				TCL_VOLATILE);
			return (0);

		case VSTRING:
			CHECK_GET_ATTR;
			set_result((char *)xv_get(this->handle,
					option->get_attr), TCL_VOLATILE);
			return (0);

		case VKEYSTRING:
			CHECK_GET_ATTR;
			set_result((char *)xv_get(this->handle,
					XV_KEY_DATA, option->get_attr),
				TCL_VOLATILE);
			return (0);

		case VSTRINGS :
		case VINTS :
			/* Can't do in XView, maybe we can simulate */
			set_result("", TCL_VOLATILE);
			return (0);

		case VIMPLIED:
			CHECK_GET_ATTR;
			sprintf(buf, "%d", (Attr)xv_get(this->handle,
				option->get_attr) == option->value
					? 1 : 0);
			set_result(buf, TCL_VOLATILE);
			return (0);

		case VNIMPLIED:
			CHECK_GET_ATTR;
			sprintf(buf, "%d",
				(Attr)(char *)xv_get(this->handle,
					option->get_attr,
					atoi(optarg))
				    == option->value ? 1 : 0);
			set_result(buf, TCL_VOLATILE);
			return (0);

		case ID:
			set_result(this->id, TCL_VOLATILE);
			return (0);

		case OWNER:
			set_result("", TCL_VOLATILE);
			if (this->owner)
				set_result(this->owner->id, TCL_VOLATILE);
			return (0);

		case TYPE:
			set_result(this->widget->type, TCL_VOLATILE);
			return (0);

		case VATTACH:
			CHECK_GET_ATTR;
			set_result("", TCL_VOLATILE);
			t = NULL;
			obj = (Xv_opaque)xv_get(this->handle,
					option->get_attr);
			if (obj)
				t = find_obj_byhandle(tool_head, obj);
			if (t)
				set_result(t->id, TCL_VOLATILE);
			return (0);

		case VFORE_COLOR:
			set_result("", TCL_VOLATILE);
			return (0);

		case VBACK_COLOR:
			set_result("", TCL_VOLATILE);
			return (0);

		case VCALLBACK:
			set_result(this->notify, TCL_VOLATILE);
			return (0);

		case VCUSTOM:
			CHECK_GET_ATTR;
			func = (int (*)())(option->value);
			set_result((char *)((*func)(this, option, argv)),
				TCL_VOLATILE);
			return (0);
			break;

		case VDISPLAY:
			CHECK_GET_ATTR;
			dpy = (Display *)xv_get(this->handle, XV_DISPLAY);
			set_result(dpy->display_name, TCL_VOLATILE);
			return (0);
			break;

		case VSUBSTRING:
			CHECK_GET_ATTR;
			buf1 = (char *)malloc(atoi(argv[optind]) + 1);
			xv_get(this->handle, option->get_attr,
				atoi(optarg), buf1, atoi(argv[optind++]));
			set_result(buf1, TCL_DYNAMIC);
			return (0);
			break;

		}
	}

	set_result("0", TCL_VOLATILE);
	return (0);
}




/*
 *	xvrowcol:
 *
 *	XView driver for xv_row(), xv_col(), xv_rows(), xv_cols().
 *	Returns 0 upon success, 1 upon failure.  Results are returned
 *	via the set_results() call.
 */

int
xvrowcol(argc, argv, what)
	int	argc;
	char	**argv;
	char	*what;
{
	Tool_object	*t;
	static char	buf[20];

	t = find_obj_byname(tool_head, argv[1]);
	if (!t) {
		sprintf(errorbuf, "widget id `%s' not found", argv[1]);
		set_result(errorbuf, TCL_VOLATILE);
		return (1);
	}

	if (argc < 3) {
		sprintf(errorbuf, "Error: no %s value specified", what);
		set_result(errorbuf, TCL_VOLATILE);
		return (1);
	}

	if (!strcmp(what, "row"))
		sprintf(buf, "%d", xv_row(t->handle, atoi(argv[2])));
	else if (!strcmp(what, "rows"))
		sprintf(buf, "%d", xv_rows(t->handle, atoi(argv[2])));
	else if (!strcmp(what, "column"))
		sprintf(buf, "%d", xv_col(t->handle, atoi(argv[2])));
	else
		sprintf(buf, "%d", xv_cols(t->handle, atoi(argv[2])));

	set_result(buf, TCL_VOLATILE);
	return (0);
}



/*
 *	xvdestroy:
 *
 *	XView driver for xv_destroy().  Also deletes from the
 *	database the object being destroyed, and its children.
 */

int
xvdestroy(argc, argv)
	int	argc;
	char	**argv;
{
	Tool_object	*t;

	t = find_obj_byname(tool_head, argv[1]);
	if (!t) {
		sprintf(errorbuf, "widget id `%s' not found", argv[1]);
		set_result(errorbuf, TCL_VOLATILE);
		return (1);
	}

	delete_tool_object(t);
	set_result("0", TCL_VOLATILE);
	return (0);
}



/*
 *	xvloop:
 *
 *	XView driver for stopping the Notifier, and then
 *	restarting it for the specified window.
 */

int
xvloop(argc, argv)
	int	argc;
	char	**argv;
{
	Tool_object	*t;

	t = find_obj_byname(tool_head, argv[1]);
	if (!t) {
		sprintf(errorbuf, "widget id `%s' not found", argv[1]);
		set_result(errorbuf, TCL_VOLATILE);
		return (1);
	}
	notify_stop();
	tool_main = t;
	return (0);
}




/*
 *	display_error:
 *
 *	This procedure is called to display a message associated
 *	with some some sort of TCL programming error.
 */

display_error(owner, msg, x, y, show_trace)
	Xv_opaque	owner;
	char		*msg;
	int		x;
	int		y;
	int		show_trace;
{
 	char	*message[50];	/* currently max 49 lines in a trace */
	char	*p;
	int	i, n;
	Attr	attr_list[20];
	char	*errorinfo;
	Frame	root = NULL;

	/*
	 * The notice package doesn't recognize NEWLINE's, so we have to
	 * identify each line that ends in a NEWLINE.  Make a copy of the
	 * original message, replace each NEWLINE with NULL, and record
	 * addresses of each NULL-terminated string.
	 */
	n = 0;
	p = strdup(msg);
	while (p && *p) {
		message[n++] = p;
		p = strchr(p, '\n');
		if (!p)
			break;
		*p = NULL;
		p++;
	}
	message[n] = NULL;

	i = 0;
	attr_list[i++] = (Attr)NOTICE_FOCUS_XY;
	attr_list[i++] = (Attr)x;
	attr_list[i++] = (Attr)y;
	attr_list[i++] = (Attr)NOTICE_MESSAGE_STRINGS_ARRAY_PTR;
	attr_list[i++] = (Attr)message;
	attr_list[i++] = (Attr)NOTICE_BUTTON_YES;
	attr_list[i++] = (Attr)"OK";
	attr_list[i++] = (Attr)XV_SHOW;
	attr_list[i++] = (Attr)TRUE;
	if (!show_trace) {
		errorinfo = get_errorinfo();
		if (errorinfo && errorinfo[0]) {
			attr_list[i++] = (Attr)NOTICE_BUTTON_NO;
			attr_list[i++] = (Attr)"View Trace";
			attr_list[i++] = (Attr)NOTICE_STATUS;
			attr_list[i++] = (Attr)(&i);
			/* Ok to use 'i' */
		}
	}
	attr_list[i++] = (Attr)NULL;

	if (owner == NULL) {
		root = (Frame)xv_create(NULL, FRAME,
			XV_SHOW, FALSE, NULL);
		owner = root;
	}
 	i = NOTICE_YES;	/* default */
	xv_create(owner, NOTICE,
 	    ATTR_LIST, attr_list,
	    NULL);
	/* if we created a fake root, destroy it */
	if (root) {
		xv_destroy(root);
		root = NULL;
		owner = NULL;	/* delete dangling reference */
	}
 	/* no attempt to handle too many entries in attr_list */

	/*
	 * If trace is desired, dump out the contents of the global
	 * TCL variable "errorInfo".
	 */
	if (i == NOTICE_NO)
		display_error(owner, errorinfo, x, y, 1);

 	/* Only need to free the strdup'ed copy of the original message */
	if (n > 0)
		free(message[0]);

	/*
	 * Now execute a harmless TCL command that's guaranteeed to
	 * succeed.  This is to force TCL to reset the "errorInfo" variable,
	 * which it normally does after each successfull command.  Otherwise,
	 * it will keep appending to "errorInfo", and 2 consecutive errors
	 * would lead to erroneous trace information.
	 */
	if (!show_trace)
		Tcl_execute("info cmdcount");
}
