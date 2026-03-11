/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
#ident	"@(#)pkgparam.c	1.6	92/07/14 SMI"       /* SVr4.0 1.1 */

/*   5-20-92   newroot support added  */

#include <stdio.h>
#include <limits.h>
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <pkginfo.h>
#include <pkglocs.h>

extern int	errno;
extern void	*calloc(), *realloc();
extern void	free();

#define VALSIZ	128
#define NEWLINE	'\n'
#define ESCAPE	'\\'

static char sepset[] =	":=\n";
static char qset[] = 	"'\"";

char *pkgdir = PKGLOC;
char *pkgfile = NULL;

char Adm_pkgloc[PATH_MAX]; /* added for newroot */
char Adm_pkgadm[PATH_MAX]; /* added for newroot */
char 		*get_PKGADM ();
char		*get_PKGLOC ();
void		set_PKGpaths();

char *
fpkgparam(fp, param)
FILE	*fp;
char	*param;
{
	char	ch, buffer[VALSIZ];
	char	*mempt, *copy;
	int	c, n, escape, begline, quoted;

	if(param == NULL) {
		errno = ENOENT;
		return(NULL);
	}

	mempt = NULL;

	for(;;) {
		copy = buffer;
		n = 0;
		while((c = getc(fp)) != EOF) {
			ch = (char) c;
			if(strchr(sepset, ch))
				break;
			if(++n < VALSIZ)
				*copy++ = ch;
		}
		if(c == EOF) {
			errno = EINVAL;
			return(NULL); /* no more entries left */
		} else if(c == NEWLINE)
			continue;
		*copy = '\0';
		if(buffer[0] == '#')
			copy = NULL;
		else {
			if(param[0] == '\0') {
				(void) strcpy(param, buffer);
				copy = buffer;
			} else if(strcmp(param, buffer))
				copy = NULL;
			else
				copy = buffer;
		}

		n = quoted = escape = 0;
		begline = 1;
		while((c = getc(fp)) != EOF) {
			ch = (char) c;
			if(begline && ((ch == ' ') || (ch == '\t')))
				continue; /* ignore leading white space */

			if(ch == NEWLINE) {
				if(!escape)
					break; /* end of entry */
				if(copy) {
					if(escape) {
						copy--; /* eat previous esc */
						n--;
					}
					*copy++ = NEWLINE;
				}
				escape = 0;
				begline = 1; /* new input line */
			} else {
				if(!escape && strchr(qset, ch)) {
					/* handle quotes */
					if(begline) {
						quoted++;
						begline = 0;
						continue;
					} else if(quoted) {
						quoted = 0;
						continue;
					}
				}
				if(ch == ESCAPE)
					escape++;
				else if(escape)
					escape = 0;
				if(copy) *copy++ = ch;
				begline = 0;
			}

			if(copy && ((++n % VALSIZ) == 0)) {
				if(mempt) {
					mempt = (char *) realloc(mempt, 
						(n+VALSIZ)*sizeof(char));
					if(!mempt)
						return(NULL);
				} else {
					mempt = calloc(2*VALSIZ, sizeof(char));
					if(!mempt)
						return(NULL);
					strncpy(mempt, buffer, n);
				}
				copy = &mempt[n];
			}
		}
		if(quoted) {
			if(mempt)
				(void) free(mempt);
			errno = EFAULT; /* missing closing quote */
			return(NULL);
		}
		if(copy) {
			*copy = '\0';
			break;
		}
		if(c == EOF) {
			errno = EINVAL; /* parameter not found */
			return(NULL);
		}
	}

	if(!mempt)
		mempt = strdup(buffer);
	else
		mempt = realloc(mempt, (strlen(mempt)+1)*sizeof(char));
	return(mempt);
}

