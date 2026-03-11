/* @(#)buttons.c       2.17 - 92/02/26 */


/* button.c -- define button operations */



#include <stdio.h>
#include <errno.h>
#include <ctype.h>
#include <memory.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/font.h>

#include "glob.h"
#include "header.h"
#include "mle.h"
#include "../maillib/ck_strings.h"

#define DEBUG_FLAG mt_debugging
extern DEBUG_FLAG;
#include "debug.h"

extern Frame mt_frame;



struct button {
	struct button * b_next;

	char *		b_name;		/* internal name */
	void *		b_menu;		/* submenu ptr */
	void 		(*b_notify)();	/* notify proceedure */
	char *		b_helpid;	/* help text */
	void *		b_client_data;
};


struct binding {
	struct binding *b_next;

	int		b_row;
	int		b_col;
	char *		b_label;
	char *		b_name;

	void		(*b_callback)();
	void *		b_callarg;

	struct button *	b_button;
	Panel_item	b_item;
	int		b_realwidth;
	int		b_labelwidth;
	int		b_errorgiven : 1;
	int		b_userdefined : 1;
	int		b_x;		/* x and y pos for callbacks */
	int		b_y;
};


static	struct button *	sys_button_list;
static	struct binding *binding_list;
static	struct binding *last_binding;



void		commit_buttons();


#define STREQ(a,b)	(!strcmp((a),(b)))

static struct button *
alloc_button(name)
char *name;
{
	struct button *b;

	b = ck_malloc(sizeof *b);

	memset((char *)b, '\0', sizeof *b);
	b->b_name = ck_strdup(name);

	return(b);
}


static void
free_button(b)
struct button *b;
{
	ck_free(b->b_name);
	ck_free(b);
}


static struct binding *
alloc_binding(label, name)
char *label;
char *name;
{
	struct binding *b;

	b = ck_malloc(sizeof *b);

	memset((char *)b, '\0', sizeof *b);
	b->b_label = ck_strdup(label);
	b->b_name = ck_strdup(name);

	return(b);
}


static void
free_binding(b)
struct binding *b;
{
	ck_free(b->b_label);
	ck_free(b->b_name);
	ck_free(b);
}


/*
 * given a name, return a button structure (or null if the name wasn't found 
 */
static struct button *
find_button_on_list(name, list)
char *name;
struct button *list;
{
	while (list) {
		if (STREQ(list->b_name, name)) {
			return(list);
		}
		list = list->b_next;
	}
	return (NULL);
}

static struct button *
find_button(name)
char *name;
{
	struct button *b;

	b = find_button_on_list(name, sys_button_list);

	return (b);
}


/*
 * this is a public function
 *
 * define_sys_button defines a "system" button to the code.  A system
 * button is one the user can't delete, and is one of the "fundamental"
 * button types.  If we ever allow user-built menu buttons then
 * this will be a more important concept.
 *
 * This routine is called with:
 *
 * name - the "public" name of this button.  These must be unique
 *	within the system.
 *
 * notify - if this button does not have a menu, then it needs a notify
 *	routine.  This routine is called when the button is selected.
 *
 *	*IMPORTANT NOTE* the notify proceedure is called with a null
 *	Menu argument and a special Menu_item.  This menu item is
 *	set up to have the specified client data, but no other values
 *	are preserved.  You must not check for anything but client data
 *	in the notify proceedure.
 *
 * menu - the menu to be displayed for this button
 *
 * helpid - the help string for this button
 *
 * client_data - passed along to the notify proceedure
 *
 *
 * return value: 1 for success, 0 for failure.
 */
int
define_sys_button(name, notify, menu, helpid, client_data)
char *name;
void (*notify)();
void *menu;
char *helpid;
void *client_data;
{
	struct button *b;

	if (find_button(name)) {
		/* an error -- no duplicate names */
		return (0);
	}

	b = alloc_button(name);

	b->b_menu = menu;
	b->b_notify = notify;
	b->b_helpid = helpid;
	b->b_client_data = client_data;

	b->b_next = sys_button_list;
	sys_button_list = b;

	return(1);
}
static struct binding *
find_binding(row, col)
int row;
int col;
{
	struct binding *b;

	for (b = binding_list; b; b = b->b_next) {
		if (b->b_row == row && b->b_col == col) break;
	}
	return (b);
}



/*
 * this is a public function.  it returns the label of the button
 * at position (row, col), or zero if there is no button there
 */
int
get_button_at_position(row, col, label, name)
int row;
int col;
char **label;
char **name;
{
	struct binding *b;

	b = find_binding(row, col);

	if (! b)  return (0);

	if (label) {
		*label = b->b_label;
	}

	if (name) {
		if (b->b_button) {
			*name = b->b_button->b_name;
		}
	}

	return (1);

}




static void
delete_binding(b)
struct binding *b;
{
	struct binding *list;

	/* first, delete it from the list */
	if (binding_list == b) {
		/* special case the head of the list */
		binding_list = b->b_next;

		/* check to see if this is the last thing on the list */
		if (last_binding == b) last_binding = NULL;
	} else {
		for (list = binding_list; list->b_next; list = list->b_next) {
			if (list->b_next == b) {
				list->b_next = b->b_next;
				break;
			}
		}

		/* see if we just deleted the last binding */
		if (! b->b_next) {
			last_binding = list;
		}
	}

