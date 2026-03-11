#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_stubs.c 1.9 91/09/13";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_stubs.c	-- routine to handle popup event processing.
 * 
 * originally generated from devguide, then hand modified.
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/xv_xrect.h>
#include <xview_private/txt2_impl.h>
#include <xview_private/txt2_ui.h>

/*
 * Instance XV_KEY_DATA key.  An instance is a set of related user interface
 * objects.  A pointer to an object's instance is stored under this key in
 * every object.  This must be a global variable.
 */
Attr_attribute  INSTANCE;

/* used to define button hit status, meaning have to do something */

#define	BUTTON_HIT	(event_is_up(event) && (event_action(event) == ACTION_SELECT))

/*
 * these are globally available within program (mistake?)
 */
static texti_load_objects *texti_load_d;
static texti_store_objects *texti_store_d;
static texti_include_objects *texti_include_d;
static texti_linenumber_objects *texti_linenumber_d;
static texti_find_marked_objects *texti_find_marked_d;
static texti_find_replace_objects *texti_find_replace_d;
static short    first_time = TRUE;
static Textob  *local_textsw;	/* this has to go later */

extern char    *text_debug_event_name();

static void
texti_initialize_popups(textsw)
    Textob         *textsw;
{
    INSTANCE = xv_unique_key();

    /*
     * Initialize user interface components.
     */
    texti_load_d = texti_load_objects_initialize(NULL, NULL);
    texti_store_d = texti_store_objects_initialize(NULL, NULL);
    texti_include_d = texti_include_objects_initialize(NULL, NULL);
    texti_linenumber_d = texti_linenumber_objects_initialize(NULL, NULL);
    texti_find_marked_d = texti_find_marked_objects_initialize(NULL, NULL);
    texti_find_replace_d = texti_find_replace_objects_initialize(NULL, NULL);

    local_textsw = textsw;

    first_time = FALSE;
}

static          Xv_opaque
texti_find_popup(textsw, popup_id)
    Textob         *textsw;
    Textsw_popup_id popup_id;
{
    Xv_opaque       popup = NULL;

    /* side effects are us.. */
    if (first_time == TRUE)
	texti_initialize_popups(textsw);

    switch (popup_id) {
      case TEXTSW_POPUP_LOAD:
	popup = (Xv_opaque) texti_load_d->load;
	break;
      case TEXTSW_POPUP_STORE:
	popup = (Xv_opaque) texti_store_d->store;
	break;
      case TEXTSW_POPUP_INCLUDE:
	popup = (Xv_opaque) texti_include_d->include;
	break;
      case TEXTSW_POPUP_LINENUMBER:
	popup = (Xv_opaque) texti_linenumber_d->linenumber;
	break;
      case TEXTSW_POPUP_FIND_MARKED:
	popup = (Xv_opaque) texti_find_marked_d->find_marked;
	break;
      case TEXTSW_POPUP_FIND_REPLACE:
	popup = (Xv_opaque) texti_find_replace_d->find_replace;
	break;
    }

    return popup;
}


Pkg_private void
txt2_activate_popup(textsw, popup_id)
    Textob         *textsw;
    Textsw_popup_id popup_id;
{
    Xv_opaque       popup = texti_find_popup(textsw, popup_id);

    if (popup != NULL)
	xv_set(popup, XV_SHOW, TRUE, WIN_FRONT, NULL);
}


/*
 * Event callback function for `load'.
 */
Notify_value
texti_load(win, event, arg, type)
    Xv_window       win;
    Event          *event;
    Notify_arg      arg;
    Notify_event_type type;
{
    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_load: event (%s)\n",
		    text_debug_event_name(event));

    return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Event callback function for `loadb'.
 */
void
texti_loadb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    char           *file, *dir, *path;
    texti_load_objects *ip = (texti_load_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_loadb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	dir = (char *) xv_get(ip->load_dirt, PANEL_VALUE);
	file = (char *) xv_get(ip->load_filet, PANEL_VALUE);

	(void) txt2_construct_path(dir, file, &path);

	strcpy(textsw->action_text, path);

	txt2_perform_action(textsw, NULL, ACTION_LOAD);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `store'.
 */
Notify_value
texti_store(win, event, arg, type)
    Xv_window       win;
    Event          *event;
    Notify_arg      arg;
    Notify_event_type type;
{
    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_store: event (%s)\n",
		    text_debug_event_name(event));

    return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Event callback function for `storeb'.
 */
void
texti_storeb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    char           *file, *dir, *path;
    texti_store_objects *ip = (texti_store_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_storeb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	dir = (char *) xv_get(ip->store_dirt, PANEL_VALUE);
	file = (char *) xv_get(ip->store_filet, PANEL_VALUE);

	(void) txt2_construct_path(dir, file, &path);

	strcpy(textsw->action_text, path);

	txt2_perform_action(textsw, NULL, TEXT_ACTION_SAVE_FILE);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `include'.
 */
