#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_ui.c 1.12 92/01/06";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/text.h>
#include <xview/tty2.h>
#include <xview/xv_xrect.h>
#include <xview_private/txt2_ui.h>

#ifdef DEBUG
Pkg_private void *txt2_calloc();
Pkg_private void *txt2_malloc();
#define txt2_alloc(t) \
  ((( xv_alloc_save_ret = (void *)txt2_calloc( 1, sizeof( t ))) ? (void)0 : \
    xv_alloc_error()) \
   , xv_alloc_save_ret )
#else
#define txt2_calloc(num, size) xv_calloc(num_size)
#define txt2_malloc(size) xv_malloc(size)
#define txt2_alloc(t) \
  ((( xv_alloc_save_ret = (void *)calloc( 1, sizeof( t ))) ? (void)0 : \
    xv_alloc_error()) \
   , xv_alloc_save_ret )
#endif /* DEBUG */

extern void     texti_findm_forward(), texti_findm_backward();

/*
 * Create object `forbackm' in the specified instance.
 * 
 */
/*ARGSUSED*/
Xv_opaque
texti_forbackm_create(ip, owner)
    caddr_t        *ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(XV_NULL, MENU_COMMAND_MENU,
		    XV_KEY_DATA, INSTANCE, ip,
		    MENU_ITEM,
		    XV_KEY_DATA, INSTANCE, ip,
		    MENU_STRING, "Forward",
		    MENU_ACTION_PROC, texti_findm_forward,
		    NULL,
		    MENU_ITEM,
		    XV_KEY_DATA, INSTANCE, ip,
		    MENU_STRING, "Backward",
		    MENU_ACTION_PROC, texti_findm_backward,
		    NULL,
		    NULL);
    return obj;
}

/*
 * Create object `alltextm' in the specified instance.
 * 
 */
/*ARGSUSED*/
Xv_opaque
texti_alltextm_create(ip, owner)
    caddr_t        *ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(XV_NULL, MENU_COMMAND_MENU,
		    XV_KEY_DATA, INSTANCE, ip,
		    MENU_ITEM,
		    XV_KEY_DATA, INSTANCE, ip,
		    MENU_STRING, "All Text",
		    NULL,
		    MENU_ITEM,
		    XV_KEY_DATA, INSTANCE, ip,
		    MENU_STRING, "To End",
		    NULL,
		    MENU_GEN_PIN_WINDOW, (Xv_opaque) ip[0], "All Text",
		    NULL);
    return obj;
}

/*
 * Initialize an instance of object `load'.
 */
texti_load_objects *
texti_load_objects_initialize(ip, owner)
    texti_load_objects *ip;
    Xv_opaque       owner;
{
    if (!ip && !(ip = txt2_alloc(texti_load_objects)))
	return (texti_load_objects *) NULL;
    if (!ip->load)
	ip->load = texti_load_load_create(ip, owner);
    if (!ip->c1)
	ip->c1 = texti_load_c1_create(ip, ip->load);
    if (!ip->load_dirt)
	ip->load_dirt = texti_load_load_dirt_create(ip, ip->c1);
    if (!ip->load_filet)
	ip->load_filet = texti_load_load_filet_create(ip, ip->c1);
    if (!ip->loadb)
	ip->loadb = texti_load_loadb_create(ip, ip->c1);
    return ip;
}

/*
 * Create object `load' in the specified instance.
 * 
 */
Xv_opaque
texti_load_load_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern Notify_value texti_load();
    Xv_opaque       obj;

    obj = xv_create(owner, FRAME_CMD,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_WIDTH, 491,
		    XV_HEIGHT, 105,
		    XV_LABEL, "Text:Load",
		    XV_SHOW, FALSE,
		    FRAME_SHOW_FOOTER, FALSE,
		    FRAME_SHOW_RESIZE_CORNER, FALSE,
		    FRAME_CMD_PUSHPIN_IN, FALSE,
		    NULL);
    xv_set(obj, WIN_CONSUME_EVENTS,
	   NULL, NULL);
    notify_interpose_event_func(obj,
				(Notify_func) texti_load, NOTIFY_SAFE);
    xv_set(xv_get(obj, FRAME_CMD_PANEL), WIN_SHOW, FALSE, NULL);
    return obj;
}

