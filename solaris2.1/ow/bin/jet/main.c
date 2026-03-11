#ident "@(#)main.c 1.46 92/10/06"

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
 *
 * Josh Siegel (siegel@sun.com)
 */

#include "jet.h"
#include <wire/wire.h>
#include "main_cps.h"

#include <signal.h>
#include <locale.h>

#define PATH_MAX     1024

FILE *master_fp;
int master_fd;
char *progname;

static wire_Wire ps_land;
static int persistent_x1, persistent_x2, persistent_y1, persistent_y2;
static int display = -1;
static int server = -1;
static char host[64];
static char disp[64];

/*	Switches and .Xdefaults entries: */
static char *login_shell;	/* -l */
static char *run_in_background;	/* -b */
static char *console;		/* -C */
static char *no_utmp;		/* -u (not implemented) */
static char *persistent;	/* -p */
static int cols=80, rows=24;
extern int x_size,y_size;
static char commands[1024];
static int scrollbar_right;
static char font[128];
static int font_size;
extern int scrolling_method;
static int retained;
static int autoscale;
extern int saved_lines;
extern char term_id[];

static void ready_handler(int tag,caddr_t data) {
    init_display();
    init_selection();
    wire_AddFileHandler(master_fp, input_handler, 0);
    }

static char *head_changed;

static void change_head_handler(int tag, caddr_t data) {
    display = wire_ReadInt();
    ps_close_connection();
    sprintf(disp, "%s:%d.%d", host, server, display);
    head_changed = disp;
    }

static void moved_handler(int tag, caddr_t data) {
    persistent_x1 = wire_ReadInt();
    persistent_y1 = wire_ReadInt();
    }

static void persistent_handler(int tag, caddr_t data) {
    persistent_x1 = wire_ReadInt();
    persistent_y1 = wire_ReadInt();
    persistent_x2 = wire_ReadInt();
    persistent_y2 = wire_ReadInt();
    }

void quitter(int foo) {
    wire_Close(ps_land);
    if (!no_utmp) clear_utmp();
    exit(0);
    }

static void quit_handler(int tag, caddr_t data) {
    quitter(0);
    }

static void load_internationalized_strings_c() {
    ps_load_internationalized_strings();
    }

static void localechanged_handler(int tag, caddr_t data) {
    wire_ExecuteArguments(); /* should be wire_GetLocale */
    load_internationalized_strings_c();
    ps_update_popups();  /* updates about and props windows */
    }

/* Cheesy XDefaults reader, this really should use the TNT service! */

#include <ctype.h>

static char *defaultmatch(const char *buff,const char *tag) {
    if (strncmp(buff,tag,strlen(tag))) return(0);
    buff += strlen(tag);
    while (isspace(*buff)) buff++;
    return((char *)buff);
    }

static void load_props(void) {
    FILE *xd;
    char buff[256], *home, *x, *r;
    int l;

    home = (char *) getenv("HOME");
    if (home) {strcpy(buff,home); strcat(buff,"/");} else buff[0] = 0;
    strcat(buff,".Xdefaults");
    if (!(xd = fopen(buff,"r"))) return;

    while(fgets(buff, sizeof(buff), xd) != NULL) {
	if (!strncmp(buff,"OpenWindows.",12)) {
	    r = buff+12;
	    if (x = defaultmatch(r,"ScrollbarPlacement:")) {
		if (!strncmp(x, "left", 4))
		    scrollbar_right = 0;
		else
		    scrollbar_right = 1;
		}
	    else if (x = defaultmatch(r,"Ansi.Font:")) {
		l = strlen(x) - 1;
		strncpy(font, x, l);
		font[l] = '\0';
		}
	    else if (x = defaultmatch(r,"Ansi.Font_Size:")) {
		font_size = atoi(x);
		}
	    else if (x = defaultmatch(r,"Ansi.Scroll_Mode:")) {
		if (!strncmp(x, "supersmooth", 11))
		    scrolling_method = 0;
		else if (!strncmp(x, "smooth", 6))
		    scrolling_method = 1;
		else if (!strncmp(x, "jump", 4))
		    scrolling_method = 2;
		else if (!strncmp(x, "superjump", 9))
		    scrolling_method = 3;
		}
	    else if (x = defaultmatch(r,"Ansi.Terminal_Id:")) {
		l = strlen(x) - 1; if (l>127) l=127;
		strncpy(term_id, x, l);
		term_id[l] = '\0';
		}
	    else if (x = defaultmatch(r,"Ansi.Retained:")) {
		retained = !strncmp(r, "True", 4);
		}
	    else if (x = defaultmatch(r,"Ansi.AutoScale:")) {
		autoscale = !strncmp(x, "True", 4);
		}
	    else if (x = defaultmatch(r,"Ansi.Rows:")) {
		rows = atoi(x);
		}
	    else if (x = defaultmatch(r,"Ansi.Columns:")) {
		cols = atoi(x);
		}
	    else if (x = defaultmatch(r,"Ansi.Saved_Lines:")) {
		saved_lines = atoi(x);
		}
	    }
	}
    fclose(xd);
    }

