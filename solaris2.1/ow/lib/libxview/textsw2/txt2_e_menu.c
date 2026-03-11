#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt_e_menu.c 20.31 90/03/29";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * this started out from the txt_e_menu.c file that was used with the initial
 * textsw release, however it has been grabbed and cleaned up for the
 * rewrite. this makes it a lot easier to be compatable with the old
 * release... (this was in turn snarfed from suntools..)
 */

/*
 * Allow a user definable "Extras" menu in the textsw.  The search path to
 * find the name of the file to initially look in is:
 * /Text/Extras_menu_filename (defaults), EXTRASMENU (environment var),
 * default ("/usr/lib/.text_extras_menu")
 * 
 * Much of this code was borrowed from the suntools dynamic rootmenu code.
 */

#include <errno.h>
#include <ctype.h>
#include <stdlib.h>
#include <xview/openmenu.h>
#include <xview/defaults.h>
#include <xview/wmgr.h>
#include <xview/icon.h>
#include <xview/icon_load.h>
#include <sys/stat.h>
#ifndef SVR4
#include <strings.h>
#else	/* SVR4 */
#include <string.h>
#endif	/* SVR4 */
#include <xview/str_utils.h>
#include <xview_private/txt2_impl.h>

/*
 * Declare errno. Some BSD systems do not have errno declared in <errno.h>
 */
extern int      errno;

#define	ERROR	-1

#define	MAX_FILES	40
#define MAXPATHLEN	1024
#define	EXTRASMENU	"/usr/lib/.text_extras_menu"
#define	MAXSTRLEN	256
#define	MAXARGS		20

struct stat_rec {
    char           *name;	/* Dynamically allocated menu file name */
    time_t          mftime;	/* Modified file time */
};

static char    *text_savestr(), *text_save2str();

static struct stat_rec Extras_stat_array[MAX_FILES];
static int      text_nextfile;

static Menu_item txt2_handle_extras_menuitem();
static int      extras_menufile_changed();
static int      walk_getmenu();
static char   **txt2_string_to_argv();
static int      free_argv();
static int      Nargs;
Pkg_private Textob *text_from_menu();
Xv_private void expand_path();


extern int      EXTRASMENU_FILENAME_KEY;

Pkg_private char *
txt2_get_extras_filename(textsw, mi)
    Textob         *textsw;
    Menu_item       mi;
{
    char           *filename;

    filename = (char *) xv_get(mi, XV_KEY_DATA, EXTRASMENU_FILENAME_KEY);

    if ((!filename) || (strlen(filename) == 0)) {
	char           *stored_filename;
	filename = textsw->extras_menu_filename;

	if ((strlen(filename) == 0) &&
	    ((filename = getenv("EXTRASMENU")) == NULL))
	    filename = EXTRASMENU;

	stored_filename = txt2_malloc((unsigned) (1 + strlen(filename)));
	(void) strcpy(stored_filename, filename);
	(void) xv_set(mi, XV_KEY_DATA,
		      EXTRASMENU_FILENAME_KEY, stored_filename, 0);
    }
    return (filename);
}


static int
extras_menufile_changed()
{
    int             i;
    struct stat     statb;

    /* Whenever an existing menu goes up, stat menu files */
    for (i = 0; i < text_nextfile; i++) {
	if (stat(Extras_stat_array[i].name, &statb) < 0) {
	    if (errno == ENOENT)
		return (TRUE);
	    xv_error(NULL,
		     ERROR_LAYER, ERROR_SYSTEM,
		     ERROR_STRING, Extras_stat_array[i].name,
		     ERROR_PKG, TEXTSW2,
		     0);
	    return (ERROR);
	}
	if (statb.st_mtime > Extras_stat_array[i].mftime)
	    return (TRUE);
    }

    return (FALSE);
}