/*
 * Create object `c1' in the specified instance.
 * 
 */
Xv_opaque
texti_load_c1_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 0,
		    XV_Y, 0,
		    XV_WIDTH, WIN_EXTEND_TO_EDGE,
		    XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		    WIN_BORDER, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `load_dirt' in the specified instance.
 * 
 */
Xv_opaque
texti_load_load_dirt_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 32,
		    XV_Y, 8,
		    XV_WIDTH, 443,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, "Directory:",
		    PANEL_VALUE_X, 107,
		    PANEL_VALUE_Y, 8,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 46,
		    PANEL_VALUE_STORED_LENGTH, 255,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `load_filet' in the specified instance.
 * 
 */
Xv_opaque
texti_load_load_filet_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 68,
		    XV_Y, 40,
		    XV_WIDTH, 405,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, "File:",
		    PANEL_VALUE_X, 105,
		    PANEL_VALUE_Y, 40,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 46,
		    PANEL_VALUE_STORED_LENGTH, 256,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `loadb' in the specified instance.
 * 
 */
Xv_opaque
texti_load_loadb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_loadb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 216,
		    XV_Y, 72,
		    XV_WIDTH, 72,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Load File",
		    PANEL_EVENT_PROC, texti_loadb,
		    NULL);
    return obj;
}

/*
 * Initialize an instance of object `store'.
 */
texti_store_objects *
texti_store_objects_initialize(ip, owner)
    texti_store_objects *ip;
    Xv_opaque       owner;
{
    if (!ip && !(ip = txt2_alloc(texti_store_objects)))
	return (texti_store_objects *) NULL;
    if (!ip->store)
	ip->store = texti_store_store_create(ip, owner);
    if (!ip->c2)
	ip->c2 = texti_store_c2_create(ip, ip->store);
    if (!ip->store_dirt)
	ip->store_dirt = texti_store_store_dirt_create(ip, ip->c2);
    if (!ip->store_filet)
	ip->store_filet = texti_store_store_filet_create(ip, ip->c2);
    if (!ip->storeb)
	ip->storeb = texti_store_storeb_create(ip, ip->c2);
    return ip;
}

/*
 * Create object `store' in the specified instance.
 * 
 */
Xv_opaque
texti_store_store_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern Notify_value texti_store();
    Xv_opaque       obj;

    obj = xv_create(owner, FRAME_CMD,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_WIDTH, 493,
		    XV_HEIGHT, 109,
		    XV_LABEL, "Text:Store",
		    XV_SHOW, FALSE,
		    FRAME_SHOW_FOOTER, FALSE,
		    FRAME_SHOW_RESIZE_CORNER, FALSE,
		    FRAME_CMD_PUSHPIN_IN, FALSE,
		    NULL);
    xv_set(obj, WIN_CONSUME_EVENTS,
	   NULL, NULL);
    notify_interpose_event_func(obj,
				(Notify_func) texti_store, NOTIFY_SAFE);
    xv_set(xv_get(obj, FRAME_CMD_PANEL), WIN_SHOW, FALSE, NULL);
    return obj;
}

/*
 * Create object `c2' in the specified instance.
 * 
 */
Xv_opaque
texti_store_c2_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 0,
		    XV_Y, 0,
		    XV_WIDTH, WIN_EXTEND_TO_EDGE,
		    XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		    WIN_BORDER, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `store_dirt' in the specified instance.
 * 
 */
Xv_opaque
texti_store_store_dirt_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 32,
		    XV_Y, 16,
		    XV_WIDTH, 451,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, "Directory:",
		    PANEL_VALUE_X, 107,
		    PANEL_VALUE_Y, 16,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 47,
		    PANEL_VALUE_STORED_LENGTH, 255,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `store_filet' in the specified instance.
 * 
 */
Xv_opaque
texti_store_store_filet_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 68,
		    XV_Y, 52,
		    XV_WIDTH, 413,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, "File:",
		    PANEL_VALUE_X, 105,
		    PANEL_VALUE_Y, 52,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 47,
		    PANEL_VALUE_STORED_LENGTH, 255,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `storeb' in the specified instance.
 * 
 */
Xv_opaque
texti_store_storeb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_storeb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 204,
		    XV_Y, 84,
		    XV_WIDTH, 123,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Store as New File",
		    PANEL_EVENT_PROC, texti_storeb,
		    NULL);
    return obj;
}

/*
 * Initialize an instance of object `include'.
 */