Notify_value
texti_include(win, event, arg, type)
    Xv_window       win;
    Event          *event;
    Notify_arg      arg;
    Notify_event_type type;
{
    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_include: event (%s)\n",
		    text_debug_event_name(event));

    return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Event callback function for `includeb'.
 */
void
texti_includeb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    char           *file, *dir, *path;
    texti_include_objects *ip = (texti_include_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_includeb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	dir = (char *) xv_get(ip->include_dirt, PANEL_VALUE);
	file = (char *) xv_get(ip->include_filet, PANEL_VALUE);

	(void) txt2_construct_path(dir, file, &path);

	strcpy(textsw->action_text, path);

	txt2_perform_action(textsw, NULL, ACTION_INCLUDE_FILE);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `linenumber'.
 */
Notify_value
texti_linenumber(win, event, arg, type)
    Xv_window       win;
    Event          *event;
    Notify_arg      arg;
    Notify_event_type type;
{
    /*Textob         *textsw = local_textsw;*/

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_linenumber: event (%s)\n",
		    text_debug_event_name(event));

    return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Event callback function for `selectlineb'.
 */
void
texti_selectlineb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    int             lineno;
    texti_linenumber_objects *ip = (texti_linenumber_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_selectlineb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	lineno = (int) xv_get(ip->linenumt, PANEL_VALUE);

	textsw->action_data[0] = --lineno;

	txt2_perform_action(textsw, NULL, TEXT_ACTION_PROG_SELECT_LINE);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `find_marked'.
 */
Notify_value
texti_find_marked(win, event, arg, type)
    Xv_window       win;
    Event          *event;
    Notify_arg      arg;
    Notify_event_type type;
{
    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_find_marked: event (%s)\n",
		    text_debug_event_name(event));

    return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Event callback function for `findpairb'.
 */
void
texti_findpairb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    int             delim, direct;
    texti_find_marked_objects *ip = (texti_find_marked_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_findpairb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	delim = (int) xv_get(ip->text_marked_pairc, PANEL_VALUE);
	direct = (int) xv_get(ip->text_search_dirc, PANEL_VALUE);

	txt2_package_delim_direction(textsw, delim, direct);

	txt2_perform_action(textsw, NULL, TEXT_ACTION_FIND_PAIR);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `insertpairb'.
 */
