#ident "@(#)console.c	1.5 91/04/17 OWLOGIN SMI"


#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <time.h>
#include <string.h>

#include "misc.h"
#include <xview/textsw.h>


#define TIME_GRANULARITY 60		/* seconds */


static void
insert_text(text, length)
    char *text;
    int length;
{
#define FUDGE 1024
    Textsw textsw = GR.console_log;
    int textsw_len;

    if (textsw == NULL)
	return;

    textsw_len = xv_get(textsw, TEXTSW_LENGTH);
    if (length > (GR.ConsoleLogSize - textsw_len - (FUDGE/2))) {
	Textsw_index first, last;

	first = MAX(FUDGE, length);
	last = TEXTSW_INFINITY;
	if ((textsw_find_bytes(textsw, &first, &last, "\n-- ", 4, 0) == -1)
				|| (first < FUDGE)) {
	    first = MAX(FUDGE, length);
	    last = TEXTSW_INFINITY;
	    if ((textsw_find_bytes(textsw, &first, &last, "\n", 1, 0) == -1)
					|| (first < FUDGE)) {
		first = 2 * MAX(FUDGE, length);
	    }
	}
	if (textsw_erase(textsw, 0, first + 1) == 0) {
	    textsw_reset(textsw);
	    LogWarning("Couldn't delete old console messages - resetting");
	    return;
	}
	textsw_save(textsw, 0, 0);
	xv_set(textsw, TEXTSW_INSERTION_POINT, TEXTSW_INFINITY, NULL);
    }

    textsw_insert(textsw, text, length);
    textsw_possibly_normalize(textsw,
	(Textsw_index) xv_get(textsw, TEXTSW_INSERTION_POINT));
    return;
}


static void
timestamp()
{
    static time_t last_time;
    time_t t;
    char *s;

    t = time((time_t *) 0);

    if (t - last_time < TIME_GRANULARITY)
	return;

    /*
     * ctime is documented as returning a 26 character string, including
     * a '\n' and a '\0'.  We aren't interested in the last two.
     */
    s = ctime(&t);
    insert_text("\n-- ", 4);
    insert_text(s, 24);
    insert_text(" --\n", 4);
    last_time = t;
    return;
}


/* ARGSUSED */
static Notify_value
console_input_handler(client, fd)
    Notify_client *client;
    int fd;
{
#define BUFSIZE 1024
    char buf[BUFSIZE + 1];
    int cc;
    char *t, *newline;


    xv_set(GR.console_log, TEXTSW_BROWSING, FALSE, NULL);

    while ((cc = read(fd, buf, BUFSIZE)) > 0) {
	buf[cc] = '\0';

	/*
	 * filter out control-M
	 */
	t = buf;
	while ((t = strchr(t, '\015')) != NULL) {
	    strcpy(t, t+1);
	    cc--;
	}

	t = buf;
	while (*t) {
	    newline = strchr(t, '\n');
	    if (newline) {
		timestamp();
		insert_text(t, newline - t + 1);
		t = newline + 1;
	    } else {
		insert_text(t, strlen(t));
		break;
	    }
	}
    }

    xv_set(GR.console_log, TEXTSW_BROWSING, TRUE, NULL);
    return(NOTIFY_DONE);
}


static int master, slave;

int
InitConsole()
{
    char pty_name[20];

    if (!GR.LogConsoleOutput)
	return;

    do {
	master = open_pty(pty_name);
	if (master < 0) {
	    FatalError("Cannot open pty for console logging - all are in use (errno %m)");
	}

	pty_name[5] = 't';
	slave = open(pty_name, O_WRONLY);
	if (slave < 0) {
	    close(master);
	}
    } while (slave < 0);

    fcntl(master, F_SETFL, fcntl(master, F_GETFL, 0) | FNDELAY);

    if (ioctl(slave, TIOCCONS, NULL) == -1) {
	FatalError("Couldn't attach slave pty to console (errno %m)");
    }

    notify_set_input_func(client, console_input_handler, master);
    return;
}


int
CleanupConsole()
{
    void (*osig)();
    char name[1024];


    if (!GR.LogConsoleOutput)
	return;

    notify_set_input_func(client, NOTIFY_FUNC_NULL, master);

    osig = signal(SIGHUP, SIG_IGN);
    (void) close(master); (void) close(slave);
    (void) signal(SIGHUP, osig);

    unlink(GR.consolelogfile);
    sprintf(name, "%s%%", GR.consolelogfile);
    unlink(name);
    return;
}
