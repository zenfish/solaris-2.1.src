#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_rc.c 1.8 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_rc.c	-- routines to load .ttyswrc file
 * 
 * This is used to read and parse the file `.ttyswrc', which lives in the user's
 * home directory. A sample file is as follows:
 * 
 * set pagemode mapi	F1	echo "got hit with key F1 by ttyswrc"\n mapi
 * F2	echo "got hit with key F2"\n mapi	F3	echo "got hit with
 * key F3"\n mapi	F4	echo "got hit with key F4"\n mapi	F5
 * echo "got hit with key F5"\n
 * 
 */

#include <xview_private/txt2_impl.h>
#include <xview_private/tty2_actions.h>
#include <xview/defaults.h>

static void	    tty_doset();
static void	    tty_mapkey();
static int	    tty_strtokey();


/*
 * much of this was stolen from the file tty_mapkey.c, not exactly quality
 * coding, but the same functionality because it's the same parsing and
 * lookup code. This looks for a .ttyswrc file, first in the user's home
 * directory, second in $OPENWINHOME/lib.  It also looks to see if an
 * alternate .ttyswrc exists. If no .ttyswrc exists, we still return success
 * because the ttysw will still work without it.
 */

Pkg_private int
tty2_load_rc_file(ttysw)
    Ttysw          *ttysw;
{
    char           *p;
    extern char    *xv_getlogindir();
    char            rc[1025];
    FILE           *fp;
    char            line[1025], *av[4];
    int             i, lineno = 0;

    if ((p = xv_getlogindir()) == (char *) NULL)
	return TTY_FAILURE;

    (void) strcpy(rc, p);
    (void) strcat(rc, "/.ttyswrc");
    if ((fp = fopen(rc, "r")) == (FILE *) NULL) {
	if ((int) defaults_get_boolean("term.useAlternateTtyswrc",
				       "Term.UseAlternateTtyswrc", TRUE)) {
	    char           *altrc;

	    XV_BZERO(rc, 1024);
	    if ((p = (char *) getenv("OPENWINHOME")) != (char *) NULL) {
		(void) strcpy(rc, p);
		(void) strcat(rc, "/lib/.ttyswrc");
	    } else
		(void) strcpy(rc, "/lib/.ttyswrc");
	    altrc = (char *) defaults_get_string(
						 "term.alternateTtyswrc",
						 "Term.AlternateTtyswrc",
						 rc);
	    if ((fp = fopen(altrc, "r")) == (FILE *) NULL)
		return TTY_SUCCESS;	/* no rc to process */
	}
    }
    while (fgets(line, sizeof(line), fp)) {
	register char  *t;

	lineno++;
	if (line[strlen(line) - 1] != '\n') {
	    register char   c;

	    (void) printf("%s: line %d longer than 1024 characters\n", rc, lineno);
	    while ((c = fgetc(fp)) != '\n' && c != EOF);
	    continue;
	}
	for (t = line; isspace(*t); t++);
	if (*t == '#' || *t == '\0')
	    continue;

	for (i = 0; i < 2; i++) {
	    av[i] = t;
	    while (!isspace(*t) && *t)
		t++;
	    if (!*t)
		break;
	    else
		*t++ = '\0';
	    while (isspace(*t) && *t)
		t++;
	    if (!*t)
		break;
	}
	if (*t) {
	    i = 2;
	    av[2] = t;
	    av[2][strlen(av[2]) - 1] = '\0';
	}
	if (i == 2 && strcmp(av[0], "mapi") == 0)
	    tty_mapkey(ttysw, av[1], av[2], 0);
	else if (i == 2 && strcmp(av[0], "mapo") == 0)
	    tty_mapkey(ttysw, av[1], av[2], 1);
	else if (i == 1 && strcmp(av[0], "set") == 0)
	    tty_doset(ttysw, av[1]);
	else
	    (void) printf("%s: unknown command on line %d\n", rc, lineno);
    }
    (void) fclose(fp);

    return TTY_SUCCESS;
}

static void
tty_doset(ttysw, var)
    Ttysw          *ttysw;
    char           *var;
{
    Textob         *textsw = ttysw->parent_textsw;

    if (strcmp(var, "pagemode") == 0) {
	/* printf("set to page mode\n"); */
	textsw->page_mode = TRUE;
    }
}

static void
tty_mapkey(ttysw, key, to, output)
    Ttysw          *ttysw;
    char           *key, *to;
    int             output;
{
    Textob         *textsw = ttysw->parent_textsw;
    int             keycode = tty_strtokey(key);
    int             map_type;

    /* add the key mapping to global notify lookup tables */
    if (keycode > 0) {

	if (output)
	    map_type = TEXTSW_TTY_MAP_OUTPUT;
	else
	    map_type = TEXTSW_TTY_MAP_INPUT;

	txt2_table_remap_key(textsw, keycode, to, map_type);
    }
}

static int
tty_strtokey(s)
    char           *s;
{
    int             i;

    if (strcmp(s, "LEFT") == 0)
	return (KEY_BOTTOMLEFT);
    else if (strcmp(s, "RIGHT") == 0)
	return (KEY_BOTTOMRIGHT);
    else if (isdigit(s[1])) {

	i = atoi(&s[1]);
	if (i < 1 || i > 16)
	    return (-1);

	switch (s[0]) {
	  case 'L':
	    if (i == 1 || (i > 4 && i < 11)) {
		char            dummy[128];

		(void) sprintf(dummy,
			       ".ttyswrc error: %s cannot be mapped",
			       s);
		xv_error(NULL,
			 ERROR_STRING, dummy,
			 ERROR_PKG, TEXTSW2,
			 0);
		return (-1);
	    } else
		return (KEY_LEFT(i));
	  case 'R':
	    return (KEY_RIGHT(i));
	  case 'T':
	  case 'F':
	    return (KEY_TOP(i));
	}
    }
    return (-1);
}


#ifdef NOTUSED
/*
 * Interpret escape sequences in src, while copying to dst.  Stolen from
 * termcap.
 */
static char    *
tdecode(src, dst)
    register char  *src;
    char           *dst;
{
    register char  *cp;
    register int    c;
    register char  *dp;
    int             i;

    cp = dst;
    while (c = *src++) {
	switch (c) {

	  case '^':
	    c = *src++ & 037;
	    break;

	  case '\\':
	    dp = "E\033^^\\\\::n\nr\rt\tb\bf\f";
	    c = *src++;
    nextc:
	    if (*dp++ == c) {
		c = *dp++;
		break;
	    }
	    dp++;
	    if (*dp)
		goto nextc;
	    if (isdigit(c)) {
		c -= '0', i = 2;
		do
		    c <<= 3, c |= *src++ - '0';
		while (--i && isdigit(*src));
	    }
	    break;
	}
	*cp++ = c;
    }
    *cp++ = 0;
    return (dst);
}
#endif /* NOTUSED */