static void
text_remove_all_menu_items(menu)
    Menu            menu;
{
    int             n = (int) xv_get(menu, MENU_NITEMS);
    Menu_item       mi;
    int             i;

    if (!menu)
	return;

    for (i = n; i >= 1; i--) {
	mi = xv_get(menu, MENU_NTH_ITEM, i);
	xv_set(menu, MENU_REMOVE_ITEM, mi, 0);
	xv_destroy(mi);
    }
}

/*
 * Check to see if there is a valid extrasmenu file.  If the file exists then
 * turn on the Extras item.  If the file does not exist and there isn't an
 * Extras menu to display then gray out the Extras item.  Otherwise leave it
 * alone.
 */

Pkg_private Menu_item
txt2_extras_gen_proc(mi, operation)
    Menu_item       mi;
    Menu_generate   operation;
{
    Menu            menu_handle = xv_get(mi, MENU_PULLRIGHT);
    Textob         *textsw = text_from_menu(menu_handle);
    char            full_file[MAXPATHLEN];
    struct stat     statb;
    char           *filename;
    int             file_exists;

    if (operation != MENU_DISPLAY)
	return mi;

    filename = txt2_get_extras_filename(textsw, mi);

    expand_path(filename, full_file);

    file_exists = (stat(full_file, &statb) >= 0);

    xv_set(mi, MENU_INACTIVE, !file_exists, 0);

    if (file_exists && extras_menufile_changed()) {

	(void) text_remove_all_menu_items(menu_handle);
	(void) txt2_build_extras_menu_items(textsw, full_file,
					    menu_handle);
    }
    return (mi);
}


Pkg_private int
txt2_build_extras_menu_items(textsw, file, menu)
    Textob         *textsw;
    char           *file;
    Menu            menu;
{
    FILE           *mfd;
    int             lineno = 1;	/* Needed for recursion */
    char            full_file[MAXPATHLEN];
    struct stat     statb;

    expand_path(file, full_file);

    if ((mfd = fopen(full_file, "r")) == NULL) {
	char           *error_string;

	error_string = txt2_malloc(strlen(full_file) +
	    strlen("extras menu file ") + 2);
	strcpy(error_string, "extras menu file ");
	strcat(error_string, full_file);
	xv_error(NULL,
		 ERROR_LAYER, ERROR_SYSTEM,
		 ERROR_STRING, error_string,
		 ERROR_PKG, TEXTSW2,
		 0);
	free(error_string);
	return (ERROR);
    }
    if (text_nextfile >= MAX_FILES - 1) {
	char            dummy[128];
	(void) sprintf(dummy, "textsw: max number of menu files is %ld",
		       MAX_FILES);
	xv_error(NULL,
		 ERROR_STRING, dummy,
		 ERROR_PKG, TEXTSW2,
		 0);

	(void) fclose(mfd);
	return (ERROR);
    }
    if (stat(full_file, &statb) < 0) {
	xv_error(NULL,
		 ERROR_LAYER, ERROR_SYSTEM,
		 ERROR_STRING, full_file,
		 ERROR_PKG, TEXTSW2,
		 0);
	(void) fclose(mfd);
	return (ERROR);
    }
    Extras_stat_array[text_nextfile].mftime = statb.st_mtime;
    Extras_stat_array[text_nextfile].name = text_savestr(full_file);
    text_nextfile++;

    if (walk_getmenu(textsw, menu, full_file, mfd, &lineno) < 0) {
	free(Extras_stat_array[--text_nextfile].name);
	(void) fclose(mfd);
	return (ERROR);
    } else {
	(void) fclose(mfd);
	return (TRUE);
    }
}

#ifndef IL_ERRORMSG_SIZE
#define IL_ERRORMSG_SIZE	256
#endif

