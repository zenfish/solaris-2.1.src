/*	@(#)args.c 1.26 92/08/27
 *
 *	Copyright (c) 1990-91 Sun Microsystems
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

/* Predefined arguments are as follows:

    -WH, -help: print help message describing arguments
    -Wr, -display: display-spec
    -Wt, -fn, -font: font name
    -Wx, -scale: (small, medium, large, extra_large or float)
    -Ws, -size: width and height in pixels (points?)
    -Wp, -position: X and Y, 0,0 being upper left corner
    -WP, -icon_position: X Y
    -Wl, -label, -title: string
    -WL, -icon_label: string
    -WT, -icon_font: font name
    -WI, -icon_image: string (filename)
    -Wi, +Wi: + means open, - means iconic
    -Wf, -foreground_color: r, g, b (0 - 255)
    -fg, -foreground: color name or hex specification
    -Wb, -background_color: r, g, b
    -bg, -background: color name or hex specification

    -lc_basiclocale,	the basic locale of this application
    -lc_monetary,	Indicates the currency symbol
    -lc_inputlang,	=> LC_CTYPE
    -lc_displaylang,	=> LC_MESSAGES
    -lc_numeric,	=> LC_NUMERIC
    -lc_collate,	=> LC_COLLATE
    -lc_timeformat,	=> LC_TIME
    -lc_misc,		Anything not defined in the above catagories that

    Some unimplemented arguments that should be implemented:
    -WG, -geometry: {WxH}{[+|-]X[+|-]Y}
    -Wdr, -disable_retained: boolean

   Each routine below returns the number of arguments it consumed from
   argv.  -1 indicates error, which means it should stop parsing the
   arguments altogether.

 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <limits.h>
#include <locale.h>
#include <wire/wire_types.h>
#include <NeWS/psmacros.h>		/* standard cdef macros */
#include "wire_private.h"
#include "args_cps.h"

#if !defined(TRUE)
# define TRUE	B_TRUE
#endif

#if !defined(FALSE)
# define FALSE	B_FALSE
#endif

#if !defined (PATH_MAX)
#   define PATH_MAX	_POSIX_PATH_MAX
#endif

#if !defined(SVR4)
    extern char	*gettext	(const char *msgtag) ;
    extern char	*dgettext	(const char *textdomain, const char *msgtag) ;
    extern char	*textdomain	(const char *domainname) ;
#endif

#define MAX_LOCALE_STRING_LENGTH 20

/* To keep track of which items were specified, use a char * and
   use the %- option in the format string to store into that
   value.  If the argument was specified, that char * will be
   filled in with the name of the argument.  This is sort of a
   boolean.  Get it?  */

struct locale_args {
    char    *basiclocale;
    char    *inputlang;
    char    *displaylang;
    char    *numeric;
    char    *collate;
    char    *timeformat;
    char    *monetary;
    char    *misc;
};

struct window_args {
    char    *progname;

