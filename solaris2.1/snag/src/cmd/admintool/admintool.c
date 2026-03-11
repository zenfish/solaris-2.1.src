/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)admintool.c	1.11	92/07/12 SMI"

/*
 * admintool.c - Umbrella program for Sun administration tools.  This
 * program merely executes the object class display method, which knows
 * how to find the other administration classes which are available under
 * this umbrella.
 *
 * December 10, 1991	jparker
 * Added logic to dispatch to tty_hostmanager
 *	Tests for argv[1],argv[2] == "-d tty"
 *	Calls listclasspath, which looks for tty.display
 *		(Change the name below)
 *	Runs the method
 * To Test
 *	Copy ~jparker/....system/tty_ui/listclasspath to /usr/snadm/object
 *	define /usr/snadm/system/tty.display
 *	Run # ./admintool -tty
 * TODO: we need to integrate w/ existing method: listclasspath needs to
 *	accept no args as a sign to look for admintool.display?
 *	Or teach admintool_stubs.c to pass extra parameter
 *
 * January 24, 1992	Paul Sawyer
 * Change error handling for adm_perf_method to print both formatted
 * and unformatted error text. In the case of the openwin libraries
 * being in an unusual place, information useful to the user comes
 * back in both formatted and unformatted error text.
 *
 * July 1992 Chuck Kollars
 * Backed out `xhost ...` command here, then re-implemented fix for
 * 1073056 elsewhere another way.  Fix needed to be per-user rather
 * than per-host, else it was viewed as "opening a security hole".
 */
 
#include <stdio.h>
#include <stdlib.h>
#include <sys/utsname.h>
#include <admin/adm_fw.h>
#include "disp_env.h"

#define	ARGFMT	"arg%d"
#define	DISPLAY_ARG	"-display"
#define	DISPLAY_VAR	"DISPLAY"
#define	DISPLAY_NUM	":0"
#define AUTH_ARG	"-XAUTHORITY="
#define	START_ERR	"%s: could not start display method for this reason: \n%s\n"
#define	OBJECT_CLASS	"object"

#define DISPLAY_METHOD	"admintool.display"


main(int argc, char *argv[])
{
	int i;
	Adm_data *ihp, *ohp;
	Adm_error *ehp;
	int display_set = 0;
	char buff[1024], workbuffer[1024];
#define dispname workbuffer
	char *cp;
	struct utsname ut;

	/*
	 * Grab the local hostname in case we need it for anything
	 * (such as default display name or manipulating magic cookies).
	 */
	if (uname(&ut) == -1) {
		perror(argv[0]);
		exit(1);
	}

	/*
	 * Start by passing along whatever command-line arguments there are.
	 * We let the real GUI code interpret them.  We take advantage of
	 * framework feature which passes along formatted args in order on the
	 * command line as well.
	 */
	ihp = adm_args_newh();
	for (i = 1; i < argc; ++i) {
		sprintf(buff, ARGFMT, i);
		adm_args_puta(ihp, buff, ADM_STRING,
			      strlen(argv[i]), argv[i]);
		if (!strcmp(argv[i], DISPLAY_ARG))
			display_set = 1;
	}
	
	/*
	 * If no display was set on the command line, try to grab one from the
	 * user's environment. If that fails, fall back to local host, 
	 * display 0.
	 */
	if (!display_set) {
		sprintf(buff, ARGFMT, i++);
		adm_args_puta(ihp, buff, ADM_STRING,
			      strlen(DISPLAY_ARG), DISPLAY_ARG);
		if ((cp = getenv(DISPLAY_VAR)) == NULL) {
			strcpy(dispname, ut.nodename);
			strcat(dispname, DISPLAY_NUM);
			cp = dispname;
		}
		sprintf(buff, ARGFMT, i++);
		adm_args_puta(ihp, buff, ADM_STRING,
			      strlen(cp), cp);
	}
	
	/*
	 * Get a pointer to the user's X server permissions 
	 * and pass that along.
	 * (If get_auth_path() can't figure out the right path
	 * it will return some harmless path value anyway.)
	 */
	strcpy(workbuffer, AUTH_ARG);
	strcat(workbuffer, get_auth_path());
	/*
	 * Pass the pointer along on the command line.
	 */
	sprintf(buff, ARGFMT, i++);
	adm_args_puta(ihp, buff, ADM_STRING,
		      strlen(workbuffer), workbuffer);
	/*
	 * to look into -- for the benefit of those users running
	 * SUN-DES-1 X-security, may need to execute `xhost +user@domain`
	 * According to answerbook format of commant is `xhost +username@`.
	 * Not clear whether we should always do this or only do it if
	 * the user is using SUN-DES-1 authentication.  Also not clear
	 * what to do if the user is "root".  
	 */

	/*
	 * Now run the method.  We check for both types of error messages,
	 * and print all that we find.
	 */
	if (adm_perf_method(DISPLAY_METHOD, ihp, &ohp, &ehp,
			    ADM_CLASS, OBJECT_CLASS, 
			    ADM_REP_TIMEOUT, (long) 0, (long) 0, 
			    ADM_ENDOPTS) != 
			ADM_SUCCESS) {
		/* fprintf(stderr, START_ERR, argv[0], 
		 *  (ehp->message == NULL ? ehp->unfmt_txt : ehp->message));
		 */
		fprintf (stderr, START_ERR, argv[0]);
		if (ehp->message != NULL)
		    fprintf (stderr, "%s\n", ehp->message);
		if (ehp->unfmt_txt != NULL)
		    fprintf (stderr, "%s\n", ehp->unfmt_txt);
		exit(2);
	}
	exit(0);
}
