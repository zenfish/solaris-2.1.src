#ident "@(#)windowargs.c	1.4 92/05/06 SMI"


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


#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "windowargs.h"


#ifndef NHANDLERS
#define NHANDLERS	50
#endif

#ifndef NWINDOWARGS
#define NWINDOWARGS	50
#endif

#ifndef TRUE
#define TRUE		1
#define FALSE		0
#endif


struct handlers {
    char *name;
    char *fmt;
    int (*handler)();
};


int nhandlers;
struct handlers handlers[NHANDLERS];


static int
find_option(arg)
    char *arg;
{
    int i;

    i = 0;
    while (i < nhandlers) {
        if (strcmp(arg, handlers[i].name) == 0) {
            return i;
        }
        i++;
    }

    return -1;
}


static int
handle_argument(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    fprintf(stderr,
        "%s: don't understand argument '%s'.\n",
            a->progname, v[0]);
    return -1;
}


static int
handle_unknown_option(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    fprintf(stderr,
        "%s: don't understand option '%s'.\n",
            a->progname, v[0]);
    return -1;
}


static int
handle_option_arg_count(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    int i;
    int n;

    i = find_option(v[0]);
    n = strlen(handlers[i].fmt);

    fprintf(stderr,
        "%s: option '%s' needs %d arg%s.\n",
            a->progname, v[0], n, n > 1 ? "s" : "");

    return -1;
}


static int
handle_background_color(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    if (d[0].integer < 0 || d[0].integer > 255) {
        fprintf(stderr,
            "%s: option '%s' red color value '%s' must be 0-255.\n",
                a->progname, v[0], v[1]);
        return -1;
    }

    if (d[1].integer < 0 || d[1].integer > 255) {
        fprintf(stderr,
            "%s: option '%s' green color value '%s' must be 0-255.\n",
                a->progname, v[0], v[2]);
        return -1;
    }

    if (d[2].integer < 0 || d[2].integer > 255) {
        fprintf(stderr,
            "%s: option '%s' blue color value '%s' must be 0-255.\n",
                a->progname, v[0], v[3]);
        return -1;
    }

    a->background_color_present = TRUE;
    a->background_color_red = d[0].integer;
    a->background_color_green = d[1].integer;
    a->background_color_blue = d[2].integer;

    return 0;
}


static int
handle_foreground_color(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    if (d[0].integer < 0 || d[0].integer > 255) {
        fprintf(stderr,
            "%s: option '%s' red color value '%s' must be 0-255.\n",
                a->progname, v[0], v[1]);
        return -1;
    }

    if (d[1].integer < 0 || d[1].integer > 255) {
        fprintf(stderr,
            "%s: option '%s' green color value '%s' must be 0-255.\n",
                a->progname, v[0], v[2]);
        return -1;
    }

    if (d[2].integer < 0 || d[2].integer > 255) {
        fprintf(stderr,
            "%s: option '%s' blue color value '%s' must be 0-255.\n",
                a->progname, v[0], v[3]);
        return -1;
    }

    a->foreground_color_present = TRUE;
    a->foreground_color_red = d[0].integer;
    a->foreground_color_green = d[1].integer;
    a->foreground_color_blue = d[2].integer;

    return 0;
}


static int
handle_iconic(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->iconic_present = TRUE;
    a->iconic = (v[0][0] == '-');
    return 0;
}


static int
handle_label(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->label_present = TRUE;
    a->label = d[0].string;
    return 0;
}


static int
handle_display(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->display_present = TRUE;
    a->display = d[0].string;
    return 0;
}


static int
handle_font(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->font_present = TRUE;
    a->font = d[0].string;
    return 0;
}


static int
handle_scale(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    if (strcmp("small", d[0].string) != 0 && 
        strcmp("medium", d[0].string) != 0 && 
            strcmp("large", d[0].string) != 0 && 
                strcmp("extra_large", d[0].string) != 0) {
        fprintf(stderr,
            "%s: option '%s' arg must be one of: small, medium, large, or extra_large, got '%s'.\n",
                a->progname, v[0], v[1]);
        return -1;
    }

    a->scale_present = TRUE;
    a->scale = d[0].string;

    return 0;
}


static int
handle_visual(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->visual_present = TRUE;
    a->visual = d[0].string;
    return 0;
}


static int
handle_icon_label(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->icon_label_present = TRUE;
    a->icon_label = d[0].string;
    return 0;
}


static int
handle_icon_font(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->icon_font_present = TRUE;
    a->icon_font = d[0].string;
    return 0;
}


int
handle_position(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->position_present = TRUE;
    a->position_x = d[0].integer;
    a->position_y = d[1].integer;
    return 0;
}


static int
handle_size(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->size_present = TRUE;
    a->size_w = d[0].integer;
    a->size_h = d[1].integer;
    return 0;
}


static int
handle_icon_position(a, d, c, v)
    struct window_args *a;
    union window_arg_data *d;
    int c;
    char **v;
{
    a->icon_position_present = TRUE;
    a->icon_position_x = d[0].integer;
    a->icon_position_y = d[1].integer;
    return 0;
}


