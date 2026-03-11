/*
 *	@(#)args.c 1.16 91/10/15 Copyright 1990-91 Sun Microsystems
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

/* Possibly arguments are as follows:

    -Wx, -scale: (small, medium, large, extra_large)
    -Wt, -fn, -font: font name
    -Ws, -size: width and height in pixels (points?)
    -Wp, -position: X and Y, 0,0 being upper left corner
    -WG, -geometry: {WxH}{[+|-]X[+|-]Y}
    -WP, -icon_position: X Y
    -Wl, -label, -title: string
    -Wi, +Wi: + means open, - means iconic
    -Wf, -foreground_color: r, g, b (0 - 255)
    -Wb, -background_color: r, g, b
    -fg, -foreground: color name
    -bg, -background: color name or hex specification
    -WI, -icon_image: string (filename)
    -WL, -icon_label: string
    -WT, -icon_font: font name
    -WH, -help: print help message describing arguments
    -Wr, -display: display-spec
    -Wdr, -disable_retained: boolean

   Each routine below returns the number of arguments it consumed from
   argv.  -1 indicates error, which means it should stop parsing the
   arguments altogether.

 */

#include <stdio.h>
#include <sys/types.h>
#include <wire/wire_types.h>
#include <NeWS/psmacros.h>		/* standard cdef macros */
#include "args_cps.h"

#if !defined(TRUE)
# define TRUE	B_TRUE
#endif

#if !defined(FALSE)
# define FALSE	B_FALSE
#endif


/* To keep track of which items were specified, use a char * and
   use the %- option in the format string to store into that
   value.  If the argument was specified, that char * will be
   filled in with the name of the argument.  This is sort of a
   boolean.  Get it?  */

struct window_args {
    char    *progname;

    char    *scale_specified;
    int	    scale;

    char    *font;

    char    *size_specified;
    int	    width, height;

    char    *position_specified;
    int	    x, y;

    char    *icon_position_specified;
    int	    icon_x, icon_y;

    char    *label;

    char    *iconic_specified;

    char    *fg_specified;
    int	    fg_red, fg_green, fg_blue;

    char    *bg_specified;
    int	    bg_red, bg_green, bg_blue;

    char    *fg_color;
    char    *bg_color;
    char    *icon_image;
    char    *icon_label;
    char    *icon_font;
    char    *display;

    char    *disable_retained_specified;
    boolean disable_retained;
};

static struct window_args   window_args;

static struct scaleinfo {
    char    *name;
    int	    size;
} ScaleInfo[] = {
    "small", 10,
    "medium", 12,
    "large", 14,
    "extra_large", 19,
    0
};

static int
handle_scale(int argc, char *argv[], char *data)
{
    int	i;

    for (i = 0; ScaleInfo[i].name != 0; i += 1)
	if (strcmp(ScaleInfo[i].name, argv[1]) == 0)
	    break;
    if (ScaleInfo[i].name != 0) {
	window_args.scale = ScaleInfo[i].size;
	return 0;
    }
    fprintf(stderr, "%s: unknown scale: %s - must be one of small, medium,\nlarge or extra_large\n",
	    window_args.progname, argv[1]);
    return -1;
}

static int
check_size(int argc, char *argv[], char *values)
{
    if (window_args.width <= 0 || window_args.height <= 0) {
	fprintf(stderr, "%s: invalid size - must be positive width and height\n",
		window_args.progname);
	return -1;
    }
    return 0;
}

static int
check_color(int argc, char *argv[], char *values)
{
    int	*rgb = (int *) values;

    if (rgb[1] > 255 || rgb[2] > 255 || rgb[3] > 255 ||
	rgb[1] < 0 || rgb[2] < 0 || rgb[3] < 0) {
	fprintf(stderr, "%s: invalid rbg color - values must be between 0 and 255\n",
		window_args.progname);
	return -1;
    }
    return 0;
}

static int  handle_help(int argc, char *argv[], char *values);

static void
wrong_argument_count(char *option)
{
    fprintf(stderr, "%s: not enough arguments for option: %s\n",
	    window_args.progname, option);
}

static void
unknown_option(char *option)
{
    fprintf(stderr, "%s: unknown option: %s\n", window_args.progname,
	    option);
}

