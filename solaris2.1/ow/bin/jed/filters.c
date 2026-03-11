/*
 *	@(#)filters.c 1.6 92/09/01 Copyright 1990-91 Sun Microsystems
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
#include <ctype.h>
#include <locale.h>
#include <string.h>
#include "buffer.h"
#include "utils.h"
#include "other_cps.h"
#include "keymap.h"

#define MENU_TYPE   1
#define CMD_TYPE    2

struct menu_element {
    int			type;		/* either an element or another memu */
    char		*name;		/* name of this element */
    int			id;		/* ID for this menu */
    struct menu_element	*next;		/* next in chain */
    union {
	struct menu_element *submenu;	/* pull-right/submenu */
	object		    *filter;	/* filter object */
    } action;
};

static struct menu_element *extras_menu = 0;
static int  menu_id = -1;

static struct menu_element *
parse_menu(FILE *fp)
{
    struct menu_element	*m, *first, *last;
    char    line[512], name[128], action[256];
    int	    lineno = 0;

    first = 0;
    menu_id += 1;
    while (fgets(line, sizeof (line), fp) != NULL) {
	lineno += 1;
	if (line[0] == '\n' || line[0] == '#')
	    continue;
	if (sscanf(line, " \"%[^\"]\" %[^\n]", name, action) != 2) {
	    fprintf(stderr, gettext("\"%s\", line %d: syntax error: %s"),
		    gettext("stdin"), lineno, line);
	    continue;
	}
	if (strcmp(action, "END") == 0)
	    break;
	m = (struct menu_element *) jot_alloc(sizeof (struct menu_element));
	m->name = copystr(name);
	m->id = menu_id;
	if (strcmp(action, "MENU") == 0) {
	    m->type = MENU_TYPE;
	    m->action.submenu = parse_menu(fp);
	} else {
	    m->type = CMD_TYPE;
	    m->action.filter = object_define(strdup(action), filter, NULL);
	}
	if (first == 0)
	    first = m;
	else
	    last->next = m;
	last = m;
	m->next = 0;
    }
    return first;
}

static struct menu_element *
lookup_menu_element(struct menu_element *m, char *name, int id)
{
    while (m != 0) {
	if (m->id == id && strcmp(m->name, name) == 0)
	    return m;
	if (m->type == MENU_TYPE) {
	    struct menu_element	*m1;

	    m1 = lookup_menu_element(m->action.submenu, name, id);
	    if (m1 != 0)
		return m1;
	}
	m = m->next;
    }
    return 0;
}    

static void
build_menu(struct menu_element *m)
{
    char	buf[512];
    int		i;

    if (m == 0)
	return;
    cps_exec("/Grid framebuffer /new ClassMenu send");
    cps_define_menu_notifier(m->id);
    cps_exec("[");
    while (m != 0) {
	if (m->type == MENU_TYPE) {
	    sprintf(buf, "[ (%s) ", m->name);
	    cps_exec(buf);
	    build_menu(m->action.submenu);
	    cps_exec("]");
	} else {
	    sprintf(buf, "(%s)", m->name);
	    cps_exec(buf);
	}
	m = m->next;
    }
    cps_exec("] /setitemlist 2 index send");
}

static void
tokenize_string(str, argv)
char	*str;
char	*argv[];
{
    int	    argc = 0;
    char    delimitor, *limit;

    limit = str + strlen(str);

    for (;;) {
	/* skip white space */
	while (str < limit && isspace(*str))
	    str += 1;
	if (str >= limit)
	    break;
	argv[argc] = str;
	if (*str == '"' || *str == '\'') {
	    delimitor = *str++;
	    argv[argc] += 1;
	} else
	    delimitor = 0;
	while (str < limit) {
	    if ((delimitor == 0 && isspace(*str)) ||
		(*str == delimitor))
		    break;
	    else if (*str == '\\')
		str += 1;
	    str += 1;
	}
	str += 1;
	str[-1] = '\0';
	argc += 1;
    }
    argv[argc] = 0;
}

extern char *getenv(char *var);

static void
filter_selection(char *shell_command)
{
    int	    cv, p[2], pid, fd, pos, n;
    char    buf[512], tmp[64], *argv[64];
    char    *template = "/tmp/jedXXXXXX";
    char    *shell;
    JotSpan *s;
    JotText *t;

    if (JotView_ReadOnly(The_View)) {
	ring_bell();
	return;
    }
    t = current_buffer->text;
    s = JotSelection_Span(t, Jot_PRIMARY);
    if (s == 0) {
	ring_bell();
	return;
    }
    sprintf(tmp, template);
    mktemp(tmp);
    if ((fd = creat(tmp, 0600)) == -1) {
	printf(gettext("Couldn't create %s for filter.\n"), tmp);
	return;
    }
    JotText_Write(t, JotSpan_Position(s), JotSpan_Length(s), fd);
    close(fd);
    if (pipe(p) == -1) {
	fprintf(stderr, gettext("jed: Pipe failed for filter.\n"));
	return;
    }
    tokenize_string(shell_command, argv);
    switch (pid = vfork()) {
    case -1:
	printf(gettext("Fork failed!\n"));
	goto cleanup;

    case 0:
	close(0);
	if (open(tmp, 0) == -1)
	    exit(-2);
	close(p[0]);
	close(1);
	dup2(p[1], 1);
	close(p[1]);
	execvp(argv[0], argv);
	fprintf(stderr, gettext("jed: execvp of %s failed.\n"), argv[0]);
	exit(-1);
    }
    close(p[1]);
    JotText_UndoBegin(t);
	pos = JotSpan_Position(s);
	JotSpan_DeleteContents(s);
	while ((n = read(p[0], buf, sizeof (buf))) > 0) {
	    JotText_InsertCharacters(t, pos, buf, n);
	    pos += n;
	}
    JotText_UndoEnd(t);
    while (wait(0) != pid)
	;
cleanup:
    unlink(tmp);
    close(p[0]);
}

static void
filter_cmd()
{
    struct menu_element	*m;
    char		name[128];
    int			id;

    id = wire_ReadInt();
    wire_ReadString(name);
    m = lookup_menu_element(extras_menu, name, id);
    if (m == 0) {
	fprintf(stderr, gettext("jed: cannot lookup menu: %s\n"), name);
	return;
    }
    exec_object(m->action.filter);
}

void
exec_filter(object *filter)
{
    char    command[512];

    strcpy(command, filter->name);
    filter_selection(command);
}

void
extras_menu_init()
{
    char    file[256], buf[512];
    FILE    *fp;
    int	    tag;

    sprintf(file, "%s/.mite_menu", getenv("HOME"));
    fp = fopen(file, "r");
    if (fp == NULL)
	return;
    extras_menu = parse_menu(fp);
    fclose(fp);
    tag = wire_AllocateTags(1);
    wire_RegisterTag(tag, filter_cmd, (caddr_t) 0);
    cps_make_menu_callback(tag);
    build_menu(extras_menu);
    cps_exec("/ExtrasMenu exch def InstallExtrasMenu");
}
