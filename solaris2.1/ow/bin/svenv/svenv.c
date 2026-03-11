/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

static char sccsid[] = "@(#)svenv.c 23.6 91/07/16";

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>

/* constants */

#define STRSIZE 1000
#define SV_ATOM_NAME "_SUN_SUNVIEW_ENV"

/* variables */

char *progname;
Bool cshflag = False;

char *varnames[] = {
    "WINDOW_PARENT",
    "WMGR_ENV_PLACEHOLDER",
    "WINDOW_TTYPARMS",
};

/* functions */

char *get_property();
void print_environment();
void put_environment();
void usage();

/* main */

main(argc, argv)
    int argc;
    char **argv;
{
    int argp;
    Bool envflag = False;
    Bool execflag = False;
    Bool warn = False;
    char **command = (char **)0;
    char *displaystring = NULL;
    Display *dpy;
    char *propdata;

    progname = strrchr(argv[0],'/');
    if ( progname == NULL )
	progname = argv[0];
    else
	++progname;

    for ( argp=1; argp<argc; ++argp ) {
	if (0 == strcmp("-csh",argv[argp])) {
	    cshflag = True;
	    continue;
	}
	if (0 == strcmp("-display",argv[argp])) {
	    if ( ++argp >= argc )
		usage();
	    displaystring = argv[argp];
	    continue;
	}
	if (0 == strcmp("-env",argv[argp])) {
	    if (execflag)
		usage();
	    envflag = True;
	    continue;
	}
	if (0 == strcmp("-warn",argv[argp])) {
	    warn = True;
	    continue;
	}
	if (0 == strcmp("-exec",argv[argp])) {
	    if ( envflag || ++argp >= argc )
		usage();
	    command = &argv[argp];
	    execflag = True;
	    break;
	}
	usage();
    }

    /* Must specify either -env or -exec. */
    if ( !envflag && !execflag )
	usage();

    /* -csh is meaningful only with -env. */
    if ( cshflag && !envflag )
	usage();

    dpy = XOpenDisplay(displaystring);
    if ( dpy == (Display *)0 ) {
	fprintf(stderr,"%s: couldn't open display %s\n",
		progname, displaystring);
	exit(1);
	/*NOTREACHED*/
    }
    
    propdata = get_property(dpy);
    if ( propdata == NULL ) {
        if (warn) {
	    fprintf(stderr, "%s: cannot get SunView environment information for %s\n",
		    progname, displaystring);
	    fprintf(stderr, "You will not be able to run Sunview programs on this screen\n");
        }
	exit(0);
    }

    if (envflag) {
	print_environment(propdata);
    } else if (execflag) {
	put_environment(propdata);
	execvp(command[0],command);
	fprintf(stderr,"%s: can't execute %s\n", progname, command[0]);
	exit(1);
    }
    exit(0);
}


char *
get_property(dpy)
    Display *dpy;
{
    Atom svatom;
    int status;
    Atom acttype;
    int actformat;
    unsigned long nitems;
    unsigned long remainder;
    char *result;

    svatom = XInternAtom(dpy,SV_ATOM_NAME,False);

    status = XGetWindowProperty(dpy, DefaultRootWindow(dpy), svatom,
				0L, 100000L, False, XA_STRING,
				&acttype, &actformat, &nitems, &remainder,
				(unsigned char **) &result);

    if ( status != Success ||
	 acttype != XA_STRING ||
	 actformat != 8 )
	return NULL;

    return result;
}


void
print_environment(p)
    char *p;
{
    char buf[STRSIZE];
    int i;
    int numvars = sizeof(varnames)/sizeof(char *);

    if ( cshflag ) {
	for ( i=0; i<numvars; ++i ) {
	    printf("setenv %s '%s';\n", varnames[i], p);
	    p += strlen(p) + 1;
	}
    } else {
	fputs( "export", stdout );
	for ( i=0; i<numvars; ++i )
	    printf( " %s", varnames[i] );
	fputs( ";\n", stdout );
	for ( i=0; i<numvars; ++i ) {
	    printf("%s='%s';\n", varnames[i], p);
	    p += strlen(p) + 1;
	}
    }
}    

void
put_environment(p)
    char *p;
{
    char *buf;
    int i,l;

    for ( i=0; i< (sizeof(varnames)/sizeof(char *)); ++i ) {
	/*
	 * Add two for a trailing null and the intervening "=".
	 */
	l = strlen(varnames[i]) + strlen(p) + 3;
	buf = (char *) malloc(l);
	if ( buf == NULL ) {
	    fprintf(stderr,"%s: can't allocate string space\n",progname);
	    exit(1);
	}
	sprintf(buf,"%s=%s",varnames[i],p);
	putenv(buf);
	p += strlen(p) + 1;
    }
}


void
usage()
{
    fprintf(stderr,"usage: %s [-display dpy] [-warn] -env [-csh]\n", progname);
    fprintf(stderr,"  or   %s [-display dpy] [-warn] -exec cmd args ...\n",progname);
    fprintf(stderr,"  Exactly one of -exec or -env must be supplied.\n");
    exit(1);
    /*NOTREACHED*/
}
