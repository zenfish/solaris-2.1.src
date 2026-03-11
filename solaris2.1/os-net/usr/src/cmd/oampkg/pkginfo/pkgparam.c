/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)pkgparam.c	1.6	92/07/14 SMI"	/* SVr4.0  1.7.1.1	*/ 

/*  6-3-92	added newroot function */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <pkginfo.h>
#include <locale.h>

extern char	*optarg, *pkgfile;
extern int	optind, errno;

extern char	*pkgparam();
extern void	exit(),
		progerr();
extern int	getopt(),
		pkgnmchk(),
		pkghead();

#define ERRMESG	"unable to locate parameter information for \"%s\""
#define ERRFLT	"parsing error in parameter file"

char	*prog;

static char	*device = NULL;
static int	errflg = 0;
static int	vflag = 0;

extern char	*set_PKGpaths();
char		*install_root = NULL;

static void
usage()
{
	(void) fprintf(stderr, gettext("usage:\n\
\t%s [-v] [-d device] pkginst [param [param ...]]\n\
\t%s [-v] -f file [param [param ...]]\n"), prog, prog);
	exit(1);
}

main(argc, argv)
int argc;
char *argv[];
{
	char *value, *pkginst;
	char *param, parambuf[128];
	int c;

	(void) setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	prog = strrchr(argv[0], '/');
	if(!prog++)
		prog = argv[0];

	while ((c = getopt(argc,argv,"R:vd:f:?")) != EOF) {
		switch(c) {
		  case 'v':
			vflag++;
			break;

		  case 'f':
			/* -d could specify stream or mountable device */
			pkgfile = optarg;
			break;

		  case 'd':
			/* -d could specify stream or mountable device */
			device = optarg;
			break;

		  case 'R':
			install_root = optarg;
			break;

		  default:
		  case '?':
			usage();
		}
	}
	
	set_PKGpaths(install_root);

	if(pkgfile) {
		if(device)
			usage();
		pkginst = pkgfile;
	} else {
		if((optind+1) > argc)
			usage();

		if(pkghead(device))
			return(1); /* couldn't obtain info about device */
		pkginst = argv[optind++];
	}

	do {
		param = argv[optind];
		if(!param) {
			param = parambuf;
			*param = '\0';
		}
		value = pkgparam(pkginst, param);
		if(value == NULL) {
			if(errno == EFAULT) {
				progerr(gettext(ERRFLT));
				errflg++;
				break;
			} else if(errno != EINVAL) {
				/* some other error besides no value for this
				 * particular parameter
				 */
				progerr(gettext(ERRMESG), pkginst);
				errflg++;
				break;
			}
			if(!argv[optind])
				break;
			continue;
		}
		if(vflag) {
			(void) printf("%s='", param);
			while(*value) {
				if(*value == '\'') {
					(void) printf("'\"'\"'");
					value++;
				} else
					(void) putchar(*value++);
			}
			(void) printf("'\n");
		} else 
			(void) printf("%s\n", value);
		
	} while(!argv[optind] || (++optind < argc));
	(void) pkgparam(NULL, NULL); /* close open FDs so umount won't fail */

	(void) pkghead(NULL);
	return(errflg ? 1 : 0);
}