static int
unknown_argument(int argc, char *argv[], char *values)
{
    fprintf(stderr, "%s: unexpected argument: %s\n", window_args.progname,
	   argv[0]);
    return -1;
}

typedef struct {
    char	    *fmt;
    char	    *values;
    wire_ArgHandler proc;
    char	    *help;
} window_arg_spec;

#define NULL_PROC   ((int (*)()) 0)

static window_arg_spec builtin_window_args[] = {
    "ARGUMENT", NULL, unknown_argument, NULL,
    "-Wx %- %s", (char *) &window_args.scale_specified, handle_scale, NULL,
    "-scale %- %s", (char *) &window_args.scale_specified, handle_scale,
	"-scale size - specify font size as small, medium, large, or extra_large",

    "-Wt %s", (char *) &window_args.font, NULL_PROC, NULL,
    "-fn %s", (char *) &window_args.font, NULL_PROC, NULL,
    "-font %s", (char *) &window_args.font, NULL_PROC,
	"-font name - specify font name for window text",

    "-Ws %- %d %d", (char *) &window_args.size_specified, check_size, NULL,
    "-size %- %d %d", (char *) &window_args.size_specified, check_size,
	"-size w h - specify size of window contents",
    "-Wp %- %d %d", (char *) &window_args.position_specified, NULL_PROC, NULL,
    "-position %- %d %d", (char *) &window_args.position_specified, NULL_PROC,
	"-position x y - specify position of upper left corner of window",

/*    "-WG", "%s", handle_geometry,
    "-geometry", "%s", handle_geometry,
 */

    "-WP %- %d %d", (char *) &window_args.icon_position_specified, NULL_PROC, NULL,
    "-icon_position %- %d %d", (char *) &window_args.icon_position_specified, NULL_PROC,
	"-icon_position x y - specify position of upper left corner of icon",

    "-Wl %s", (char *) &window_args.label, NULL_PROC, NULL,
    "-label %s", (char *) &window_args.label, NULL_PROC, NULL,
    "-title %s", (char *) &window_args.label, NULL_PROC,
	"-label label - specify label of window",

    "-Wi %-", (char *) &window_args.iconic_specified, NULL_PROC,
	"-Wi - application comes up iconic",
    "+Wi %-", (char *) &window_args.iconic_specified, NULL_PROC,
	"+Wi - application comes up open",

    "-Wf %- %d %d %d", (char *) &window_args.fg_specified, check_color, NULL,
    "-foreground_color %- %d %d %d", (char *) &window_args.fg_specified, check_color,
	"-foreground_color r g b - specify foreground color of window and icon",

    "-Wb %- %d %d %d", (char *) &window_args.bg_specified, check_color, NULL,
    "-background_color %- %d %d %d", (char *) &window_args.bg_specified, check_color,
	"-background_color r g b - specify background color of window and icon",

    "-fg %s", (char *) &window_args.fg_color, NULL_PROC, NULL,
    "-foreground %s", (char *) &window_args.fg_color, NULL_PROC,
	"-foreground #rrggbb|<color_name> - specify foreground color of window and icon",
    "-bg %s", (char *) &window_args.bg_color, NULL_PROC, NULL,
    "-background %s", (char *) &window_args.bg_color, NULL_PROC,
	"-background #rrggbb|<color_name> - specify background color of window and icon",

    "-WI %s", (char *) &window_args.icon_image, NULL_PROC, NULL,
    "-icon_image %s", (char *) &window_args.icon_image, NULL_PROC, NULL,

    "-WL %s", (char *) &window_args.icon_label, NULL_PROC, NULL,
    "-icon_label %s", (char *) &window_args.icon_label, NULL_PROC,
	"-icon_label label - specify label of icon",

    "-WT %s", (char *) &window_args.icon_font, NULL_PROC, NULL,
    "-icon_font %s", (char *) &window_args.icon_font, NULL_PROC,
	"-icon_font name - specify font name for icon text",

    "-WH", (char *) NULL, handle_help, NULL,
    "-help", NULL, handle_help,
	"-help - print out this list",

    "-Wr %s", (char *) &window_args.display, NULL_PROC, NULL,
    "-display %s", (char *) &window_args.display, NULL_PROC,
	"-display device - specify display device (as host:port.dev)",

    0
};