    char    *scale_specified;
    double  scale;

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
static struct locale_args   locale_args;

static struct scaleinfo {
    char    *name;
    double  size;
} ScaleInfo[] = {
    "small", .8,
    "medium", 1.0,
    "large", 1.2,
    "extra_large", 1.5,
    0
};

static int
handle_scale(int argc, char *argv[], char *data)
{
    int	i;
    if ((window_args.scale = atof(argv[1]))>0.0) return(0);
    for (i = 0; ScaleInfo[i].name; i++)
	if (strcmp(ScaleInfo[i].name, argv[1]) == 0) {
	    window_args.scale = ScaleInfo[i].size;
	    return(0);
	    }
    fprintf (stderr,
	     dgettext (LIBWIRE_TEXTDOMAIN,"%s: unknown scale: %s\n"),
	     window_args.progname, argv[1]) ;
    return -1;
    }

static int
check_size(int argc, char *argv[], char *values)
{
    if (window_args.width <= 0 || window_args.height <= 0) {
	fprintf (stderr,
	 dgettext (LIBWIRE_TEXTDOMAIN,"%s: invalid window size: %d %d\n"),
		 window_args.progname,window_args.width,window_args.height) ;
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
	fprintf(stderr,
	dgettext (LIBWIRE_TEXTDOMAIN,"%s: invalid rbg color: %d %d %d\n"),
		window_args.progname,rgb[1],rgb[2],rgb[3]);
	return -1;
    }
    return 0;
}

static void *iconimage_str = 0;
static int iconimage_len = 0;

/*
 *	read icon file into string
 */

handle_iconimage(int argc, char *argv[])
{
    int fd, rc;
    caddr_t addr;

    struct stat statbuf;

    if ((fd = open(argv[1], O_RDONLY)) == -1 ||
	fstat(fd, &statbuf) == -1 ||
	(int)(addr = mmap(0,statbuf.st_size,PROT_READ,MAP_SHARED,fd,0))==-1) {
	fprintf(stderr,
		dgettext(LIBWIRE_TEXTDOMAIN,"%s: cannot open %s, %s\n"),
		window_args.progname,argv[1],strerror(errno));
	return(-1);
	}

    if (*addr == '#')		/* xbitmap format */
	rc = parse_xbitmap_icon(addr);

    else if (*addr == '/')	/* xview format */
	rc = parse_xview_icon(addr);

    else if (*addr == '!')	/* pixmap format */
	rc = parse_pixmap_icon(addr);

    else rc = -1;

    close(fd);

    if (rc<0) fprintf(stderr,
	dgettext (LIBWIRE_TEXTDOMAIN, "%s: invalid icon format\n"),
	window_args.progname);

    return(rc);
    }

/*
 *	parse xview format icon file
 */
parse_xview_icon(caddr_t addr) {
    int rc, width, height, i;
    char *bp;
    u_short data, *sp;

    bp = addr;
    rc = sscanf(bp, "%*s %*s Width=%d, Height=%d, %*s %*s %*s",
						&width, &height);
    if ((rc != 2) || (width != height)) return(-1);

    iconimage_len = width*height/8;		/*  bytes of icon data	*/
    sp = iconimage_str = malloc(iconimage_len);	/*  string buffer	*/

    for (i=0; i<2; i++, bp++) bp = (char *)strchr(bp, '\n');

    for (i=0; i<iconimage_len/2; i++, sp++, bp++)
    {
	rc = sscanf(bp, "%hi,", &data);
	*sp = data;
	bp = (char *)strchr(bp, ',');
    }

    return 0;
}

/*
 *	parse xbitmap format icon file
 */
parse_xbitmap_icon(caddr_t addr) {
    int rc, width, height, i;
    u_short data;
    char *bp, *cp;
    u_char val;

    bp = addr;
    rc = sscanf(bp, "%*s %*s %d %*s %*s %d, %*s %*s %*s %*s %*s",
						&width, &height);
    if ((rc != 2) || (width != height)) return(-1);

    for (i=0; i<3; i++, bp++) bp = (char *)strchr(bp, '\n');

    iconimage_len = width*height/8;
    cp = iconimage_str = (char *)malloc(iconimage_len);

    for (i=0, val=0; i<iconimage_len; i++, cp++, bp++, val=0)
    {
	rc = sscanf(bp, "%hi,", &data);
	data &= 0xFF;

	/* reverse the order of the data bits for xbitmap icon format */
	for (data |= 0x0100; data > 1; data >>= 1)
	    val = (val << 1) | (data & 1);
	*cp = val;
	bp = (char *)strchr(bp, ',');
    }

    return 0;
}

/*
 *	parse monochrome pixmap icon format
 */
parse_pixmap_icon(caddr_t addr) {
    int rc, width, height, i;
    u_char val, ch, *cp;
    char *bp;

    bp = addr;
    rc = sscanf(bp, "%*s %*s %d %d %*d %*d %*s %*s %*s %*s %*s",
			&width, &height);

    if ((rc != 2) || (width != height)) return(-1);

    iconimage_len = width*height/8;

    for (i=0; i<4; i++, bp++) bp = (char *)strchr(bp, '\n');

    cp = iconimage_str = malloc(iconimage_len);

    for (i=0; i<width*height; i++, val<<=1, bp++)
    {
	if (*bp == '\n'){
	    i--;
	    continue;
	}

	if (*bp == '.') val |= 1;

	if (!((i+1) % 8)) {
	    *cp = val;
	    val = 0;
	    cp++;
	}
    }
    return 0;
}

static int  handle_help(int argc, char *argv[], char *values);

static void
unknown_option(char *option)
{
    fprintf (stderr,
	     dgettext (LIBWIRE_TEXTDOMAIN,
"%s: unknown option: %s (use -help for list)\n"),
	     window_args.progname,
	     option) ;
}

static int
unknown_argument(int argc, char *argv[], char *values)
{
    fprintf (stderr,
	     dgettext (LIBWIRE_TEXTDOMAIN,
"%s: unexpected argument: %s (use -help for help)\n"),
	     window_args.progname,
	     argv[0]) ;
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

    "-WH", (char *) NULL, handle_help, NULL,
    "-help", NULL, handle_help,
	"-help\t\t\t(-WH)\tprint out this list",

    "-Wr %s", (char *) &window_args.display, NULL_PROC, NULL,
    "-display %s", (char *) &window_args.display, NULL_PROC,
	"-display host:port.dev\t(-Wr)\tdisplay to use",

    "-Wt %s", (char *) &window_args.font, NULL_PROC, NULL,
    "-fn %s", (char *) &window_args.font, NULL_PROC, NULL,
    "-font %s", (char *) &window_args.font, NULL_PROC,
	"-font name\t\t\t(-Wt)\tfont for window contents",

    "-Wx %- %s", (char *) &window_args.scale_specified, handle_scale, NULL,
    "-scale %- %s", (char *) &window_args.scale_specified, handle_scale,
	"-scale x.x|name\t\t(-Wx)\tscale window",

    "-Ws %- %d %d", (char *) &window_args.size_specified, check_size, NULL,
    "-size %- %d %d", (char *) &window_args.size_specified, check_size,
	"-size w h\t\t\t(-Ws)\tsize of window contents in pixels",

    "-Wp %- %d %d", (char *) &window_args.position_specified, NULL_PROC, NULL,
    "-position %- %d %d", (char *) &window_args.position_specified, NULL_PROC,
	"-position x y\t\t(-Wp)\tposition of upper left corner of window",

/*    "-WG", "%s", handle_geometry,
    "-geometry", "%s", handle_geometry,
 */

    "-WP %- %d %d", (char *) &window_args.icon_position_specified, NULL_PROC, NULL,
    "-icon_position %- %d %d", (char *) &window_args.icon_position_specified, NULL_PROC,
	"-icon_position x y\t\t(-WP)\tposition of upper left corner of icon",

    "-Wl %s", (char *) &window_args.label, NULL_PROC, NULL,
    "-label %s", (char *) &window_args.label, NULL_PROC, NULL,
    "-title %s", (char *) &window_args.label, NULL_PROC,
	"-label text\t\t\t(-Wl)\twindow label",

    "-WL %s", (char *) &window_args.icon_label, NULL_PROC, NULL,
    "-icon_label %s", (char *) &window_args.icon_label, NULL_PROC,
	"-icon_label label\t\t(-WL)\ticon label",

    "-WT %s", (char *) &window_args.icon_font, NULL_PROC, NULL,
    "-icon_font %s", (char *) &window_args.icon_font, NULL_PROC,
	"-icon_font name\t\t(-WT)\tfont for icon label",

    "-WI %s", (char *) &window_args.icon_image, handle_iconimage, NULL,
    "-icon_image %s", (char *) &window_args.icon_image, handle_iconimage,
	"-icon_image filename\t(-WI)\ticon bitmap",

    "-Wi %-", (char *) &window_args.iconic_specified, NULL_PROC, NULL,
    "-iconic %-", (char *) &window_args.iconic_specified, NULL_PROC,
	"-iconic\t\t\t(-Wi)\tapplication comes up iconic",

    "+iconic %-", (char *) &window_args.iconic_specified, NULL_PROC, NULL,
    "+Wi %-", (char *) &window_args.iconic_specified, NULL_PROC,
	"+iconic\t\t\t(+Wi)\tapplication comes up open",

    "-Wf %- %d %d %d", (char *) &window_args.fg_specified, check_color, NULL,
    "-foreground_color %- %d %d %d", (char *) &window_args.fg_specified, check_color,
	"-foreground_color r g b\t(-Wf)\tforeground color of window",

    "-Wb %- %d %d %d", (char *) &window_args.bg_specified, check_color, NULL,
    "-background_color %- %d %d %d", (char *) &window_args.bg_specified, check_color,
	"-background_color r g b\t(-Wb)\tbackground color of window",

    "-fg %s", (char *) &window_args.fg_color, NULL_PROC, NULL,
    "-foreground %s", (char *) &window_args.fg_color, NULL_PROC,
	"-foreground #rrggbb|name\t(-fg)\tforeground color of window",

    "-bg %s", (char *) &window_args.bg_color, NULL_PROC, NULL,
    "-background %s", (char *) &window_args.bg_color, NULL_PROC,
	"-background #rrggbb|name\t(-bg)\tbackground color of window",

    "-lc_basiclocale %s", (char *) &locale_args.basiclocale, NULL_PROC,
	"-lc_basiclocale locale_name\t\tthe basic locale (e.g. \"fr\")",

    "-lc_numeric %s", (char *) &locale_args.numeric, NULL_PROC,
	"-lc_numeric locale_name\t\tlocale for numeric format",

    "-lc_displaylang %s", (char *) &locale_args.displaylang, NULL_PROC,
	"-lc_displaylang locale_name\t\tlocale for message translation",

    "-lc_inputlang %s", (char *) &locale_args.inputlang, NULL_PROC,
	"-lc_inputlang locale_name\t\tlocale for text input",

    "-lc_collate %s", (char *) &locale_args.collate, NULL_PROC,
	"-lc_collate locale_name\t\tlocale for string collation sequence",

    "-lc_timeformat %s", (char *) &locale_args.timeformat, NULL_PROC,
	"-lc_timeformat locale_name\t\tlocale for time format",

    "-lc_monetary %s", (char *) &locale_args.monetary, NULL_PROC,
	"-lc_monetary locale_name\t\tlocale for monetary format",

    "-lc_misc %s", (char *) &locale_args.misc, NULL_PROC,
	"-lc_misc locale_name\t\tlocale for additional information",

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
	ws->help = help;
    }
    ws->fmt = fmt;
    ws->values = (char *) values;
    ws->proc = proc;
    if (help) ws->help = help;
}