void
texti_insertpairb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    int             delim, direct;
    texti_find_marked_objects *ip = (texti_find_marked_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_insertpairb: event (%s)\n",
		    text_debug_event_name(event));


    if (BUTTON_HIT) {

	delim = (int) xv_get(ip->text_marked_pairc, PANEL_VALUE);
	direct = (int) xv_get(ip->text_search_dirc, PANEL_VALUE);

	txt2_package_delim_direction(textsw, delim, direct);

	txt2_perform_action(textsw, NULL, TEXT_ACTION_INSERT_PAIR);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `removepairb'.
 */
void
texti_removepairb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    int             delim, direct;
    texti_find_marked_objects *ip = (texti_find_marked_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_removepairb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	delim = (int) xv_get(ip->text_marked_pairc, PANEL_VALUE);
	direct = (int) xv_get(ip->text_search_dirc, PANEL_VALUE);

	txt2_package_delim_direction(textsw, delim, direct);

	txt2_perform_action(textsw, NULL, TEXT_ACTION_REMOVE_PAIR);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `find_replace'.
 */
Notify_value
texti_find_replace(win, event, arg, type)
    Xv_window       win;
    Event          *event;
    Notify_arg      arg;
    Notify_event_type type;
{
    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_find_replace: event (%s)\n",
		    text_debug_event_name(event));

    return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Event callback function for `findb'. this currently has no active function
 */
void
texti_findb(item, event)
    Panel_item      item;
    Event          *event;
{
    /*
     * Textob      *textsw = local_textsw;
     * char	   *finds, *repls;
     * texti_find_replace_objects *ip = (texti_find_replace_objects *)
     *	xv_get(item, XV_KEY_DATA, INSTANCE);
     */

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_findb: event (%s)\n",
		    text_debug_event_name(event));

    /*
     * if( BUTTON_HIT ) {
     * 
     * finds	= (char*)xv_get( ip->findt,    PANEL_VALUE ); repls	=
     * (char*)xv_get( ip->replacet, PANEL_VALUE );
     * 
     * txt2_package_find_replace( textsw, finds, repls );
     * 
     * txt2_perform_action( textsw, NULL, ACTION_FIND_FORWARD ); }
     */

    panel_default_handle_event(item, event);
}

/*
 * events for find forward and backward
 */
/*ARGSUSED*/
void
texti_findm_forward(menu, item)
    Menu            menu;
    Menu_item       item;
{
    Textob         *textsw = local_textsw;
    char           *finds, *repls;
    texti_find_replace_objects *ip = (texti_find_replace_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    finds = (char *) xv_get(ip->findt, PANEL_VALUE);
    repls = (char *) xv_get(ip->replacet, PANEL_VALUE);

    txt2_package_find_replace(textsw, finds, repls);

    txt2_perform_action(textsw, NULL, ACTION_FIND_FORWARD);
}

/*ARGSUSED*/
void
texti_findm_backward(menu, item)
    Menu            menu;
    Menu_item       item;
{
    Textob         *textsw = local_textsw;
    char           *finds, *repls;
    texti_find_replace_objects *ip = (texti_find_replace_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    finds = (char *) xv_get(ip->findt, PANEL_VALUE);
    repls = (char *) xv_get(ip->replacet, PANEL_VALUE);

    txt2_package_find_replace(textsw, finds, repls);

    txt2_perform_action(textsw, NULL, ACTION_FIND_BACKWARD);
}

/*
 * Event callback function for `replaceb'.
 */
void
texti_replaceb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    char           *finds, *repls;
    texti_find_replace_objects *ip = (texti_find_replace_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_replaceb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	finds = (char *) xv_get(ip->findt, PANEL_VALUE);
	repls = (char *) xv_get(ip->replacet, PANEL_VALUE);

	txt2_package_find_replace(textsw, finds, repls);

	txt2_perform_action(textsw, NULL, ACTION_REPLACE);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `find_replaceb'.
 */
void
texti_find_replaceb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    char           *finds, *repls;
    texti_find_replace_objects *ip = (texti_find_replace_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_find_replaceb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	finds = (char *) xv_get(ip->findt, PANEL_VALUE);
	repls = (char *) xv_get(ip->replacet, PANEL_VALUE);

	txt2_package_find_replace(textsw, finds, repls);

	txt2_perform_action(textsw, NULL, TEXT_ACTION_FIND_REPLACE);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `replace_findb'.
 */
void
texti_replacer_findb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    char           *finds, *repls;
    texti_find_replace_objects *ip = (texti_find_replace_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_replacer_findb: event (%s)\n",
		    text_debug_event_name(event));

    if (BUTTON_HIT) {

	finds = (char *) xv_get(ip->findt, PANEL_VALUE);
	repls = (char *) xv_get(ip->replacet, PANEL_VALUE);

	txt2_package_find_replace(textsw, finds, repls);

	txt2_perform_action(textsw, NULL, TEXT_ACTION_REPLACE_FIND);
    }
    panel_default_handle_event(item, event);
}


/*
 * Event callback function for `replace_allb'.
 */
void
texti_replace_allb(item, event)
    Panel_item      item;
    Event          *event;
{
    Textob         *textsw = local_textsw;
    char           *finds, *repls;
    int             alltext;
    texti_find_replace_objects *ip = (texti_find_replace_objects *)
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_replace_allb: event (%s)\n",
		    text_debug_event_name(event));

    panel_default_handle_event(item, event);

    if (BUTTON_HIT) {

	finds = (char *) xv_get(ip->findt, PANEL_VALUE);
	repls = (char *) xv_get(ip->replacet, PANEL_VALUE);
	alltext = (int) xv_get(ip->alltextb, PANEL_VALUE);

	txt2_package_find_replace(textsw, finds, repls);

	/* the alltext is hidden in the action_data also... */
	textsw->action_data[2] = alltext;

	txt2_perform_action(textsw, NULL, TEXT_ACTION_REPLACE_ALL);
    }
    panel_default_handle_event(item, event);
}

/*
 * Event callback function for `alltextb'.
 */
void
texti_alltextb(item, event)
    Panel_item      item;
    Event          *event;
{
    xv_get(item, XV_KEY_DATA, INSTANCE);

    /* debugging message */
    if (txt_popup_debug)
	printf("texti: texti_alltextb: event (%s)\n",
		    text_debug_event_name(event));

    panel_default_handle_event(item, event);
}