static int  nhandlers = 0;
static int  handler_size = 0;
static window_arg_spec	*handlers = 0;

window_arg_spec *
lookup_option(char *name)
{
    window_arg_spec *ws;
    int		    n, len;

    len = strlen(name);
    /* look in the user defined handlers first */
    for (ws = handlers, n = nhandlers; --n >= 0; ws++)
	if (strncmp(ws->fmt, name, len) == 0 &&
	    (ws->fmt[len] == ' ' || ws->fmt[len] == '\0'))
	    return ws;

    /* then check the builtin handlers */
    for (ws = builtin_window_args; ws->fmt != 0; ws++)
	if (strncmp(ws->fmt, name, len) == 0 &&
	    (ws->fmt[len] == ' ' || ws->fmt[len] == '\0'))
	    return ws;
    return 0;
}

void
wire_AddOption(char *fmt, caddr_t values, wire_ArgHandler proc, char *help)
{
    window_arg_spec *ws;

    if ((ws = lookup_option(fmt)) == 0) {
	if (nhandlers == handler_size) {
	    handler_size += 5;
	    if (handlers == 0)
		handlers = (window_arg_spec *)
		    malloc(sizeof (window_arg_spec) * handler_size);
	    else
		handlers = (window_arg_spec *)
		    realloc(handlers, sizeof (window_arg_spec) * handler_size);
	}
	ws = &handlers[nhandlers++];
    }
    ws->fmt = fmt;
    ws->values = (char *) values;
    ws->proc = proc;
    ws->help = help;
}

static int
handle_help(int argc, char *argv[], char *values)
{
    window_arg_spec *ws;

    fprintf(stderr, "Generic window arguments:\n");
    for (ws = builtin_window_args; ws->fmt != 0; ws++)
	if (ws->help != 0)
	    fprintf(stderr, "    %s\n", ws->help);

    if (nhandlers > 0) {
	int n;

	fprintf(stderr, "\"%s\" arguments:\n", window_args.progname);
	for (ws = handlers, n = nhandlers; --n >= 0; ws++)
	    if (ws->help != 0)
		fprintf(stderr, "    %s\n", ws->help);
    }
    return -1;
}


boolean
parse_bool(char *string, boolean *value)
{
    static char	*trues[] = {"yes", "true", "t", "1", 0};
    static char *falses[] = {"no", "false", "nil", "0", 0};
    int		i, c;
    char	lowerstring[256];

    /* first lower case the string */
    for (i = 0; (c = *string++) != 0;)
	lowerstring[i++] = isupper(c) ? tolower(c) : c;

    /* then look in trues ... */
    for (i = 0; trues[i] != 0; i++)
	if (strcmp(trues[i], lowerstring) == 0) {
	    *value = TRUE;
	    return TRUE;
	}

    /* if not true, check false */
    for (i = 0; falses[i] != 0; i++)
	if (strcmp(falses[i], lowerstring) == 0) {
	    *value = FALSE;
	    return TRUE;
	}

    /* not a boolean */
    return FALSE;
}

static char *
number_to_name(int i)
{
    static char	*numbers[] = {
	"zeroth", "first", "second", "third", "fourth", "fifth",
	"sixth", "seventh", "eighth", "nineth", "tenth"
    };
    static char	others[16];

    if (i < 0 || i > 10) {
	sprintf(others, "%d", i);
	return others;
    }
    return numbers[i];
}
			    

/* Parse a single option, and return the number of arguments
   consumed from argv.  argv[0] is the option name itself. */