	/* now get rid of the button */
	free_binding(b);
}


static void
add_binding(b)
struct binding *b;
{
	if (last_binding) {
		last_binding->b_next = b;
		last_binding = b;
	} else {
		/* first element on the list */
		binding_list = last_binding = b;
	}
}



/*
 * just a big hole to put initialization code into
 */
static void
init_binding()
{
}



/*
 * our notify routine, used to send things on to menu_items
 */
static int
notify_proc(item, ie)
Panel_item item;
Event *ie;
{
	struct button *b;
	static Menu_item bogus_item;

	b = (struct button *) xv_get(item, PANEL_CLIENT_DATA);

	/* we have to do this in order to get a menu_item for the notify
	 * proc.  implicit assumption: the notify proc only uses menu_item
	 * (not menu), and only looks at the client_data in the item.
	 */

	if (b->b_notify) {
		if (! bogus_item) {
			bogus_item = xv_create(NULL, MENUITEM, 0);
		}

		xv_set(bogus_item, MENU_CLIENT_DATA, b->b_client_data, 0);
		(*b->b_notify)(NULL, bogus_item, ie);
	}

	return (XV_OK);
}



/*
 * Just like bind_button, but with a user flag.  The user
 * flag allows us to delete existing bindings
 */
void
bind_button_user(row, col, label, name, user)
int row;
int col;
char *label;
char *name;
int user;
{
	struct binding *bind;
	Panel_item item;

	init_binding();

	MP(("bind_button_user(%d, %d, %s, %s, %d)\n",
		row, col, label, name, user));

	if (row < 0 || col < 0) {
		return;
	}

	bind = find_binding(row, col);
	if (bind) {
		if (! user) {
			/* we don't let system buttons override user ones */
			return;
		}

		if (STREQ(label, bind->b_label) && STREQ(name, bind->b_name)) {
			/* this is really the same button... */
			return;
		}

		/* there is already a button at this position */
		DP(("bind_button_user: button %s already here\n",
			bind->b_label));

		xv_set(bind->b_item,
			PANEL_ITEM_MENU, NULL,
			0);
		
		/* Don't make this destroy_safe because it won't
		 * refresh when we apply props and the buttons
		 * are updated
		 */
		xv_destroy(bind->b_item);
		delete_binding(bind);
	}

	/* allocate a new binding structure */
	bind = alloc_binding(label, name);

	bind->b_row = row;
	bind->b_col = col;

	add_binding(bind);

	/* make the user buttons show up; system buttons explicitly
	 * call the commit routine on their own...
	 */
	if (user) {
		commit_buttons();
		if (mt_frame) {
			window_fit_height(mt_frame);
		}
	}

}



/*
 * the public bind-a-button routine
 *
 * This proceedure actually arranges to put a button up on the screen.
 * The buttons are arranged in rows and columns; the columns are lined up
 * vertically.  If there is already a button existing at this row/column,
 * then it is deleted.
 *
 * row - the row to use for this button.
 *
 * col - the column to use for this button.
 *
 * label - the displayed text for the button (PANEL_LABEL_STRING)
 *
 * name - the internal button name to map this label to.
 *
 * user - a user definition.  User defines can override system defs, but
 *	not visa versa.
 */
void
bind_button(row, col, label, name)
int row;
int col;
char *label;
char *name;
{
	bind_button_user(row, col, label, name, 0);
}



/*
 * the 2nd half of binding, that we can only do if the button
 * already exists
 */
static void
bind_button2(bind)
struct binding *bind;
{
	struct button *button;
	struct header_data *hd;

	hd = mt_get_header_data(mt_frame);

	button = find_button(bind->b_name);

	if (! button) {
		return;
	}

	bind->b_button = button;

	/* get the panel item to display */
	bind->b_item = xv_create(hd->hd_cmdpanel, PANEL_BUTTON,
		PANEL_LABEL_STRING, bind->b_label,
		XV_SHOW, FALSE,
		0);

	xv_set(bind->b_item,
		PANEL_ITEM_MENU, button->b_menu,
		XV_HELP_DATA, button->b_helpid,
		PANEL_CLIENT_DATA, button,
		0);

	bind->b_realwidth = xv_get(bind->b_item, XV_WIDTH);
	bind->b_labelwidth = xv_get(bind->b_item, PANEL_LABEL_WIDTH);

	if (button->b_notify) {
		xv_set(bind->b_item, PANEL_NOTIFY_PROC, notify_proc, 0);
	}

}




/*
 * this is a public function
 *
 * commit_buttons make the current bindings public and updates
 * the panel.  This routine actually figures out where everything
 * should go.  Nothing is displayed until this routine is called.
 */