char *
pkgparam(pkg, param)
char *pkg;
char *param;
{
	static char lastfname[PATH_MAX];
	static FILE *fp = (FILE *)0;
	char *pt, *copy, *value, line[128];

	if(!pkgdir)
		pkgdir = get_PKGLOC();

	if(!pkg) {
		/* request to close file */
		if(fp) {
			(void) fclose(fp);
			fp = (FILE *)0;
		}
		return(NULL);
	}

	if(!param) {
		errno = ENOENT;
		return(NULL);
	}

	if(pkgfile)
		(void) strcpy(line, pkgfile); /* filename was passed */
	else
		(void) sprintf(line, "%s/%s/pkginfo", pkgdir, pkg);

	if(fp && strcmp(line, lastfname)) {
		/* different filename implies need for different fp */
		(void) fclose(fp);
		fp = (FILE *)0;
	} 
	if(!fp) {
		(void) strcpy(lastfname, line);
		if((fp = fopen(lastfname, "r")) == NULL)
			return(NULL);
	}

	/* if parameter is a null string, then the user is requesting us
	 * to find the value of the next available parameter for this
	 * package and to copy the parameter name into the provided string;
	 * if it is not, then it is a request for a specified parameter, in
	 * which case we rewind the file to start search from beginning
	 */
	if(param[0]) {
		/* new parameter request, so reset file position */
		if(fseek(fp, 0L, 0))
			return(NULL);
	}

	if(pt = fpkgparam(fp, param)) {
		if(!strcmp(param, "ARCH") || !strcmp(param, "CATEGORY")) {
			/* remove all whitespace from value */
			value = copy = pt;
			while(*value) {
				if(!isspace(*value))
					*copy++ = *value;
				value++;
			}
			*copy = '\0';
		}
		return(pt);
	}
	return(NULL);
}
/*  This routine sets adm_pkgloc and adm_pkgadm which are the
    replacement location for PKGLOC and PKGADM.
*/

static void canonize_name();

void
set_PKGpaths(char *path)
{
	if (!path || (path[0] == 0)){
		(void) sprintf(Adm_pkgloc, "%s", PKGLOC);
		(void) sprintf(Adm_pkgadm, "%s", PKGADM);
	} else {
		(void) sprintf(Adm_pkgloc, "%s%s", path, PKGLOC);
		(void) sprintf(Adm_pkgadm, "%s%s", path, PKGADM);
	}
	canonize_name(Adm_pkgloc);
	canonize_name(Adm_pkgadm);
	pkgdir = Adm_pkgloc;
}
char
*get_PKGLOC()
{
	if (Adm_pkgloc[0] == NULL){
		(void) sprintf(Adm_pkgloc, "%s", PKGLOC);
		canonize_name(Adm_pkgloc);
	}
	return (Adm_pkgloc);
}
char
*get_PKGADM()
{
	if (Adm_pkgadm[0] == NULL){
		(void) sprintf(Adm_pkgadm, "%s", PKGADM);
		canonize_name(Adm_pkgadm);
	}
	return (Adm_pkgadm);
}


#define isdot(x)	((x[0]=='.')&&(!x[1]||(x[1]=='/')))
#define isdotdot(x)	((x[0]=='.')&&(x[1]=='.')&&(!x[2]||(x[2]=='/')))

static void
canonize_name(file)
char *file;
{
	char *pt, *last;
	int level;

	/* remove references such as './' and '../' and '//' */
	for(pt=file; *pt; ) {
		if(isdot(pt))
			(void) strcpy(pt, pt[1] ? pt+2 : pt+1);
		else if(isdotdot(pt)) {
			level = 0;
			last = pt;
			do {
				level++;
				last += 2;
				if(*last)
					last++;
			} while(isdotdot(last));
			--pt; /* point to previous '/' */
			while(level--) {
				if(pt <= file)
					return;
				while((*--pt != '/') && (pt > file))
					;
			}
			if(*pt == '/')
				pt++;
			(void) strcpy(pt, last);
		} else {
			while(*pt && (*pt != '/'))
				pt++;
			if(*pt == '/') {
				while(pt[1] == '/')
					(void) strcpy(pt, pt+1);
				pt++;
			}
		}
	}
	if((--pt > file) && (*pt == '/'))
		*pt = '\0';
}