static int
walk_getmenu(textsw, m, file, mfd, lineno)
    Textob         *textsw;
    Menu            m;
    char           *file;
    FILE           *mfd;
    int            *lineno;
{
    char            line[256], tag[32], prog[256], args[256];
    register char  *p;
    Menu            nm;
    Menu_item       mi = (Menu_item) 0;
    char           *nqformat, *qformat, *iformat, *format;
    char            err[IL_ERRORMSG_SIZE], icon_file[MAXPATHLEN];
    struct pixrect *mpr;

    nqformat = "%[^ \t\n]%*[ \t]%[^ \t\n]%*[ \t]%[^\n]\n";
    qformat = "\"%[^\"]\"%*[ \t]%[^ \t\n]%*[ \t]%[^\n]\n";
    iformat = "<%[^>]>%*[ \t]%[^ \t\n]%*[ \t]%[^\n]\n";

    (void) menu_set(m, MENU_CLIENT_DATA, textsw, 0);

    for (; fgets(line, sizeof(line), mfd); (*lineno)++) {

	if (line[0] == '#') {
	    if (line[1] == '?') {
		char            help[256];

		for (p = line + 2; isspace(*p); p++);

		if (*p != '\0' && sscanf(p, "%[^\n]\n", help) > 0)
		    menu_set((mi != NULL ? mi : m), XV_HELP_DATA, help, 0);
	    }
	    continue;
	}
	for (p = line; isspace(*p); p++);

	if (*p == '\0')
	    continue;

	args[0] = '\0';
	format = *p == '"' ? qformat : *p == '<' ? iformat : nqformat;

	if (sscanf(p, format, tag, prog, args) < 2) {
	    char            dummy[128];

	    (void) sprintf(dummy, "textsw: format error in %s: line %d",
			   file, *lineno);
	    xv_error(NULL,
		     ERROR_STRING, dummy,
		     ERROR_PKG, TEXTSW2,
		     0);
	    return (ERROR);
	}
	if (strcmp(prog, "END") == 0)
	    return (TRUE);

	if (format == iformat) {
	    expand_path(tag, icon_file);
	    if ((mpr = icon_load_mpr(icon_file, err)) == NULL) {
		char           *error_string;

		error_string = txt2_malloc(strlen(err) +
			strlen("textsw: icon file format error: ") + 2);
		strcpy(error_string, "textsw: icon file format error: ");
		strcat(error_string, err);
		xv_error(NULL,
			 ERROR_STRING, error_string,
			 ERROR_PKG, TEXTSW2,
			 0);
		free(error_string);
		return (ERROR);
	    }
	} else
	    mpr = NULL;

	if (strcmp(prog, "MENU") == 0) {
	    nm = menu_create(
			     MENU_NOTIFY_PROC, menu_return_item,
			     XV_HELP_DATA, "textsw:extrasmenu",
			     0);

	    if (args[0] == '\0') {
		if (walk_getmenu(textsw, nm, file, mfd, lineno) < 0) {
		    menu_destroy(nm);
		    return (ERROR);
		}
	    } else {
		if (txt2_build_extras_menu_items(textsw, args, nm) < 0) {
		    menu_destroy(nm);
		    return (ERROR);
		}
	    }
	    if (mpr)
		mi = menu_create_item(MENU_IMAGE, mpr,
				      MENU_PULLRIGHT, nm,
				      MENU_RELEASE,
				      MENU_RELEASE_IMAGE,
				      0);
	    else
		mi = menu_create_item(MENU_STRING, text_savestr(tag),
				      MENU_PULLRIGHT, nm,
				      MENU_RELEASE,
				      MENU_RELEASE_IMAGE,
				      0);
	} else {
	    if (mpr)
		mi = menu_create_item(MENU_IMAGE, mpr,
				      MENU_CLIENT_DATA,
				      text_save2str(prog, args),
				      MENU_RELEASE,
				      MENU_RELEASE_IMAGE,
			      MENU_ACTION_PROC, txt2_handle_extras_menuitem,
				      0);
	    else
		mi = menu_create_item(MENU_STRING, text_savestr(tag),
				      MENU_CLIENT_DATA,
				      text_save2str(prog, args),
				      MENU_RELEASE,
				      MENU_RELEASE_IMAGE,
			      MENU_ACTION_PROC, txt2_handle_extras_menuitem,
				      0);
	}
	(void) menu_set(m, MENU_APPEND_ITEM, mi, 0);
    }

    return (TRUE);
}

