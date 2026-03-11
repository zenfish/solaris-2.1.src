/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)dofile.c	6.2"
#ident	"@(#)sccs:lib/comobj/dofile.c	6.6"
# include	"../../hdr/defines.h"
# include <dirent.h>

static int	nfiles;
char	had_dir;
char	had_standinp;

void
do_file(p,func)
register char *p;
int (*func)();
{
	extern char *Ffile;
	char str[FILESIZE];
	char ibuf[FILESIZE];
	char	dbuf[BUFSIZ];
	char	temp[16];
	FILE *iop;
	DIR	*dirf;
	struct dirent *dir[2];
	int	imatch(), stat();

	if (p[0] == '-') {
		had_standinp = 1;
		while (gets(ibuf) != NULL) {
			if (exists(ibuf) && (Statbuf.st_mode & S_IFMT) == S_IFDIR) {
				had_dir = 1;
				Ffile = ibuf;
				if((dirf = opendir(ibuf)) == NULL)
					return;
				dir[0] = readdir(dirf);   /* skip "."  */
				dir[0] = readdir(dirf);   /* skip ".."  */
				while(dir[0] = readdir(dirf)) {
					if(dir[0]->d_ino == 0) continue;
					sprintf(str,"%s/%s",ibuf,dir[0]->d_name);
					if(sccsfile(str)) {
						Ffile = str;
						(*func)(str);
						nfiles++;
					}
				}
				closedir(dirf);
			}
			else if (sccsfile(ibuf)) {
				Ffile = ibuf;
				(*func)(ibuf);
				nfiles++;
			}
		}
	}
	else if (exists(p) && (Statbuf.st_mode & S_IFMT) == S_IFDIR) {
		had_dir = 1;
		Ffile = p;
		if((dirf = opendir(p)) == NULL)
			return;
		dir[0] = readdir(dirf); /* skip "." */
		dir[0] = readdir(dirf); /* skip ".." */
		while(dir[0] = readdir(dirf)){
			if(dir[0]->d_ino == 0) continue;
			sprintf(str,"%s/%s",p,dir[0]->d_name);
			if(sccsfile(str)) {
				Ffile = str;
				(*func)(str);
				nfiles++;
			}
		}
		closedir(dirf);
	}
	else {
		Ffile = p;
		(*func)(p);
		nfiles++;
	}
}