static int
handle_help(int argc, char *argv[], char *values)
{
    window_arg_spec *ws;
    fprintf(stderr,
	    dgettext(LIBWIRE_TEXTDOMAIN,"Generic window arguments:   (short form)\n"));
    for (ws = builtin_window_args+1; ws->fmt != 0; ws++)
	if (ws->help) fprintf(stderr, "    %s\n", ws->help);
    ws = builtin_window_args;
    if (nhandlers > 0 || ws->help) {
	int n;
	fprintf (stderr,
		 dgettext (LIBWIRE_TEXTDOMAIN,"%s arguments:\n"),
		 window_args.progname) ;
	for (ws = handlers, n = nhandlers; --n >= 0; ws++)
	    if (ws->help != 0) fprintf(stderr, "    %s\n", ws->help);
	ws = builtin_window_args;
	if (ws->help) fprintf(stderr, "    %s\n", ws->help);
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
    switch  (i)  {
#if 0
    case 0:	return (dgettext (LIBWIRE_TEXTDOMAIN, "zeroth")) ;	break;
#endif
    case 1:	return (dgettext (LIBWIRE_TEXTDOMAIN, "first")) ;	break;
    case 2:	return (dgettext (LIBWIRE_TEXTDOMAIN, "second")) ;	break;
    case 3:	return (dgettext (LIBWIRE_TEXTDOMAIN, "third")) ;	break;
#if 0
    case 4:	return (dgettext (LIBWIRE_TEXTDOMAIN, "fourth")) ;	break;
    case 5:	return (dgettext (LIBWIRE_TEXTDOMAIN, "fifth")) ;	break;
    case 6:	return (dgettext (LIBWIRE_TEXTDOMAIN, "sixth")) ;	break;
    case 7:	return (dgettext (LIBWIRE_TEXTDOMAIN, "seventh")) ;	break;
    case 8:	return (dgettext (LIBWIRE_TEXTDOMAIN, "eighth")) ;	break;
    case 9:	return (dgettext (LIBWIRE_TEXTDOMAIN, "ninth")) ;	break;
    case 10:	return (dgettext (LIBWIRE_TEXTDOMAIN, "tenth")) ;	break;
#endif
    default:	{
	static char	others[16];
	sprintf (others, "%d", i) ;
	return (others) ;
	}
    }	/* switch */
}   /* number_to_name() */


/* Parse a single option, and return the number of arguments
   consumed from argv.  argv[0] is the option name itself. */

static int
parse_arg(window_arg_spec *spec, int argc, char *argv[])
{
    int	    i, c, ac;
    char    **av, *fmt, *values, dummy_values[1024];
    char *failword = 0;

    av = argv;
    ac = argc;
    i = 1;	    /* the option was consumed */
    fmt = spec->fmt + strlen(argv[0]);
    if ((values = spec->values) == 0)
	values = dummy_values;

    while (c = *fmt++) {

	if (c != '%') continue;
	c = *fmt++;

	switch (c) {
	case 'd':
	case 'o':
	case 'f':
	case 'x':
	    {
		char	format[3];
		sprintf(format, "%%%c", c);
		if (i >= ac || sscanf(argv[i], format, (int *) values) != 1)
		    failword = dgettext(LIBWIRE_TEXTDOMAIN, "number");
		values += sizeof (int);
		break;
	    }

	case 's':
	    if (i >= ac) failword = dgettext(LIBWIRE_TEXTDOMAIN, "string");
	    *(char **) values = argv[i];
	    values += sizeof (char *);
	    break;

	case '-':
	    *(char **) values = argv[0];
	    values += sizeof (char *);
	    continue;

	case 'b':
	    if (i >= ac || !parse_bool(argv[i], (boolean *) values))
		failword = dgettext(LIBWIRE_TEXTDOMAIN, "boolean");
	    values += sizeof (boolean);
	    break;

	default:
	    fprintf (stderr,"bad wire_AddOption (\"%s\")\n",spec->fmt);
	    return(-1);
	    break;
	}
	if (failword) {
	    fprintf (stderr,
		     dgettext (LIBWIRE_TEXTDOMAIN,
		"%s: syntax error: %s expects a %s as its %s argument\n"),
		     window_args.progname,argv[0],failword,number_to_name(i));
	    return -1;
	}
	i++;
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

void wire_SetLocale(void);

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
    if (window_args.icon_image != 0)
	ps_iconimage(window_args.icon_image, iconimage_str, iconimage_len);
    if (window_args.font != 0)
	ps_font("/Font", window_args.font);
    if (window_args.icon_font != 0)
	ps_font("/IconFont", window_args.icon_font);

    if (locale_args.basiclocale != 0)
      ps_setlocale("basiclocale",locale_args.basiclocale);
    if (locale_args.inputlang != 0)
      ps_setlocale("LC_CTYPE",locale_args.inputlang);
    if (locale_args.displaylang != 0)
      ps_setlocale("LC_MESSAGES",locale_args.displaylang);
    if (locale_args.numeric != 0)
      ps_setlocale("LC_NUMERIC",locale_args.numeric);
    if (locale_args.collate != 0)
      ps_setlocale("LC_COLLATE",locale_args.collate);
    if (locale_args.timeformat != 0)
      ps_setlocale("LC_TIME",locale_args.timeformat);
    if (locale_args.monetary != 0)
      ps_setlocale("LC_MONETARY",locale_args.monetary);
    if (locale_args.misc != 0)
      ps_setlocale("Misc",locale_args.misc);

    wire_GetLocale();
}

void wire_GetLocale() {
    char lc_messages [MAX_LOCALE_STRING_LENGTH],
	 lc_ctype [MAX_LOCALE_STRING_LENGTH],
	 lc_numeric [MAX_LOCALE_STRING_LENGTH],
	 lc_time [MAX_LOCALE_STRING_LENGTH],
	 lc_monetary [MAX_LOCALE_STRING_LENGTH],
	 lc_collate [MAX_LOCALE_STRING_LENGTH];
    /*
     * Reminder: make sure that this is proper:
     * We can use -1 here because it is not a callback, and
     * callbacks cannot use negative tag numbers.
     */
    ps_getlocale(  -1,
			lc_collate,
			lc_ctype,
			lc_messages,
			lc_monetary,
			lc_numeric,
			lc_time);

    setlocale(LC_CTYPE,lc_ctype);
    setlocale(LC_MESSAGES,lc_messages);
    setlocale(LC_NUMERIC,lc_numeric);
    setlocale(LC_TIME,lc_time);
    setlocale(LC_MONETARY,lc_monetary);
    setlocale(LC_COLLATE,lc_collate);
}

char *
wire_Display()
{
    return window_args.display;
}
