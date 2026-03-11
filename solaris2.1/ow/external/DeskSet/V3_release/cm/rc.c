#ifndef lint
static  char sccsid[] = "@(#)rc.c 2.3 91/07/09 Copyr 1989 Sun Micro";
#endif

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
	Sun considers its source code as an unpublished, proprietary
	trade secret, and it is available only under strict license
	provisions.  This copyright notice is placed here only to protect
	Sun in the event the source is deemed a published work.  Dissassembly,
	decompilation, or other means of reducing the object code to human
	readable form is prohibited by the license agreement under which
	this code is provided to the user or company in possession of this
	copy.

	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
	Government is subject to restrictions as set forth in subparagraph 
	(c)(1)(ii) of the Rights in Technical Data and Computer Software 
	clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
	NASA FAR Supplement. */

#include <stdio.h>
#include <pwd.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "sched.h"

char *
getmenuname()
{
}
char *
getdirname()
{
}
setfontstr()
{
}

setdirname()
{
}

setmenuname()
{
}


readrc()
{
	struct	passwd *pw;
	char	buf[100];
	char	line[200];		/* one line */
	char	*p, *q, *r, *s;
	int	n, no;
	FILE	*fp;
	int	ndir = 0;
	
	pw = getpwuid(getuid());
	if (pw == NULL) {
		fprintf(stderr,"sched: can't find home directory\n");
		exit(1);
	}
	cm_strcpy(buf, pw->pw_dir);
	cm_strcat(buf, "/");
	cm_strcat(buf, ".schedrc");
	fp = fopen(buf, "r");
	if (fp == NULL)
		return;
	while (fgets(line, sizeof(line), fp)) {
		if (line[0] == '#' || line[0] == '\n')
			continue;
		if (strncmp(line, "set", 3) != 0) {
			fprintf(stderr, "sched: Can't parse\n");
			fprintf(stderr, "\t%s", line);
			continue;
		}
		p = line+3;
		while (isspace(*p))
			p++;
		q = p;
		while(isalpha(*p))
			p++;
		n = p - q;
		if (strncmp(q, "no", 2) == 0) {
			q +=2;
			n -=2;
			no = 1;
		} else
			no = 0;
		if (strncmp(q, "after", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			postrange = atoi(q+1);
		} else if (strncmp(q, "before", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			prerange = atoi(q+1);
		}
		else if (strncmp(q, "chart", n) == 0)
			displayon = !no;
		else if (strncmp(q, "chartmode", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			if ((p = index(q, '\n')) != 0)
				*p = 0;
			if (strcmp(q+1, "split") == 0)
				chartmode = 0;
			else if (strcmp(q+1, "append") == 0)
				chartmode = 1;
			else {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
		}
		else if (strncmp(q, "chartbegin", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			chartbegin = atoi(q+1);
		}
		else if (strncmp(q, "chartend", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			chartend = atoi(q+1);
		}
		else if (strncmp(q, "mode", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			if ((p = index(q, '\n')) != 0)
				*p = 0;
			if (strcmp(q+1, "indent") == 0)
				sepmode = INDENTMODE;
			else if (strcmp(q+1, "blank") == 0)
				sepmode = BLANKMODE;
			else if (strcmp(q+1, "single") == 0)
				sepmode = SINGLEMODE;
			else {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
		} else if (strncmp(q, "height", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			winheight = atoi(q+1);
		} else if (strncmp(q, "dirs", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			if ((r = index(q, ',')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			*r = 0;
			s = (char *)ckalloc(r - q + 1);
			cm_strcpy(s, q+1);
			setmenuname(ndir, s);
			q = index(r+1, '\n');
			*q = 0;
			s = (char *)ckalloc(q - r + 1);
			cm_strcpy(s, r+1);
			setdirname(ndir, s);
			if (ndir == 0) {
				curmenuname = getmenuname(0);
				dir = getdirname(0);
			}
			ndir++;
		} else if (strncmp(q, "interval", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			freq = atoi(q+1);
		} else if (strncmp(q, "font", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			if ((p = index(q, '\n')) != 0)
				*p = 0;
			setfontstr(q+1);
		} else if (strncmp(q, "workday", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			q++;
			p = index(q, ':');
			if (p == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
			}
			n = atoi(p+1);
			workday = 60*atoi(q) + n;
		} else if (strncmp(q, "autoopen", n) == 0)
			autoopen = !no;
		else if (strncmp(q, "beep", n) == 0)
			beepon = !no;
		else if (strncmp(q, "flash", n) == 0)
			flashon = !no;
		else if (strncmp(q, "beeps", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			beeps = atoi(q+1);
		}
		else if (strncmp(q, "print", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			printfilt = (char *)ckalloc(cm_strlen(q+1)+1);
			if (*(q+1) == '"') {
				q++;
				if (p = rindex(q+1, '"'))
					*p = 0;
			}
			if (*(q+1) == '\'') {
				q++;
				if (p = rindex(q+1, '\''))
					*p = 0;
			}
			cm_strcpy(printfilt, q+1);
			/*
			 * XXX should erase newline when at time
			 * of initial fgets
			 */
			if ((p = index(printfilt, '\n')) != 0)
				*p = 0;
		}
		else if (strncmp(q, "printall", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			printallfilt = (char *)ckalloc(cm_strlen(q+1)+1);
			if (*(q+1) == '"') {
				q++;
				if (p = rindex(q+1, '"'))
					*p = 0;
			}
			if (*(q+1) == '\'') {
				q++;
				if (p = rindex(q+1, '\''))
					*p = 0;
			}
			cm_strcpy(printallfilt, q+1);
		}
		else if (strncmp(q, "weekstoprint", n) == 0) {
			if ((q = index(p, '=')) == NULL) {
				fprintf(stderr, "sched: Can't parse\n");
				fprintf(stderr, "\t%s", line);
				continue;
			}
			weekstoprint = atoi(q+1);
		}
		else {
			fprintf(stderr, "sched: Can't parse\n");
			fprintf(stderr, "\t%s", line);
			continue;
		}
	}
	numdirs = ndir;
	fclose(fp);
}