texti_include_objects *
texti_include_objects_initialize(ip, owner)
    texti_include_objects *ip;
    Xv_opaque       owner;
{
    if (!ip && !(ip = txt2_alloc(texti_include_objects)))
	return (texti_include_objects *) NULL;
    if (!ip->include)
	ip->include = texti_include_include_create(ip, owner);
    if (!ip->c3)
	ip->c3 = texti_include_c3_create(ip, ip->include);
    if (!ip->include_dirt)
	ip->include_dirt = texti_include_include_dirt_create(ip, ip->c3);
    if (!ip->include_filet)
	ip->include_filet = texti_include_include_filet_create(ip, ip->c3);
    if (!ip->includeb)
	ip->includeb = texti_include_includeb_create(ip, ip->c3);
    return ip;
}

/*
 * Create object `include' in the specified instance.
 * 
 */
Xv_opaque
texti_include_include_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern Notify_value texti_include();
    Xv_opaque       obj;

    obj = xv_create(owner, FRAME_CMD,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_WIDTH, 490,
		    XV_HEIGHT, 106,
		    XV_LABEL, "Text:Include",
		    XV_SHOW, FALSE,
		    FRAME_SHOW_FOOTER, FALSE,
		    FRAME_SHOW_RESIZE_CORNER, FALSE,
		    FRAME_CMD_PUSHPIN_IN, FALSE,
		    NULL);
    xv_set(obj, WIN_CONSUME_EVENTS,
	   NULL, NULL);
    notify_interpose_event_func(obj,
				(Notify_func) texti_include, NOTIFY_SAFE);
    xv_set(xv_get(obj, FRAME_CMD_PANEL), WIN_SHOW, FALSE, NULL);
    return obj;
}

/*
 * Create object `c3' in the specified instance.
 * 
 */
Xv_opaque
texti_include_c3_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 0,
		    XV_Y, 0,
		    XV_WIDTH, WIN_EXTEND_TO_EDGE,
		    XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		    WIN_BORDER, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `include_dirt' in the specified instance.
 * 
 */
Xv_opaque
texti_include_include_dirt_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 24,
		    XV_Y, 16,
		    XV_WIDTH, 451,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, "Directory:",
		    PANEL_VALUE_X, 99,
		    PANEL_VALUE_Y, 16,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 47,
		    PANEL_VALUE_STORED_LENGTH, 255,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `include_filet' in the specified instance.
 * 
 */
Xv_opaque
texti_include_include_filet_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 60,
		    XV_Y, 52,
		    XV_WIDTH, 413,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, "File:",
		    PANEL_VALUE_X, 97,
		    PANEL_VALUE_Y, 52,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 47,
		    PANEL_VALUE_STORED_LENGTH, 255,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `includeb' in the specified instance.
 * 
 */
Xv_opaque
texti_include_includeb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_includeb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 212,
		    XV_Y, 76,
		    XV_WIDTH, 89,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Include File",
		    PANEL_EVENT_PROC, texti_includeb,
		    NULL);
    return obj;
}

/*
 * Initialize an instance of object `linenumber'.
 */
texti_linenumber_objects *
texti_linenumber_objects_initialize(ip, owner)
    texti_linenumber_objects *ip;
    Xv_opaque       owner;
{
    if (!ip && !(ip = txt2_alloc(texti_linenumber_objects)))
	return (texti_linenumber_objects *) NULL;
    if (!ip->linenumber)
	ip->linenumber = texti_linenumber_linenumber_create(ip, owner);
    if (!ip->c4)
	ip->c4 = texti_linenumber_c4_create(ip, ip->linenumber);
    if (!ip->linenumt)
	ip->linenumt = texti_linenumber_linenumt_create(ip, ip->c4);
    if (!ip->selectlineb)
	ip->selectlineb = texti_linenumber_selectlineb_create(ip, ip->c4);
    return ip;
}

/*
 * Create object `linenumber' in the specified instance.
 * 
 */
