/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)prtconf.c	1.5	92/01/16 SMI"	/* SVr4.0 1.7 */

#include	<stdio.h>
#include	<ctype.h>
#include	<sys/param.h>
#include	<sys/types.h>
#include	<sys/utsname.h>


extern void prtconf_devinfo();
struct utsname uts_buf;
long sysmem();

char	*progname;
char	*promdev = "/dev/openprom";
int	prominfo;
int	verbose;
int	noheader;
int	pseudodevs;
int	fbname;

static char *usage = "%s [ -v ] [ -p ] [ -F ] [ -P ] [ -f promdev ]\n";


main(int argc, char *argv[])
{
	long	ii;
	int	c;
	extern char *optarg;
	extern void setprogname();

	setprogname(argv[0]);
	while ((c = getopt(argc, argv, "vpPFf:")) != -1)  {
		switch (c)  {
		case 'v':
			++verbose;
			break;
		case 'p':
			++prominfo;
			break;
		case 'f':
			promdev = optarg;
			break;
		case  'F':
			++fbname;
			++noheader;
			break;
		case 'P':
			++pseudodevs;
			break;
		default:
			(void)fprintf(stderr, usage, progname);
			exit(1);
			/*NOTREACHED*/
		}
	}


	(void)uname (&uts_buf);

	if (fbname)
		exit(do_fbname());

	printf ("System Configuration:  Sun Microsystems  %s\n",
	    uts_buf.machine);

	if ((ii = sysmem ()) >= (1024 * 1024))
	    printf ("Memory size: %d Megabytes\n", ii / (1024 * 1024));
	else
	    printf ("Memory size: %d Kilobytes\n", ii / 1024);

	if (prominfo)  {
		printf ("System Peripherals (PROM Nodes):\n\n");
		if (do_prominfo() == 0)
			exit (0);
		fprintf(stderr, "%s: Defaulting to non-PROM mode...\n",
		    progname);
	}

	printf ("System Peripherals (Software Nodes):\n\n");

	(void)prtconf_devinfo();

     	exit (0);
} /* main */

static void
setprogname(name)
char *name;
{
	register char *p;
	extern char *strrchr();

	if (p = strrchr(name, '/'))
		progname = p + 1;
	else
		progname = name;
}