void
commit_buttons()
{
	int max_row;
	int max_col;
	int row_gap;
	int col;
	struct binding *b;
	struct header_data *hd;
	int border;
	int width;
	int max_width;
	int spacing;

	/* don't bother if we haven't finished initializing */
	if (! sys_button_list) return;

	hd = mt_get_header_data(mt_frame);

	/* find the maximum row number, and bind any user defined buttons */
	max_row = max_col = -1;
	for (b = binding_list; b ; b = b->b_next) {
		max_col = MAX(max_col, b->b_col);
		max_row = MAX(max_row, b->b_row);

		if (! b->b_button && ! b->b_callback) {
			bind_button2(b);
			if (! b->b_button && ! b->b_errorgiven) {
				/* STRING_EXTRACTION -
				 *
				 * This message is printed out when the
				 * user has a "button" command in mailrc
				 * that does not map to a defined button
				 *
				 * The first %s is the name of the mailtool
				 * program; the second is the name that wasn't
				 * found.
				 */
				fprintf(stderr,
					gettext(
				    "%s: There is no button by the name %s\n"),
					mt_cmdname, b->b_name);

				b->b_errorgiven = 1;
			}
		}
	}

	/* if there are no buttons then just return */
	if (max_row < 0) return;

	border = xv_col(hd->hd_cmdpanel, 0);
	row_gap = xv_get(hd->hd_cmdpanel, WIN_ROW_GAP);

	MP(("xv_row(panel, 0) = %d\n", xv_row(hd->hd_cmdpanel, 0)));
	MP(("xv_row(panel, 1) = %d\n", xv_row(hd->hd_cmdpanel, 1)));
	MP(("row_gap = %d\n", row_gap));


	/* walk our way in, column by column */
	for (col = 0; col <= max_col; col++) {
		max_width = 0;

		/* adjust the buttons in this row, and figure out how
		 * wide they are
		 */
		for (b = binding_list; b; b = b->b_next) {
			if (b->b_col != col) continue;

			/* run through and get the width */
			max_width = MAX(b->b_realwidth, max_width);
		}

		for (b = binding_list; b; b = b->b_next) {
			if (b->b_col != col) continue;

			if (b->b_callback) {
				b->b_x = border;
				b->b_y = xv_row(hd->hd_cmdpanel, b->b_row);
				continue;
			} else if (! b->b_button) {
				continue;
			}

			/* now adjust the width */
			spacing = max_width - b->b_realwidth;

			xv_set(b->b_item,
				XV_Y, xv_row(hd->hd_cmdpanel, b->b_row),
				XV_X, border,
				PANEL_LABEL_WIDTH, b->b_labelwidth + spacing,
				XV_SHOW, FALSE,
				0);
		}

		border += max_width + row_gap;
	}

	/* now go back and set stuff to show */
	for (b = binding_list; b; b = b->b_next) {
		if (b->b_callback) {
			(*b->b_callback)(b->b_callarg, b->b_x, b->b_y);
		} else if (b->b_button) {
			xv_set(b->b_item, XV_SHOW, TRUE, 0);
		}
	}

	/* now resize the panel */
	window_fit_height(hd->hd_cmdpanel);

	DP(("old panel height %d\n", xv_get(hd->hd_cmdpanel, XV_HEIGHT)));

#if 1
	/* hack -- avoid the extra whitespace at the bottom */
	/* ZZZ: what's the right spacing?  how much of a border should
	 * we have at the bottom?  right now, we have almost none.
	 * should we leave xv_row(panel,0) (i.e. 4 pixels)?
	 */
	border = xv_row(hd->hd_cmdpanel, max_row +1);
	xv_set(hd->hd_cmdpanel, WIN_HEIGHT, border, 0);

	DP(("new panel height %d\n", xv_get(hd->hd_cmdpanel, XV_HEIGHT)));
#endif

}



/*
 * the cmdline interface to defining buttons
 *
 * by arrangements with lex.c, we know that argv has the right number of args
 */
int
user_button(argv)
char **argv;
{
	int row;
	int col;
	char *label;
	char *name;

	row = atoi(argv[0]);
	col = atoi(argv[1]);
	label = argv[2];
	name = argv[3];

	/* STRING_EXTRACTION -
	 *
	 * we give this error if the user tries to redefine a button
	 * on the first row.  %s is the program name, and %s is the button
	 * label.
	 */
	if (row <= 0) {
		fprintf(stderr, "%s: can't define button %s on the first row\n",
			mt_cmdname, label);
		return (0);
	}

	/* only do half the binding because we read the database before
	 * we have defined any buttons
	 *
	 * we'll patch this up at commit_bindings time
	 */
	bind_button_user(row, col, label, name, 1);

	return (0);
}



/* this is a public function
 *
 * This routine is really a hack: I needed a way to set the position
 * of the "File Menu" string; this procedure is it.  This basically
 * defines a "virtual button" at the given position, and calls the
 * callback proceedure whenever we would have set the button's postion.
 *
 * The callback proceedure is called with the specified callarg, and the
 * x and y position for the cell.
 */
void
set_button_callback(row, col, callback, callarg)
int row;
int col;
void (*callback)();
void *callarg;
{
	struct binding *b;

	b = alloc_binding("", "");

	b->b_callback = callback;
	b->b_callarg = callarg;
	b->b_row = row;
	b->b_col = col;

	add_binding(b);
}