Xv_opaque
texti_linenumber_linenumber_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern Notify_value texti_linenumber();
    Xv_opaque       obj;

    obj = xv_create(owner, FRAME_CMD,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_WIDTH, 306,
		    XV_HEIGHT, 84,
		    XV_LABEL, "Text:Line Number",
		    XV_SHOW, FALSE,
		    FRAME_SHOW_FOOTER, FALSE,
		    FRAME_SHOW_RESIZE_CORNER, FALSE,
		    FRAME_CMD_PUSHPIN_IN, FALSE,
		    NULL);
    xv_set(obj, WIN_CONSUME_EVENTS,
	   NULL, NULL);
    notify_interpose_event_func(obj,
				(Notify_func) texti_linenumber, NOTIFY_SAFE);
    xv_set(xv_get(obj, FRAME_CMD_PANEL), WIN_SHOW, FALSE, NULL);
    return obj;
}

/*
 * Create object `c4' in the specified instance.
 * 
 */
Xv_opaque
texti_linenumber_c4_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 0,
		    XV_Y, 0,
		    XV_WIDTH, WIN_EXTEND_TO_EDGE,
		    XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		    WIN_BORDER, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `linenumt' in the specified instance.
 * 
 */
Xv_opaque
texti_linenumber_linenumt_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_NUMERIC_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 56,
		    XV_Y, 16,
		    XV_WIDTH, 200,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, "Line Number:",
		    PANEL_VALUE_X, 157,
		    PANEL_VALUE_Y, 16,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 8,
		    PANEL_VALUE_STORED_LENGTH, 20,
		    PANEL_MAX_VALUE, 100000000,
		    PANEL_MIN_VALUE, 1,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `selectlineb' in the specified instance.
 * 
 */
Xv_opaque
texti_linenumber_selectlineb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_selectlineb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 84,
		    XV_Y, 56,
		    XV_WIDTH, 152,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Select Line at Number",
		    PANEL_EVENT_PROC, texti_selectlineb,
		    NULL);
    return obj;
}

/*
 * Initialize an instance of object `find_marked'.
 */
texti_find_marked_objects *
texti_find_marked_objects_initialize(ip, owner)
    texti_find_marked_objects *ip;
    Xv_opaque       owner;
{
    if (!ip && !(ip = txt2_alloc(texti_find_marked_objects)))
	return (texti_find_marked_objects *) NULL;
    if (!ip->find_marked)
	ip->find_marked = texti_find_marked_find_marked_create(ip, owner);
    if (!ip->c5)
	ip->c5 = texti_find_marked_c5_create(ip, ip->find_marked);
    if (!ip->text_marked_pairc)
	ip->text_marked_pairc = texti_find_marked_text_marked_pairc_create(ip, ip->c5);
    if (!ip->text_search_dirc)
	ip->text_search_dirc = texti_find_marked_text_search_dirc_create(ip, ip->c5);
    if (!ip->findpairb)
	ip->findpairb = texti_find_marked_findpairb_create(ip, ip->c5);
    if (!ip->insertpairb)
	ip->insertpairb = texti_find_marked_insertpairb_create(ip, ip->c5);
    if (!ip->removepairb)
	ip->removepairb = texti_find_marked_removepairb_create(ip, ip->c5);
    return ip;
}

/*
 * Create object `find_marked' in the specified instance.
 * 
 */
Xv_opaque
texti_find_marked_find_marked_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern Notify_value texti_find_marked();
    Xv_opaque       obj;

    obj = xv_create(owner, FRAME_CMD,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_WIDTH, 380,
		    XV_HEIGHT, 119,
		    XV_LABEL, "Text:Find Marked Text",
		    XV_SHOW, FALSE,
		    FRAME_SHOW_FOOTER, FALSE,
		    FRAME_SHOW_RESIZE_CORNER, FALSE,
		    FRAME_CMD_PUSHPIN_IN, FALSE,
		    NULL);
    xv_set(obj, WIN_CONSUME_EVENTS,
	   WIN_MOUSE_BUTTONS,
	   NULL, NULL);
    notify_interpose_event_func(obj,
			      (Notify_func) texti_find_marked, NOTIFY_SAFE);
    xv_set(xv_get(obj, FRAME_CMD_PANEL), WIN_SHOW, FALSE, NULL);
    return obj;
}

/*
 * Create object `c5' in the specified instance.
 * 
 */