/* ARGSUSED */
static Menu_item
txt2_handle_extras_menuitem(menu, item)
    Menu            menu;
    Menu_item       item;
{
    char           *prog, *args;
    char            command_line[MAXPATHLEN];
    char          **filter_argv;

    /* debugging message */
    if (txt_popup_debug)
	printf("txt2_handle_extras_menuitem: \n");

    prog = (char *) xv_get(item, MENU_CLIENT_DATA);
    args = strchr(prog, '\0') + 1;

    sprintf(command_line, "%s %s", prog, args);
    filter_argv = txt2_string_to_argv(command_line);

    free_argv(filter_argv);

    return (item);
}

/*
 * txt2_string_to_argv - This function takes a char that contains program and
 * it's arguments and returns a char ** argument vector for use with execvp
 * 
 * For example "fmt -65" is turned into * rgv[0] = "fmt" * ] = "-65" * rgv[2] =
 * NULL */
static char **
txt2_string_to_argv(command_line)
    char           *command_line;
{
    int             i, pos = 0;
    char          **new_argv;
    char           *arg_array[MAXARGS];
    char            scratch[MAXSTRLEN];
    int             use_shell = any_shell_meta(command_line);

    Nargs = 0;

    if (use_shell) {
	/* put in their favorite shell and pass cmd as single string */
	char           *shell;
	extern char    *getenv();

	if ((shell = getenv("SHELL")) == NULL)
	    shell = "/bin/sh";
	new_argv = (char **) txt2_malloc((unsigned) 4 * sizeof(char *));
	new_argv[0] = shell;
	new_argv[1] = "-c";
	new_argv[2] = STRDUP(command_line);
	new_argv[3] = '\0';
    } else {
	/* Split command_line into it's individual arguments */
	while (string_get_token(command_line, &pos, scratch, xv_white_space) != NULL)
	    arg_array[Nargs++] = STRDUP(scratch);

	/*
	 * Allocate a new array of appropriate size (Nargs+1 for NULL string)
	 * This is so the caller will know where the array ends
	 */
	new_argv = (char **) txt2_malloc(((unsigned) Nargs + 1) *
				    (sizeof(char *)));

	/* Copy the strings from arg_array into it */
	for (i = 0; i < Nargs; i++)
	    new_argv[i] = arg_array[i];
	new_argv[Nargs] = '\0';
    }
    return (new_argv);
}

static int
free_argv(argv)
    char          **argv;
{
    while (Nargs > 0)
	free(argv[--Nargs]);
    free(argv);
}

static char    *
text_savestr(s)
    register char  *s;
{
    register char  *p;

    if ((p = txt2_malloc((unsigned) (strlen(s) + 1))) == NULL) {
	xv_error(NULL,
		 ERROR_SEVERITY, ERROR_NON_RECOVERABLE,
		 ERROR_LAYER, ERROR_SYSTEM,
		 ERROR_STRING, "textsw: menu strings",
		 ERROR_PKG, TEXTSW2,
		 0);
    }
    (void) strcpy(p, s);
    return (p);
}

static char    *
text_save2str(s, t)
    register char  *s, *t;
{
    register char  *p;

    if ((p = txt2_malloc((unsigned) (strlen(s) + strlen(t) + 1 + 1))) == NULL) {
	xv_error(NULL,
		 ERROR_SEVERITY, ERROR_NON_RECOVERABLE,
		 ERROR_LAYER, ERROR_SYSTEM,
		 ERROR_STRING, "textsw: menu strings",
		 ERROR_PKG, TEXTSW2,
		 0);
    }
    (void) strcpy(p, s);
    (void) strcpy(strchr(p, '\0') + 1, t);
    return (p);
}

/*
 * Are there any shell meta-characters in string s?
 */
static
any_shell_meta(s)
    register char  *s;
{

    while (*s) {
	if (strchr("~{[*?$`'\"\\", *s))
	    return (1);
	s++;
    }
    return (0);
}