static void ps_death(int tag, caddr_t data) {
    wire_ExitNotifier();
    }

static void keyboard_handler(int tag, caddr_t caddr) {
    unsigned char c;
    c = wire_ReadInt();
    if(write(master_fd, &c, 1) != 1) {
	perror("write");
	ps_death(0, 0);
	}
    if (c == '\r' && current_lnm()) {
	c = '\n';
	write(master_fd, &c, 1);
	}
    finish_scrolling();
    }

static void string_handler(int tag, caddr_t data) {
    char buff[65536], *c;
    int len;
    c = wire_ReadString(buff);
    len = wire_ReadInt();
    if(write(master_fd, buff, len) != len) {
	perror("write");
	ps_death(0, 0);
	}
    finish_scrolling();
    }

static void save_defaults_handler(int tag, caddr_t data) {
    FILE *xd_in, *xd_out;
    char main_file[256], backup_file[256], *home;
    char buff[256];

    wire_ReadString(font);
    font_size = wire_ReadInt();
    retained = wire_ReadInt();
    scrolling_method = wire_ReadInt();
    scrollbar_right = wire_ReadInt();
    wire_ReadString(term_id);
    autoscale = wire_ReadInt();
    wire_ReadInt(); /* throw away reported cols */
    wire_ReadInt(); /* throw away reported saved_lines */

    home = (char *) getenv("HOME");

    if (home == NULL) {
	strcpy(main_file,".Xdefaults");
	strcpy(backup_file,".Xdefaults.BAK");
	} else {
	    sprintf(main_file,"%s/.Xdefaults", home);
	    sprintf(backup_file,"%s/.Xdefaults.BAK", home);
	    }

    unlink(backup_file);

    if (rename(main_file, backup_file) != 0) {
	perror(main_file);
	return;
	}
    xd_in = fopen(backup_file,"r");
    xd_out = fopen(main_file,"w");

    while(fgets(buff, sizeof(buff), xd_in) != NULL)
	    {
	    if (!strncmp(buff,"OpenWindows.",  12))
		    {
		    if (!strncmp(&buff[12],"Ansi", 4) ||
			(!strncmp(&buff[12],"ScrollbarPlacement:", 19)))
			continue;
		    }
	    fputs(buff, xd_out);
	    }
    fprintf(xd_out, "OpenWindows.ScrollbarPlacement:\t%s\n",
	    scrollbar_right ? "right" : "left");
    fprintf(xd_out, "OpenWindows.Ansi.Font:\t%s\n", font);
    fprintf(xd_out, "OpenWindows.Ansi.Font_Size:\t%d\n", font_size);
    fprintf(xd_out, "OpenWindows.Ansi.Scroll_Mode:\t");
    switch(scrolling_method) {
    case 0:
	fprintf(xd_out, "supersmooth\n");
	break;
    case 1:
	fprintf(xd_out, "smooth\n");
	break;
    case 2:
	fprintf(xd_out, "jump\n");
	break;
    case 3:
	fprintf(xd_out, "superjump\n");
	break;
	}
    fprintf(xd_out, "OpenWindows.Ansi.Terminal_Id:\t%s\n", term_id);
    fprintf(xd_out,"OpenWindows.Ansi.Retained:\t%s\n",retained?"True":"False");
    fprintf(xd_out,"OpenWindows.Ansi.AutoScale:\t%s\n",autoscale?"True":"False");
    fprintf(xd_out, "OpenWindows.Ansi.Rows:\t%d\n", y_size);
    fprintf(xd_out, "OpenWindows.Ansi.Columns:\t%d\n", x_size);
    fprintf(xd_out, "OpenWindows.Ansi.Saved_Lines:\t%d\n", saved_lines);
    fclose(xd_out);
    fclose(xd_in);
    }