Xv_opaque
texti_find_marked_c5_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 0,
		    XV_Y, 0,
		    XV_WIDTH, WIN_EXTEND_TO_EDGE,
		    XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		    WIN_BORDER, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `text_marked_pairc' in the specified instance.
 * 
 */
Xv_opaque
texti_find_marked_text_marked_pairc_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_CHOICE,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 16,
		    XV_Y, 16,
		    XV_WIDTH, 341,
		    XV_HEIGHT, 23,
		    PANEL_VALUE_X, 105,
		    PANEL_VALUE_Y, 16,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_CHOICE_NROWS, 1,
		    PANEL_LABEL_STRING, "Search Pair:",
		    PANEL_CHOICE_STRINGS,
		    "( )",
		    "\" \"",
		    "' '",
		    "` `",
		    "|> <|",
		    "[ ]",
		    "{ }",
		    "/* */",
		    0,
		    NULL);
    return obj;
}

/*
 * Create object `text_search_dirc' in the specified instance.
 * 
 */
Xv_opaque
texti_find_marked_text_search_dirc_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_CHOICE,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 16,
		    XV_Y, 48,
		    XV_WIDTH, 326,
		    XV_HEIGHT, 23,
		    PANEL_VALUE_X, 141,
		    PANEL_VALUE_Y, 48,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_CHOICE_NROWS, 1,
		    PANEL_LABEL_STRING, "Search Direction:",
		    PANEL_CHOICE_STRINGS,
		    "Forward",
		    "Backward",
		    "Expand",
		    0,
		    NULL);
    return obj;
}

/*
 * Create object `findpairb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_marked_findpairb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_findpairb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 28,
		    XV_Y, 88,
		    XV_WIDTH, 73,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Find Pair",
		    PANEL_EVENT_PROC, texti_findpairb,
		    NULL);
    return obj;
}

/*
 * Create object `insertpairb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_marked_insertpairb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_insertpairb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 132,
		    XV_Y, 88,
		    XV_WIDTH, 81,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Insert Pair",
		    PANEL_EVENT_PROC, texti_insertpairb,
		    NULL);
    return obj;
}

/*
 * Create object `removepairb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_marked_removepairb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_removepairb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 244,
		    XV_Y, 88,
		    XV_WIDTH, 94,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Remove Pair",
		    PANEL_EVENT_PROC, texti_removepairb,
		    NULL);
    return obj;
}

/*
 * Initialize an instance of object `find_replace'.
 */
texti_find_replace_objects *
texti_find_replace_objects_initialize(ip, owner)
    texti_find_replace_objects *ip;
    Xv_opaque       owner;
{
    if (!ip && !(ip = txt2_alloc(texti_find_replace_objects)))
	return (texti_find_replace_objects *) NULL;
    if (!ip->find_replace)
	ip->find_replace = texti_find_replace_find_replace_create(ip, owner);
    if (!ip->c6)
	ip->c6 = texti_find_replace_c6_create(ip, ip->find_replace);
    if (!ip->findb)
	ip->findb = texti_find_replace_findb_create(ip, ip->c6);
    if (!ip->findt)
	ip->findt = texti_find_replace_findt_create(ip, ip->c6);
    if (!ip->replaceb)
	ip->replaceb = texti_find_replace_replaceb_create(ip, ip->c6);
    if (!ip->replacet)
	ip->replacet = texti_find_replace_replacet_create(ip, ip->c6);
    if (!ip->find_replaceb)
	ip->find_replaceb = texti_find_replace_find_replaceb_create(ip, ip->c6);
    if (!ip->replace_findb)
	ip->replace_findb = texti_find_replace_replace_findb_create(ip, ip->c6);
    if (!ip->replace_allb)
	ip->replace_allb = texti_find_replace_replace_allb_create(ip, ip->c6);
    if (!ip->alltextb)
	ip->alltextb = texti_find_replace_alltextb_create(ip, ip->c6);
    return ip;
}

