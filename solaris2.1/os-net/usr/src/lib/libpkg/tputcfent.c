/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
#ident	"@(#)tputcfent.c	1.7	92/07/21 SMI"
		/* SVr4.0  1.7.1.1	*/ 

#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include "pkglocale.h"
	
extern char	*ctime();

void
tputcfent(ept, fp)
struct cfent *ept;
FILE *fp;
{
	int	count, status;
	char	*pt;
	struct pinfo *pinfo;

	if(ept->path == NULL)
		return;

	(void) fprintf(fp, pkggettext("Pathname: %s\n"), ept->path);
	(void) fprintf(fp, "Type: ");

	switch(ept->ftype) {
	  case 'f':
		(void) fputs( pkggettext("regular file\n"), fp);
		break;

	  case 'd':
		(void) fputs( pkggettext("directory\n"), fp);
		break;

	  case 'x':
		(void) fputs( pkggettext("exclusive directory\n"), fp);
		break;

	  case 'v':
		(void) fputs( pkggettext("volatile file\n"), fp);
		break;

	  case 'e':
		(void) fputs( pkggettext("editted file\n"), fp);
		break;

	  case 'p':
		(void) fputs( pkggettext("named pipe\n"), fp);
		break;

	  case 'i':
		(void) fputs( pkggettext("installation file\n"), fp);
		break;

	  case 'c':
	  case 'b':
		(void) fprintf(fp,  pkggettext("%s special device\n"), 
			(ept->ftype == 'b') ?  pkggettext("block") :
			       pkggettext("character"));
		(void) fprintf(fp,  pkggettext("Major device number: %d\n"), 
#ifdef SUNOS41
			ept->ainfo.xmajor);
#else
			ept->ainfo.major);
#endif
		(void) fprintf(fp,  pkggettext("Minor device number: %d\n"), 
#ifdef SUNOS41
			ept->ainfo.xminor);
#else
			ept->ainfo.minor);
#endif
		break;

	  case 'l':
		(void) fputs( pkggettext("linked file\n"), fp);
		pt = (ept->ainfo.local ? ept->ainfo.local :  (char *)pkggettext("(unknown)"));
		(void) fprintf(fp,  pkggettext("Source of link: %s\n"), pt);
		break;

	  case 's':
		(void) fputs( pkggettext("symbolic link\n"), fp);
		pt = (ept->ainfo.local ? ept->ainfo.local :  (char *)pkggettext("(unknown)"));
		(void) fprintf(fp,  pkggettext("Source of link: %s\n"), pt);
		break;

	  default:
		(void) fputs( pkggettext("unknown\n"), fp);
		break;
	}

	if(!strchr("lsin", ept->ftype)) {
		if(ept->ainfo.mode < 0)
			(void) fprintf(fp,  pkggettext("Expected mode: ?\n"));
		else
			(void) fprintf(fp,  pkggettext("Expected mode: %o\n"), 
				ept->ainfo.mode);
		(void) fprintf(fp,  pkggettext("Expected owner: %s\n"), ept->ainfo.owner);
		(void) fprintf(fp,  pkggettext("Expected group: %s\n"), ept->ainfo.group);
	}
	if(strchr("?infv", ept->ftype)) {
		(void) fprintf(fp,  pkggettext("Expected file size (bytes): %ld\n"), 
			ept->cinfo.size);
		(void) fprintf(fp,  pkggettext("Expected sum(1) of contents: %ld\n"), 
			ept->cinfo.cksum);
		(void) fprintf(fp,  pkggettext("Expected last modification: %s"), 
		  (ept->cinfo.modtime > 0) ?
		  ctime(&(ept->cinfo.modtime))+4 :  pkggettext("?\n"));
	}
	if(ept->ftype == 'i') {
		(void) fputc('\n', fp);
		return;
	}

	status = count = 0;
	if(pinfo = ept->pinfo) {
		(void) fprintf(fp,  pkggettext("Referenced by the following packages:\n\t"));
		while(pinfo) {
			/*
			 * Check for partially installed object.  Need
			 * to explicitly check for '!', because objects
			 * that are provided by a server will have a
			 * different status character.
			 */
			if(pinfo->status == '!')
				status++;
			(void) fprintf(fp, "%-15s", pinfo->pkg);
			if((++count % 5) == 0) {
				(void) fputc('\n', fp);
				(void) fputc('\t', fp);
				count = 0;
			}
			pinfo = pinfo->next;
		}
		(void) fputc('\n', fp);
	}
	(void) fprintf(fp,  pkggettext("Current status: %s\n"),
		status ? pkggettext("partially installed") :
			 pkggettext("installed"));
	(void) fputc('\n', fp);
}