static int argument_handler(int argc, char **argv, char *values) {
    int i;
    commands[0] = 0;
    for (i = 0 ; i < argc; i++) {
	strcat(commands, " ");
	strcat(commands, argv[i]);
	}
    return(argc);
    }

static int define_handler(int argc, char **argv, char *values) {
    putenv(argv[1]);
    return(0);
    }

typedef struct {
    const char *psname;
    void (*proc)();
    } bindentry;
static const bindentry bindtable[] = {
    {"change_head_tag",	change_head_handler},
    {"damage_tag",	damage_handler},
    {"deselect_tag",	deselect_handler},
    {"keyboard_tag",	keyboard_handler},
    {"localechanged_tag",localechanged_handler},
    {"moved_tag",	moved_handler},
    {"persistent_tag",	persistent_handler},
    {"quit_tag",	quit_handler},
    {"ready_tag",	ready_handler},
    {"reshape_tag",	reshape_handler},
    {"clear_tag",	clear_handler},
    {"save_defaults_tag",save_defaults_handler},
    {"selection_motion_tag",selection_motion_handler},
    {"selection_stop_tag",selection_stop_handler},
    {"query_text_tag",	query_text_handler},
    {"set_mode_tag",	set_mode_handler},
    {"string_tag",	string_handler},
    {"text_size_tag",	text_size_handler},
    {"update_tag",	update_handler},
    {0,0}};

static int force_reload;

char *window_label, *icon_label;

static int build_wire() {
    int ret;
    const bindentry *b;
    char buf[1024],*p,*d;
    static int prev_con = -1;

    if (prev_con >= 0) dup2(0, prev_con);

    if (head_changed) d = head_changed;
    else {
	d = wire_Display();
	if (d) {
	    char buff[255];
	    strcpy(buff, d);
	    p = strchr(buff, ':');
	    *p++ = '\0';
	    server = atoi(p);
	    strcpy(host, buff);
	    p = strchr(p, '.');
	    if (p != NULL) {
		*p++ = '\0';
		display = atoi(p);
	    } else
		display = 0;
	} else {
	    server = 0;
	    display = 0;
	    strcpy(host, "unix");
	}
    }
    ps_land = wire_Open(d);
    if (ps_land == wire_INVALID_WIRE) return(-1);
    head_changed = 0;

    if (prev_con >= 0) close(prev_con);

    prev_con = psio_fileno(PostScript);

    wire_Problems(ps_land, ps_death, 0, 0);

    wire_ExecuteArguments();
    load_internationalized_strings_c();

    ps_init();
    if (force_reload || (ps_get_package(&ret),ret)) {
	ps_define_package(force_reload);
	}
    force_reload = FALSE;
    ps_enter_package();

    for (b=bindtable; b->psname; b++) {
	int tag = wire_AllocateTags(1);
	ps_set_tag(b->psname, tag);
	wire_RegisterTag(tag, b->proc, 0);
	}
    damagestart_tag = wire_AllocateTags(1);
    ps_set_tag("damagestart_tag", damagestart_tag);

    if (font_size < 1) font_size = 12;
    if (x_size < 10) x_size = 10; if (y_size < 4) y_size = 4;
    ps_init_ps(retained, scrollbar_right,
	       autoscale, x_size, y_size,
	       window_label, icon_label,
	       saved_lines, scrolling_method, term_id,
	       font, font_size);

    p = buf;
    if (console) p += sprintf(p," -C");
    if (run_in_background) p += sprintf(p," -b");
    if (no_utmp) p += sprintf(p," -u");
    if (login_shell) p += sprintf(p," -l");
    if (commands[0]) p += sprintf(p," %s",commands);
    ps_setclientargs(buf,p-buf);

    ps_flush_PostScript();
    return(0);
    }