/*
 * Create object `find_replace' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_find_replace_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern Notify_value texti_find_replace();
    Xv_opaque       obj;

    obj = xv_create(owner, FRAME_CMD,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_WIDTH, 507,
		    XV_HEIGHT, 127,
		    XV_LABEL, "Text:Find and Replace",
		    XV_SHOW, FALSE,
		    FRAME_SHOW_FOOTER, FALSE,
		    FRAME_SHOW_RESIZE_CORNER, FALSE,
		    FRAME_CMD_PUSHPIN_IN, FALSE,
		    NULL);
    xv_set(obj, WIN_CONSUME_EVENTS,
	   NULL, NULL);
    notify_interpose_event_func(obj,
			     (Notify_func) texti_find_replace, NOTIFY_SAFE);
    xv_set(xv_get(obj, FRAME_CMD_PANEL), WIN_SHOW, FALSE, NULL);
    return obj;
}

/*
 * Create object `c6' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_c6_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 0,
		    XV_Y, 0,
		    XV_WIDTH, WIN_EXTEND_TO_EDGE,
		    XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		    WIN_BORDER, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `findb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_findb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_findb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 8,
		    XV_Y, 20,
		    XV_WIDTH, 59,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Find",
	       PANEL_ITEM_MENU, texti_forbackm_create((caddr_t *) ip, NULL),
		    PANEL_EVENT_PROC, texti_findb,
		    NULL);
    return obj;
}

/*
 * Create object `findt' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_findt_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 104,
		    XV_Y, 20,
		    XV_WIDTH, 376,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, ": ",
		    PANEL_VALUE_X, 120,
		    PANEL_VALUE_Y, 20,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 45,
		    PANEL_VALUE_STORED_LENGTH, 255,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `replaceb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_replaceb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_replaceb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 8,
		    XV_Y, 60,
		    XV_WIDTH, 65,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Replace",
		    PANEL_EVENT_PROC, texti_replaceb,
		    NULL);
    return obj;
}

/*
 * Create object `replacet' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_replacet_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_TEXT,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 104,
		    XV_Y, 60,
		    XV_WIDTH, 376,
		    XV_HEIGHT, 15,
		    PANEL_LABEL_STRING, ": ",
		    PANEL_VALUE_X, 120,
		    PANEL_VALUE_Y, 60,
		    PANEL_LAYOUT, PANEL_HORIZONTAL,
		    PANEL_VALUE_DISPLAY_LENGTH, 45,
		    PANEL_VALUE_STORED_LENGTH, 80,
		    PANEL_READ_ONLY, FALSE,
		    NULL);
    return obj;
}

/*
 * Create object `find_replaceb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_find_replaceb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_find_replaceb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 8,
		    XV_Y, 96,
		    XV_WIDTH, 128,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Find then Replace",
		    PANEL_EVENT_PROC, texti_find_replaceb,
		    NULL);
    return obj;
}

/*
 * Create object `replace_findb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_replace_findb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_replacer_findb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 152,
		    XV_Y, 96,
		    XV_WIDTH, 128,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Replace then Find",
		    PANEL_EVENT_PROC, texti_replacer_findb,
		    NULL);
    return obj;
}

/*
 * Create object `replace_allb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_replace_allb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_replace_allb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_BUTTON,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 288,
		    XV_Y, 96,
		    XV_WIDTH, 85,
		    XV_HEIGHT, 19,
		    PANEL_LABEL_STRING, "Replace All",
		    PANEL_EVENT_PROC, texti_replace_allb,
		    NULL);
    return obj;
}

/*
 * Create object `alltextb' in the specified instance.
 * 
 */
Xv_opaque
texti_find_replace_alltextb_create(ip, owner)
    caddr_t         ip;
    Xv_opaque       owner;
{
    extern void     texti_alltextb();
    Xv_opaque       obj;

    obj = xv_create(owner, PANEL_CYCLE,
		    PANEL_CHOICE_STRINGS, "All Text", "To End", 0,
		    XV_KEY_DATA, INSTANCE, ip,
		    XV_X, 392,
		    XV_Y, 95,
		    XV_WIDTH, 81,
		    XV_HEIGHT, 15,
		    PANEL_EVENT_PROC, texti_alltextb,
		    NULL);

    /*
     * generated by devguide obj = xv_create(owner, PANEL_ABBREV_MENU_BUTTON,
     * XV_KEY_DATA, INSTANCE, ip, XV_X, 392, XV_Y, 100, XV_WIDTH, 81,
     * XV_HEIGHT, 15, PANEL_LABEL_STRING, "All Text", PANEL_ITEM_MENU,
     * texti_alltextm_create((caddr_t *) ip, NULL), PANEL_EVENT_PROC,
     * texti_alltextb, NULL);
     */
    return obj;
}