static int
parse_arg(window_arg_spec *spec, int argc, char *argv[])
{
    int	    i, c, ac;
    char    **av, *fmt, *values, dummy_values[1024];

    av = argv;
    ac = argc;
    i = 1;	    /* the option was consumed */
    fmt = spec->fmt + strlen(argv[0]);
    if ((values = spec->values) == 0)
	values = dummy_values;

    while (c = *fmt++) {
	boolean	success;

        if (c != '%')
            continue;
        c = *fmt++;

	/* Make sure we have arguments left.  But %- is special
	   because it doesn't consume an argument. */
        if (i == ac && c != '-') {
	    wrong_argument_count(argv[0]);
	    return -1;
	}
        switch (c) {
        case 'd':
	case 'o':
	case 'f':
	case 'x':
	    {
		char	format[3];

		sprintf(format, "%%%c", c);
		success = (sscanf(argv[i], format, (int *) values) == 1);
		values += sizeof (int);
		break;
	    }

        case 's':
            success = TRUE;
            *(char **) values = argv[i];
	    values += sizeof (char *);
            break;

	case '-':
	    success = TRUE;
	    *(char **) values = argv[0];
	    values += sizeof (char *);
	    continue;

        case 'b':
            success = parse_bool(argv[i], (boolean *) values);
	    values += sizeof (boolean);
            break;

        default:
	    success = FALSE;
            fprintf(stderr, "%s: unknown %% switch - `%%%c` for arg %s\n",
		    window_args.progname, c, argv[0]);
            break;
	}
	if (!success) {
	    fprintf(stderr, "%s: syntax error: %s expects a %s as its %s argument\n",
		    window_args.progname, argv[0],
		    (strchr("odcf", c) != 0) ? "number" :
		    (c == 'b') ? "boolean" : "string",
		    number_to_name(i));
	    return -1;
	}
	i += 1;
    }
    if (spec->proc != NULL_PROC) {
	int additional_args = spec->proc(argc, argv, spec->values);

	if (additional_args == -1)
	    return -1;
	i += additional_args;
    }
    return i;
}

/* Parse the arguments in argv/argc.  Parse according to the format
   string associated with the option name.  Once the option has
   been parsed, along with all the specified arguments, call a
   procedure to examine some more arguments if it is also
   specified.

   When an unknown option is called, an error message is printed.
   If there are not enough arguments, an error message is
   printed.  If an argument with no '-' or '+' in front occurs,
   the ARGUMENT handler is called.  The default one prints a
   warning message. */

boolean
wire_ParseArguments(int argc, char *argv[])
{
    window_arg_spec *handler;

    memset((char *) &window_args, 0, sizeof (window_args));
    window_args.progname = argv[0];
    argv += 1;
    argc -= 1;
    while (argc > 0) {
	int n;

	if (argv[0][0] == '-' || argv[0][0] == '+') {
	    handler = lookup_option(argv[0]);
	    if (handler == 0) {
		unknown_option(argv[0]);
		return FALSE;
	    }
	    n = parse_arg(handler, argc, argv);
	} else {
	    handler = lookup_option("ARGUMENT");
	    n = handler->proc(argc, argv, handler->values);
	}
	if (n == -1)
	    return FALSE;
	argc -= n;
	argv += n;
    }
    return TRUE;
}

void
wire_ExecuteArguments()
{
    ps_arglib_start();
    ps_arg0(window_args.progname);
    if (window_args.scale_specified)
	ps_scale(window_args.scale);
    if (window_args.size_specified)
	ps_size(window_args.width, window_args.height);
    if (window_args.position_specified)
	ps_position(window_args.x, window_args.y);
    if (window_args.icon_position_specified)
	ps_iconposition(window_args.icon_x, window_args.icon_y);
    if (window_args.label != 0)
	ps_label(window_args.label);
    if (window_args.iconic_specified)
	ps_iconic(window_args.iconic_specified[0] == '-' ? "true" : "false");
    if (window_args.fg_specified)
	ps_fgc(window_args.fg_red / 255.0, window_args.fg_green / 255.0,
	       window_args.fg_blue / 255.0);
    if (window_args.bg_specified)
	ps_bgc(window_args.bg_red / 255.0, window_args.bg_green / 255.0,
	       window_args.bg_blue / 255.0);
    if (window_args.fg_color != 0)
	ps_fg(window_args.fg_color);
    if (window_args.bg_color != 0)
	ps_bg(window_args.bg_color);
    if (window_args.icon_label != 0)
	ps_iconlabel(window_args.icon_label);
    if (window_args.font != 0)
	ps_font("/Font", window_args.font);
    if (window_args.icon_font != 0)
	ps_font("/IconFont", window_args.icon_font);
    ps_arglib_finish();
}

char *
wire_Display()
{
    return window_args.display;
}