void main(int argc, char **argv) {
    extern char *optarg;
    extern int optind, opterr;

    {char locale_path[PATH_MAX];
    char *temp_locale_path;
    temp_locale_path = getenv("OPENWINHOME");
    if (!temp_locale_path) temp_locale_path = "/usr/openwin";
    strcpy(locale_path, temp_locale_path);
    strcat(locale_path, "/lib/locale/");
    bindtextdomain("tnt.jet",locale_path);
    textdomain("tnt.jet");}

    load_props();	/* read ~/.Xdefaults */

    progname = argv[0];

    wire_AddOption("-D %s",
		   (caddr_t) NULL, define_handler,
		   "-D foo=bar\tdefine a environmental var");

    wire_AddOption("-C %-",
		   (caddr_t) &console, NULL,
		   "-C\t\trun terminal as a console");

    wire_AddOption("-b %-",
		   (caddr_t) &run_in_background, NULL,
		   "-b\t\trun in background");

    wire_AddOption("-l %-",
		   (caddr_t) &login_shell, NULL,
		   "-l\t\trun login shell");

    wire_AddOption("-u %-",
		   (caddr_t) &no_utmp, NULL,
		   "-u\t\tdo not set utmp entry for terminal");

    wire_AddOption("-p %-",
		   (caddr_t) &persistent, NULL,
		   "-p\t\ttry to continue if server exits");

    wire_AddOption("-r %d",
		   (caddr_t) &rows, NULL,
		   "-r rows\t(-height,-Wh)");
    wire_AddOption("-height %d",
		   (caddr_t) &rows, NULL, NULL);
    wire_AddOption("-Wh %d",
		   (caddr_t) &rows, NULL, NULL);

    wire_AddOption("-c %d",
		   (caddr_t) &cols, NULL,
		   "-c columns\t(-width,-Ww)");
    wire_AddOption("-width %d",
		   (caddr_t) &cols, NULL, NULL);
    wire_AddOption("-Ww %d",
		   (caddr_t) &cols, NULL, NULL);

    wire_AddOption("-s %d",
		   (caddr_t) &saved_lines, NULL,
		   "-s lines\tnumber of saved lines");

/*  wire_AddOption("-Wt %s", (caddr_t) &font, NULL, NULL);
    wire_AddOption("-fn %s", (caddr_t) &font, NULL, NULL);
    wire_AddOption("-font %s", (caddr_t) &font, NULL,NULL); */

    wire_AddOption("-R %-",
		   (caddr_t)&force_reload, NULL,
		   "-R\t\treload tnt package");

    wire_AddOption("ARGUMENT",
		   NULL, argument_handler,
		   "<optional Unix command & arguments>");

    if (!wire_ParseArguments(argc, argv)) exit(1);

    if (run_in_background) if(fork()) exit(0);

    master_fd=get_ptys();
    if(master_fd < 0) {printf("Can't get a pty!\n"); exit(0);}

    if (!no_utmp) fill_out_utmp();

    load_pty();

    init_parse();
    init_word_syntax();

    spawn_shell(commands[0]?commands:0, (int)console, (int)login_shell);

    init_term(cols, rows);
    pty_set_size(master_fd, x_size, y_size);

    master_fp = fdopen(master_fd, "r+");
    if (master_fp == NULL) {
	perror("fdopen");
	exit(0);
	}
    {extern char *dev_path;
     if (commands[0]) window_label = icon_label = commands;
     else window_label = icon_label = dev_path;
     }

    /* I want it to close down nice! */

    signal(SIGCHLD, quitter);
    signal(SIGINT, quitter);
    signal(SIGQUIT, quitter);
    signal(SIGHUP, quitter);
    signal(SIGTERM, quitter);

    if (build_wire() < 0) {
	perror("build_wire");
	exit(0);
	}

    for (;;) {
	wire_EnterNotifier();
	if (!head_changed && !persistent) exit(0);
	while (build_wire() < 0) {if (!persistent) exit(0); sleep(2);}
	ps_reshape_win(persistent_x1, persistent_y1,
		       persistent_x2, persistent_y2);
	}
    }
