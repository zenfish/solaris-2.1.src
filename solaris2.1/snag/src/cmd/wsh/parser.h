/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _PARSER_H
#define _PARSER_H

#pragma	ident	"@(#)parser.h	1.12	92/04/30 SMI"


#include <stdio.h>
#include <string.h>
#include <X11/Xlib.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/scrollbar.h>
#include <xview/font.h>
#include <xview/notice.h>
#include <xview/xv_xrect.h>
#include <xview/rect.h>

#ifdef BROWSER_ENABLED
#include <br.h>
#endif

typedef Attr_attribute	Attr;

typedef enum arg_type	Arg_type;
enum arg_type {
	ID,		/* unique id string, not tied to toolkit */
	OWNER,		/* id string of owner (parent), not tied to toolkit */
	TYPE,		/* string type of object, not tied to toolkit */
	VINT,		/* integer */
	VINTPAIR,	/* 2 integers, such as XY pair */
	VSTRING,	/* character string */
	VNSTRING,	/* n'th character string */
	VSTRINGINT,	/* string followed by int */
	VSTRINGS,	/* list of strings */
	VINTS,		/* list of ints */
	VKEYSTRING,	/* VSTRING, but preceded by XV_KEY_DATA */
	VIMPLIED,	/* no value required, option type implies value */
	VNIMPLIED,	/* option type implies values for n'th element */
	VATTACH,	/* refers to an existing object with no parent */
	VCALLBACK, 	/* notify proc */
	VPIN_WINDOW,	/* pin window for menus */
	VCUSTOM,
	VIMAGE_LOAD,	/* for loading iconedit-created icons */
	VNTH_MENUITEM,	/* n'th menu item */
	VDISPLAY,	/* name of X display server */
	VFORE_COLOR,	/* foreground color */
	VBACK_COLOR,	/* background color */
#ifdef BROWSER_ENABLED
	VITEM_GLYPHS,
	VITEM_STRINGS,
#endif
	VSUBSTRING,	/* substring, specified via index and length */
	VINTERPOSER,	/* interpose event handler for frames */
};

#define	VINTSTRING	VNSTRING
#define DOUBLE(x)	(Attr)x, (Attr)x

#define NOOP		(Attr)NULL
#define END_OPTIONS	{NOOP, 0, 		DOUBLE(NOOP), NOOP}
#define GENERIC_ID	{"id", ID,		DOUBLE(NOOP), NOOP}
#define GENERIC_OWNER	{"owner", OWNER, 	DOUBLE(NOOP), NOOP}
#define FCOLOR		{"fg", VFORE_COLOR,	DOUBLE(NOOP), NOOP}
#define BCOLOR		{"bg", VBACK_COLOR,	DOUBLE(NOOP), NOOP}
#define GENERIC_HELP	{"help", VKEYSTRING, DOUBLE(XV_HELP), NOOP}
#define GENERIC_TYPE	{"type", TYPE,		DOUBLE(NOOP), NOOP}

#define GENERIC_VISIBILITY \
	{"visible",	VIMPLIED, \
		DOUBLE((Attr)XV_SHOW), \
		(Attr)1}, \
	{"invisible",	VIMPLIED, \
		DOUBLE((Attr)XV_SHOW), \
		(Attr)0}, \
	{"!visible",	VIMPLIED, \
		DOUBLE((Attr)XV_SHOW), \
		(Attr)0}, \
	{"!invisible",	VIMPLIED, \
		DOUBLE((Attr)XV_SHOW), \
		(Attr)1}

#define GENERIC_PANEL_ITEM_ACTIVITY \
	{"inactive",    VIMPLIED, \
		DOUBLE(PANEL_INACTIVE), \
		(Attr)1}, \
	{"!inactive",   VIMPLIED, \
		DOUBLE(PANEL_INACTIVE), \
		(Attr)0}, \
	{"active",      VIMPLIED, \
		DOUBLE(PANEL_INACTIVE), \
		(Attr)0}, \
	{"!active",     VIMPLIED, \
		DOUBLE(PANEL_INACTIVE), \
		(Attr)1}

#define GENERIC_FRAME_BUSY \
	{"busy",        VIMPLIED, \
		DOUBLE(FRAME_BUSY), \
		(Attr)1}, \
	{"not_busy",    VIMPLIED, \
		DOUBLE(FRAME_BUSY), \
		(Attr)0}, \
	{"!busy",       VIMPLIED, \
		DOUBLE(FRAME_BUSY), \
		(Attr)0}

#define GENERIC_FRAME_FOOTER \
	{"footer",      VIMPLIED, \
		DOUBLE(FRAME_SHOW_FOOTER), \
		(Attr)1}, \
	{"footer_on",   VIMPLIED, \
		DOUBLE(FRAME_SHOW_FOOTER), \
		(Attr)1}, \
	{"footer_off",  VIMPLIED, \
		DOUBLE(FRAME_SHOW_FOOTER), \
		(Attr)0}, \
	{"!footer",     VIMPLIED, \
		DOUBLE(FRAME_SHOW_FOOTER), \
		(Attr)0}, \
	{"leftfooter",  VSTRING, \
		DOUBLE(FRAME_LEFT_FOOTER), \
		NOOP}, \
	{"rightfooter", VSTRING, \
		DOUBLE(FRAME_RIGHT_FOOTER), \
		NOOP}


typedef struct option	Option;
struct option {
	char		*option;
	Arg_type	type;
	Attr		set_attr;
	Attr		get_attr;
	Attr		value;
};

typedef struct widget	Widget;
struct widget {
	char		*type;
	Xv_pkg		*xv_class;
	Attr		client_data;
	Option 		*options;
	Attr		*required;
	Attr		*events;
};


typedef struct tool_objects	Tool_object;
struct tool_objects {
	char		*id;
	Widget		*widget;
	Xv_opaque 	handle;
	Xv_Window	xv_window;
	char		*notify;
	Tool_object	*owner;
	Tool_object	*next_obj;
	Tool_object	*prev_obj;
	Tool_object	*first_child;
	Tool_object	*last_child;
	Tool_object	*next_sibling;
	Tool_object	*prev_sibling;
};

#endif	/* _PARSER_H */
