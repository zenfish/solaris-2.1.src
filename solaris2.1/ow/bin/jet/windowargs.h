#ident "@(#)windowargs.h	1.2 92/05/06 SMI"


/*
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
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
  

union window_arg_data {
    int boolean;
    int integer;
    double real;
    char *string;
};

struct window_args {
    char *progname;
    int display_present;
    char *display;
    int position_present;
    int position_x, position_y;
    int size_present;
    int size_w, size_h;
    int icon_position_present;
    int icon_position_x, icon_position_y;
    int iconic_present;
    int iconic;
    int background_color_present;
    int background_color_red, background_color_green, background_color_blue;
    int foreground_color_present;
    int foreground_color_red, foreground_color_green, foreground_color_blue;
    int label_present;
    char *label;
    int font_present;
    char *font;
    int icon_label_present;
    char *icon_label;
    int icon_font_present;
    char *icon_font;
    int scale_present;
    char *scale;
    int visual_present;
    char *visual;
};

extern void init_parse_args(/* */);
extern void add_option(/* char *name, char *fmt, int (*handler)() */);
extern int parse_args(/* struct window_args *args, int argc, char **argv */);
