#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_actions.h 1.7 91/08/27";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_actions.h	-- these are the subactions that can be specified by
 * the escape and raw character sequences that come from the pty output.
 * these take up the subaction field that is in the body of the ttysw and
 * textsw objects.
 * 
 * Note that this enum type can be cast into an int value during transport from
 * the place of origin to the function that decodes it. this is the method
 * used to prevent the need to include this file in the definition of the
 * objects.
 * 
 * Jim Becker	11/10/89	Sun Microsystems, Inc.
 */

#ifndef xview_ttysw_sactions_defined
#define xview_ttysw_sactions_defined

/*
 * to determine the meaning of these codes see the file tty_action.c
 */
typedef enum {
    none,
    auto_right_margin,
    char_to_insert,
    clear_screen,
    clr_eol,
    clr_eos,
    columns,
    delete_character,
    delete_line,
    enter_bold_mode,
    enter_ca_mode,
    enter_insert_mode,
    enter_reverse_mode,
    enter_underline_mode,
    exit_attr_mode,
    exit_ca_mode,
    form_feed,
    has_meta_key,
    insert_character,
    insert_line,
    key_address,
    key_down,
    key_home,
    key_left,
    key_right,
    key_up,
    key_f1,
    key_f2,
    key_f3,
    key_f4,
    key_f5,
    key_f6,
    key_f7,
    key_f8,
    key_f9,
    lines,
    move_insert_mode,
    move_standout_mode,
    parm_dch,
    parm_delete_line,
    parm_ich,
    parm_insert_line,
    parm_up_cursor,
    reset_all,
    ring_bell,
    tab_char,
    up_half_line
} Tty_subaction;


#endif	/* xview_ttysw_sactions_defined */
