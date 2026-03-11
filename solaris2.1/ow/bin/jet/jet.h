/* @(#)jet.h 1.3 92/10/06
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 *
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 *
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 *
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 *
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 *
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifndef DEBUG
#define NDEBUG
#endif
#include <assert.h>

extern int master_fd;
extern FILE *master_fp;

typedef unsigned char char_type;
typedef unsigned char attribute_type;

typedef struct screen_line_struct {
    struct screen_line_struct *next, *prev;
    char_type		*line;
    attribute_type	*ats;
    short		len, rsize;
    unsigned		dirty:1;
    unsigned		trimmed:1;
    unsigned		wrapped:1;
    } SCREENLINE;

extern SCREENLINE *tail;
extern SCREENLINE **screen;
extern int scrolling_method;
extern int x_size, y_size;

/* gen_parse.c */
void init_parse(void);
void ansi_mode(void);
void vt52_mode(void);

/* main.c */
void quitter(int);

/* parse.c */
int current_lnm(void);
void init_term(int rows, int cols);
void input_handler(void);
void config_size(void);
void reshape_handler(void);
void damage_handler(void);
extern int damagestart_tag;
void set_mode_handler(void);
void finish_scrolling(void);
void init_display(void);
void clear_handler(void);

/* pty.c */
int get_ptys(void);
void load_pty(void);
int spawn_shell(char *cmd, int is_console, int is_login);
void fill_out_utmp(void);
void clear_utmp(void);
void pty_set_size(int fd, int x, int y);

/* select.c */
void init_word_syntax(void);
void selection_motion_handler(void);
void selection_stop_handler(void);
void query_text_handler(void);
void query_length_handler(void);
void cancel_selection(void);
void deselect_handler(void);
void selection_fix(void);
void init_selection(void);

/* tnt.c */
void text_size_handler(void);
void cursor_off(void);
void cursor_qoff(void);
void cursor_on(void);
void cursor_set(void);
void screen_moveto(int x, int y, const SCREENLINE *l);
void screen_movetosol(int y);
void screen_cleol(void);
void screen_show(int x, const SCREENLINE *l);
void screen_erase(int y1,int y2);
void screen_clear(void);
void screen_reset(void);
void screen_scroll(int y_1,int y_2,int n);
void screen_smooth_scroll(int y_1,int y_2,int n);
void screen_bell(void);
void screen_set_size(int x,int y);
void highlight_on(void);
void highlight_off(void);
void highlight_redraw(void);
void highlight_pin_set(void);
void highlight_end_set(void);
void highlight_scroll(int y_1,int y_2,int n);
void scroll_set(int value, int pagesize, int datasize);
void update_handler(void);
int to_char_x(double x, const SCREENLINE *l);
int to_char_y(double y);