static int
parse_arg(prog, opt, i, data, fmt, str)
    char *prog;
    char *opt;
    int i;
    union window_arg_data *data;
    char fmt;
    char *str;
{
    char *t;

    switch (fmt) {
    case 'b':
        if (strcmp("true", str) == 0) {
            data->boolean = TRUE;
        } else if (strcmp("false", str) == 0) {
            data->boolean = FALSE;
        } else if (strcmp("yes", str) == 0) {
            data->boolean = TRUE;
        } else if (strcmp("no", str) == 0) {
            data->boolean = FALSE;
        } else {
            fprintf(stderr,
                "%s: option '%s' arg %d wanted boolean, got '%s'.\n",
                    prog, opt, i, str);
            return -1;
        }
        break;
    case 'i':
        data->integer = strtol(str, &t, 0);
        if (*t != 0) {
            fprintf(stderr,
                "%s: option '%s' arg %d wanted integer, got '%s'.\n",
                    prog, opt, i, str);
            return -1;
        }
        break;
    case 'r':
        data->real = strtod(str, &t);
        if (*t != 0) {
            fprintf(stderr,
                "%s: option '%s' arg %d wanted real, got '%s'.\n",
                    prog, opt, i, str);
            return -1;
        }
        break;
    case 's':
        data->string = str;
        break;
    default:
        assert(/* unknown format */ FALSE);
    }

    return 0;
}


void
add_option(name, fmt, handler)
    char *name;
    char *fmt;
    int (*handler)();
{
    int i;

    i = find_option(name);
    if (i < 0) {
        assert(nhandlers < NHANDLERS);
        i = nhandlers++;
    }

    assert(strlen(fmt) <= NWINDOWARGS);

    handlers[i].name = name;
    handlers[i].fmt = fmt;
    handlers[i].handler = handler;
}


void
init_parse_args()
{
    nhandlers = 0;

    add_option("ARGUMENT",         "",   handle_argument);
    add_option("UNKNOWN_OPTION",   "",   handle_unknown_option);
    add_option("OPTION_ARG_COUNT", "",   handle_option_arg_count);

    add_option("-Wb",               "iii", handle_background_color);
    add_option("-background_color", "iii", handle_background_color);

    add_option("-Wf",               "iii", handle_foreground_color);
    add_option("-foreground_color", "iii", handle_foreground_color);

    add_option("-Wi", "", handle_iconic);
    add_option("+Wi", "", handle_iconic);

    add_option("-Wl",    "s", handle_label);
    add_option("-label", "s", handle_label);
    add_option("-title", "s", handle_label);

    add_option("-Wp",       "ii", handle_position);
    add_option("-position", "ii", handle_position);

    add_option("-Wr",      "s", handle_display);
    add_option("-display", "s", handle_display);

    add_option("-Ws",   "ii", handle_size);
    add_option("-size", "ii", handle_size);

    add_option("-Wt",   "s", handle_font);
    add_option("-fn",   "s", handle_font);
    add_option("-font", "s", handle_font);

    add_option("-Wv",     "s", handle_visual);
    add_option("-visual", "s", handle_visual);

    add_option("-Wx",    "s", handle_scale);
    add_option("-scale", "s", handle_scale);

    add_option("-WL",         "s", handle_icon_label);
    add_option("-icon_label", "s", handle_icon_label);

    add_option("-WP",            "ii", handle_icon_position);
    add_option("-icon_position", "ii", handle_icon_position);

    add_option("-WT",        "s", handle_icon_font);
    add_option("-icon_font", "s", handle_icon_font);
}

int
parse_args(args, argc, argv)
    struct window_args *args;
    int *argc;
    char ***argv;
{
    int c;
    char **v;
    int h;
    char *fmt;
    int count;
    int k;
    union window_arg_data data[NWINDOWARGS];

    args->progname = (*argv)[0];

    c = *argc - 1;
    v = *argv + 1;
    while (c > 0) {
        h = -1;
        if (v[0][0] == '-' || v[0][0] == '+') {
            h = find_option(v[0]);
            if (h < 0)
                h = find_option("UNKNOWN_OPTION");
        } else {
	    *argc = c;
	    *argv = v;
	    return 0;
        }

        /* Make sure there are enough args for the handler */

        if (h >= 0 && strlen(handlers[h].fmt) >= c)
            h = find_option("OPTION_ARG_COUNT");

        assert(h >= 0);

        fmt = handlers[h].fmt;
        count = strlen(fmt);

        assert(count < c);

        /* parse the args */

        for (k = 0; k < count; k++) {
            if (parse_arg((*argv)[0], v[0], k+1, &data[k], fmt[k], v[k+1]) < 0)
                return -1;
        }

        /* call the handler */

        k = (*(handlers[h].handler))(args, data, c, v);

        if (k < 0)
            return -1;

        c -= (count + k + 1);
        v += (count + k + 1);
    }

    *argc = c;
    *argv = v;

    return 0;
}
