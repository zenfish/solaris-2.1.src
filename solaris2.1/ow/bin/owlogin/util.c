#ident "@(#)util.c	1.4 91/04/03 OWLOGIN SMI"



#include "misc.h"
#include <string.h>
#include <memory.h>
#include <xview/xview.h>
#include <xview/font.h>
#include <sys/fcntl.h>



# define isquote(c)	((c) == '"' || (c) == '\'')
# define isblank(c)	((c) == ' ' || (c) == '\t' || isquote(c))

/*
 * generate an argv list from a string
 */
char **
parseArgs (argv, string)
char	**argv;
char	*string;
{
    char	*word;
    char	*save;
    int	i;
    int quoted;

    if (!string)
	return argv;

    i = 0;
    while(argv && argv[i])
	++i;
    if (!argv) {
	argv = (char **) malloc (sizeof (char *));
	if (!argv) {
	    LogWarning("parseArgs: out of memory\n");
	    return 0;
	}
    }
    word = string;
    quoted = 0;
    for (;;) {
	if (!*string
	  || (isblank (*string) && !quoted)
	  || (isquote(*string) && quoted)) {
	    if (word != string) {
		argv = (char **) realloc ((char *) argv,
			(unsigned) ((i + 2) * sizeof (char *)));
		save = (char *) malloc ((unsigned) (string - word + 1));
		if (!argv || !save) {
		    LogWarning("parseArgs: out of memory\n");
		    if (argv)
			free ((char *) argv);
		    if (save)
			free (save);
		    return 0;
		}
		argv[i] = memcpy(save, word, string-word);
		argv[i][string-word] = '\0';
		i++;
	    }
	    if (!*string)
		break;
	    word = string + 1;
	}
	if (isquote(*string)) {
	    quoted = !quoted;
	}
	++string;
    }
    argv[i] = 0;
    return argv;
}





/*
 * Set the value of var to be arg in the Unix 4.2 BSD environment env.
 * Var should end with '='.
 * (bindings are of the form "var=value")
 * This procedure assumes the memory for the first level of environ
 * was allocated using malloc.
 */
void
setenv(var, value, clobber)
    char *var, *value;
{
    extern char **environ;
    u_int idx = 0;
    int varlen = strlen(var);
    int vallen = strlen(value);

    for (idx = 0; environ[idx] != NULL; idx++) {
	if (strncmp(environ[idx], var, varlen) == 0) {
	    /* found it */
	    if (!clobber)
		return;
	    free(environ[idx]);
	    environ[idx] = (char *) malloc((u_int)(varlen + vallen + 1));
	    (void)strcpy(environ[idx], var);
	    (void)strcat(environ[idx], value);
	    return;
	}
    }
    environ = (char **)realloc((char *)environ, sizeof (char *) * (idx + 2));
    if (environ == NULL) {
	LogWarning("malloc out of memory\n");
	exit(1);
    }
    environ[idx] = (char *)malloc((u_int)(varlen + vallen + 1));
    (void)strcpy(environ[idx], var);
    (void)strcat(environ[idx], value);
    environ[++idx] = NULL;
    return;
}



void
unsetenv(var)
    char *var;
{
    extern char **environ;
    u_int idx = 0;
    int varlen = strlen(var);

    for (idx = 0; environ[idx] != NULL; idx++) {
	if (strncmp(environ[idx], var, varlen) == 0) {
	    /* found it */
	    free(environ[idx]);
	    do {
		environ[idx] = environ[idx+1];
		idx++;
	    } while (environ[idx] != NULL);
	    return;
	}
    }
    return;
}




/*
 * Paint the message in the center of the window, at a given y location.
 *
 * Pass in a Zero-length message to clear an old message.
 */
void
PaintCentered(dpy, xv_win, msg, y)
    Display *dpy;
    Xv_Window xv_win;
    char *msg;
    int y;
{
    int direction, ascent, descent;
    XCharStruct overall;
    Window win;
    int x, width;
    extern GC gc_bigtext;
    XFontStruct *fs;

    win = xv_get(xv_win, XV_XID);
    width = xv_get(xv_win, XV_WIDTH);

    fs = (XFontStruct *) xv_get(xv_get(xv_win, XV_FONT), FONT_INFO);
    XTextExtents(fs, msg, strlen((char *)msg),
	&direction, &ascent, &descent, &overall);

/*
 * REMIND: OpenWindows has a bug in its rendering direction information,
 *      so for now, we hard code this to LeftToRight.
 *
    if (direction == FontLeftToRight) {
	x = (width / 2) - (overall.width / 2);
    } else {
	x = (width / 2) + (overall.width / 2);
    }
*/
    x = (width / 2) - (overall.width / 2);

    XClearArea(dpy, win, 10, y - ascent,
	width - 20, ascent + descent, False);

    if (strlen(msg))
	XDrawString(dpy, win, gc_bigtext, x,  y, msg, strlen((char *)msg));

    return;
}




/*
 * Allocate and open a pty.  Return the file descriptor (or -1 in case
 * of failure).  Stuff the name of the pty into the provided buffer.
 *
 * This routine is reentrant in case the pty gets screwed up and we
 * need to come back through for another.
 */
int
open_pty(pty_name)
    char *pty_name;
{
#define PTYCHAR1        "pqrstuvwxyz"
#define PTYCHAR2        "0123456789abcdef"
    int pty_fd = -1;
    static int letter = 0, devindex = 0;

    strcpy(pty_name, "/dev/ptyXX");

    while(PTYCHAR1[letter]) {
        pty_name[8] = PTYCHAR1[letter];

        while (PTYCHAR2[devindex]) {
	    pty_name[9] = PTYCHAR2[devindex];
	    devindex++;
	    pty_fd = open(pty_name, O_RDWR);
	    if (pty_fd >= 0) {
		return(pty_fd);
	    }
        }
	devindex = 0;
	letter++;
    }
    return -1;
}
