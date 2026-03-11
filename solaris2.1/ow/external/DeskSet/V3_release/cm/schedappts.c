#ifndef lint
static  char sccsid[] = "@(#)schedappts.c 2.4 91/04/11 Copyr 1991 Sun Microsystems, Inc.";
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

/* 
 * Utility routines that don't involve window code,
 * mostly dealing with appts.  Shared between sched and edsched
 */

#include <stdio.h>
#include <pwd.h>
#include <ctype.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "sched.h"

#define lower(c) ((c) | 040)

char *wdaynames[] = {
	"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};
char *lwdaynames[] = {
	"Sunday", "Monday", "Tuesday", "Wednesday",
	"Thursday", "Friday", "Saturday"
};
char *monthnames[] = {
	"0", 
	"jan", "feb", "mar", "apr", "may", "jun",
	"jul", "aug", "sep", "oct", "nov", "dec"
};
char	*lmonthnames[]= {
		0,
		"January", "February", "March", "April",
		"May", "June", "July", "August",
		"September", "October", "November", "December",
};

static	char newline[] = "\n";
char	labelstr[80];
char	tmpname[50];

/* 
 * If flag, then use cm_getdate rather than parsetime
 */
struct appts *
getappts(filename, flag)
	char *filename;
{
	struct appts arr[MAXAPPTS];
	struct appts *ap = arr;
	struct appts *ans;
	FILE *fp;
	char *p;
	char line[1024];	/* one line */
	char msg[8096];		/* one msg */
	int seentime = 0, newappt = 0;
	int ln, lineno, tmp;

	fp = fopen(filename, "r");
	if (fp == NULL)
		return (NULL);
	if (debug)
		fprintf(stderr, "appts for %s\n", filename);
	msg[0] = 0;
	lineno = 0;
	/* 
	 * One appointment per line
	 */
	if (sepmode == SINGLEMODE) {
		while (fgets(line, sizeof(line), fp)) {
			lineno++;
			if (line[0] == '\n')
				continue;
			seentime = 0;
			if (!flag) {
				if ((p = index(line, ':')) && istime(p)) {
					ap->a_time1 = parsetime(line);
					ap->a_time2 = parsetime(p+1);
					ap->a_clock = getweekday(line);
					seentime = 1;
				}
			}
			else {
				tmp = scandate(line);
				if (tmp != -1) {
					seentime = 1;
					ap->a_time1 = MAXINT;
					ap->a_time2 = MAXINT;
					ap->a_clock = tmp;
					seentime = 1;
				}
			}
			if (!seentime) {
				/* 
				 * this is an attempt to keep
				 * untimed items together at
				 * the top.  Currently, no time
				 * implies no day
				 */
				ap->a_time1 = lineno-MAXAPPTS;
				ap->a_clock = NODAY;
			}
			if (debug) {
				fprintf(stderr, "\t******\n");
				fprintf(stderr, "\t%s", line);
			}
			ap->a_lnth = cm_strlen(line);
			ap->a_msg = (char *)malloc(ap->a_lnth + 1);
			cm_strcpy(ap->a_msg, line);
			ap++;
		}
	}
	/* 
	 * Seeing a blank line or a non-indented line starts a new item.
	 * Time is first time seen.
	 */
	else {			/* BLANKMODE or INDENTMODE */

		while (fgets(line, sizeof(line), fp)) {
			lineno++;
			if (sepmode == INDENTMODE)
				newappt = !isspace(line[0]);
			else
				newappt = (line[0] == '\n');
			if (newappt && msg[0]) {
				newappt = 0;
				if (debug) {
					fprintf(stderr, "\t******\n");
					fprintf(stderr, "\t%s", msg);
				}
				if (!seentime) {
					ap->a_time1 = lineno-MAXAPPTS;
					ap->a_clock = NODAY;
				}
				seentime = 0;
				ap->a_lnth = cm_strlen(msg);
				ap->a_msg = (char *)malloc(ap->a_lnth+1);
				cm_strcpy(ap->a_msg, msg);
				ap++;
				msg[0] = 0;
			}
			if (line[0] != '\n')
				cm_strcat(msg, line);
			if (!seentime) {
				p = index(line, ':');
				if (!flag && p && istime(p)) {
					seentime = 1;
					ap->a_time1 = parsetime(line);
					ap->a_time2 = parsetime(p+1);
					ap->a_clock = getweekday(line);
				} else
				if (flag && (tmp = scandate(line)) != -1) {
					seentime = 1;
					ap->a_time1 = MAXINT;
					ap->a_time2 = MAXINT;
					ap->a_clock = tmp;
				}
			}
		}
	}
	if (debug)
		fprintf(stderr, "\t******\n");
	if (msg[0]) {
		if (!seentime) {
			ap->a_time1 = lineno-MAXAPPTS;
			ap->a_clock = NODAY;
		}
		ap->a_lnth = cm_strlen(msg);
		ap->a_msg = (char *)malloc(ap->a_lnth+1);
		cm_strcpy(ap->a_msg, msg);
		ap++;
		if (debug) {
			fprintf(stderr, "\t%s", msg);
			fprintf(stderr, "\t******\n");
		}
	}
	fclose(fp);
	ln = (ap - arr + 1)*sizeof(struct appts);
	ans = (struct appts *)malloc(ln);

#ifdef SVR4
	memmove(ans, arr, ln);
#else
	bcopy(arr, ans, ln);
#endif "SVR4"

	ans[ap - arr].a_msg = NULL;
	if (debug)
		fprintf(stderr, "end of appts for %s\n", filename);
	return (ans);
}

freeappts(ap)
	struct appts *ap;
{
	struct appts *ap1;

	if (ap == NULL)
		return;
	for (ap1 = ap; ap1->a_msg; ap1++)
		free(ap1->a_msg);
	free(ap);
}

puttime(time, buf)
	char *buf;
{
	if (time > 24*60)
		sprintf(buf, "illegal time value");
	if (time == 0 || time == 24*60)
		sprintf(buf, "midnight");
	else if (time == 12*60)
		sprintf(buf, "noon");
	else if (time < 1*60)
		sprintf(buf, "12:%02d a.m.", time%60);
	else if (time < 12*60)
		sprintf(buf, "%2d:%02d a.m.", time/60, time%60);
	else if (time < 13*60)
		sprintf(buf, "12:%02d p.m.", time%60);
	else
		sprintf(buf, "%2d:%02d p.m.", (time-12*60)/60, time%60);
}

/* 
 * assumes p is pointing at colon
 */
istime(p)
	char *p;
{
	return (p && isdigit(*(p-1)) && isdigit(*(p+1)) && isdigit(*(p+2)));
}

getdir()
{
	struct passwd *pw;
	static	char buf[100];

	dir = (char *)getenv("SCHEDDIR");
	if (dir == NULL) {
		pw = getpwuid(getuid());
		if (pw == NULL) {
			fprintf(stderr,"edsched: can't find home directory\n");
			exit(1);
		}
		cm_strcpy(buf, pw->pw_dir);
		cm_strcat(buf, "/");
		cm_strcat(buf, DEFAULT_DIR);
		dir = buf;
	}
}

char *
makepath(m, d, y)
{
	static char buf[200];
	char	num[4];
	
	cm_strcpy(buf, dir);
	cm_strcat(buf, "/");
	sprintf(buf+cm_strlen(buf), "%d", y);
	cm_strcat(buf, "/");
	cm_strcat(buf, monthnames[m]);
	cm_strcat(buf, "/");
	sprintf(num, "%d", d);
	cm_strcat(buf, num);
	return (buf);
}

/* 
 * take union of ap1 and values of ap2 with a_wday == wd
 * free ap1 and return union.
 */
struct appts *
unionweek(ap1, ap2, wd, lnp)
	struct appts *ap1, *ap2;
	int	*lnp;
{
	struct	appts	*ap, *ans, *ans1;
	register	struct	appts	*ap3;
	struct	tm	*tm;
	int	ln1, ln2;
	
	ln1 = ln2 = 0;
	for (ap = ap1, ln1 = 0; ap && ap->a_msg; ap++, ln1++)
		continue;
	for (ap = ap2, ln2 = 0; ap && ap->a_msg; ap++) {
		tm = localtime(&ap->a_clock);
		if (tm->tm_wday == wd || ap->a_clock == NODAY)
			ln2++;
	}
	ans = (struct appts *)malloc((ln1 + ln2 + 1)*sizeof(struct appts));

#ifdef SVR4
	memmove(ans, ap1, ln1*sizeof(struct appts));
#else
	bcopy(ap1, ans, ln1*sizeof(struct appts));
#endif "SVR4"

	ans1 = ans;
	ans1 += ln1;
	for (ap = ap2; ap && ap->a_msg; ap++) {
		tm = localtime(&ap->a_clock);
		if (tm->tm_wday == wd || ap->a_clock == NODAY) {
			for (ap3 = ans; ap3 < ans1; ap3++) {
				if (ap3->a_msg && ap3->a_msg[0] == '#'
				    && strcmp(ap3->a_msg+1, ap->a_msg) == 0)
					goto next;
			}
			*ans1 = *ap;
			ans1->a_msg = (char *)malloc(ap->a_lnth+1);
			cm_strcpy(ans1->a_msg, ap->a_msg);
			ans1++;
		  next:;
		}
	}
	ans1->a_msg = NULL;
	free(ap1);		/* don't call freeappts */
	*lnp = ln1 + ln2;
	return (ans);
}

struct appts *
unionyear(ap1, ap2, d, m, lnp)
	struct appts *ap1, *ap2;
	int	*lnp;
{
	struct	appts	*ap, *ans, *ans1;
	struct	tm	*tm;
	int	ln1, ln2;
	
	ln1 = ln2 = 0;
	for (ap = ap1, ln1 = 0; ap && ap->a_msg; ap++, ln1++)
		continue;
	for (ap = ap2, ln2 = 0; ap && ap->a_msg; ap++) {
		tm = localtime(&ap->a_clock);
		if (tm->tm_mday == d && tm->tm_mon+1 == m)
			ln2++;
	}
	ans = (struct appts *)malloc((ln1 + ln2 + 1)*sizeof(struct appts));

#ifdef SVR4
	memmove(ans, ap1, ln1*sizeof(struct appts));
#else
	bcopy(ap1, ans, ln1*sizeof(struct appts));
#endif "SVR4"

	ans1 = ans;
	ans1 += ln1;
	for (ap = ap2; ap && ap->a_msg; ap++) {
		tm = localtime(&ap->a_clock);
		if (tm->tm_mday == d && tm->tm_mon+1 == m) {
			*ans1 = *ap;
			ans1->a_msg = (char *)malloc(ap->a_lnth+1);
			cm_strcpy(ans1->a_msg, ap->a_msg);
			ans1++;
		}
	}
	ans1->a_msg = NULL;
	free(ap1);
	*lnp = ln1 + ln2;
	return (ans);
}


char *
tmpify(name)
	char	*name;
{
	static	char buf[200];
	int	len;
	
	len = cm_strlen(name);
	cm_strcpy(buf, name);
	cm_strcat(buf, "..");
	sprintf(buf + len, "%d", getpid());
	return (buf);
}

updatelabel()
{
	if (numdirs)
		sprintf(labelstr, "%s, %s %s %d, %d", curmenuname,
		    lwdaynames[wdy], lmonthnames[mnth], dy, yr);
	else
		sprintf(labelstr, "%s %s %d, %d", lwdaynames[wdy],
		    lmonthnames[mnth],	dy, yr);
}

/* 
 * Get weekly meetings
 */
getweekly()
{
	char	buf[200];
	int	ln;
	struct	appts *ap;

	if (weeklymeetings)
		freeappts(weeklymeetings);
	cm_strcpy(buf, dir);
	cm_strcat(buf, "/periodic");
	statweekly(buf);
	weeklymeetings = getappts(buf, 0);
	for (ap = weeklymeetings, ln = 0; ap && ap->a_msg; ap++, ln++)
		continue;
	qsort(weeklymeetings, ln, sizeof(struct appts), cmp2);
}

getyearly()
{
	char	buf[200];
	int	ln;
	struct	appts *ap;

	if (yearlymeetings)
		freeappts(yearlymeetings);
	cm_strcpy(buf, dir);
	cm_strcat(buf, "/yearly");
	statyearly(buf);
	yearlymeetings = getappts(buf, 1);
	for (ap = yearlymeetings, ln = 0; ap && ap->a_msg; ap++, ln++)
		continue;
	qsort(yearlymeetings, ln, sizeof(struct appts), cmp2);
}

#undef min

/* 
 * return time represented by p
 */
parsetime(p)
	register char *p;
{
	register char *q;
	char *colon;
	int	hr, min, ans;
	char	c, *lim;
    
	lim = p;
	colon = p = index(p, ':');
	if (p == NULL)
		return (MAXINT);
	if (!istime(p))
		return (MAXINT);
	*p = 0;
	q = p;
	do
		p--;
	while (isdigit(*p) && p >= lim);
	hr = atoi(p+1);
	p = q+1;
	do
		q++;
	while (isdigit(*q));
	c = *q;
	*q = 0;
	min = atoi(p);
	*q = c;
	ans = 60*hr + min;
	/*
	 * no ambiguity in 13:00 or in 0:30
	 */
	if (ans >= 13*60 || ans < 60)
		goto addit;
	/* 
	 * check for 'am' or 'pm'
	 */
	while (isspace(*q))
		q++;
	if (*q != 'A' && *q != 'a' && *q != 'P' && *q != 'p')
		goto notag;
	c = *q;
	q++;
	if (*q == '.')
		q++;
	while (isspace(*q))
		q++;
	if (*q != 'M' && *q != 'm')
		goto notag;
	/*
	 * If get here, then was qualified
	 * If pm, time needs to have 12*60 added except things like 12:30 pm
	 */
	if (c == 'p' || c == 'P') {
		if (ans < 12*60)
			ans += 12*60;
	/* 
	 * If am, time needs no modification except things like 12:05 am
	 */
	} else {
		if (ans >= 12*60)
			ans -=60;
	}
	goto addit;
	/* 
	 * wasn't qualified, so check against workday
	 */
notag:
	if (ans < 12*60 &&((workday < 12*60 && ans < workday)
	    || (workday > 12*60 && ans > workday - 12*60)))
		ans += 12*60;
addit:
	*colon = ':';
	return (ans);
}


/* 
 * check a string for a weekday, and a clock value that has
 * correct value of wday 
 */
getweekday(p)
	char *p;
{
	register char q;
	
	while (q = *p++) {
		switch(lower(q)) {
		case 'f':
			if (lower(*p) == 'r' && lower(*(p+1)) == 'i'
			    && match(p+2, "day"))
				return(FRIDAY);
			break;
		case 'm':
			if (lower(*p) == 'o' && lower(*(p+1)) == 'n'
			    && match(p+2, "day"))
				return(MONDAY);
			break;
		case 's':
			if (lower(*p) == 'a' && lower(*(p+1)) == 't'
			    && match(p+2, "urday"))
				return(SATURDAY);
			else if (lower(*p) == 'u' && lower(*(p+1)) == 'n'
			    && match(p+2, "day"))
				return(SUNDAY);
			break;
		case 't':
			if (lower(*p) == 'u' && lower(*(p+1)) == 'e'
			    && match(p+2, "sday"))
				return(TUESDAY);
			else if (lower(*p) == 'h' && lower(*(p+1)) == 'u'
			    && match(p+2, "rsday"))
				return(THURSDAY);
			break;
		case 'w':
			if (lower(*p) == 'e' && lower(*(p+1)) == 'd'
			    && match(p+2, "nesday"))
				return(WEDNESDAY);
			break;
		}
	}
	return (NODAY);
}

/* returns true if p is a substring of q */
match(p, q)
	register char *p, *q;
{
	while (*q && isalnum(*p)) {
		if (lower(*p) != *q++)
			return(0);
		p++;
	}
	return(1);
}

cmp(p1, p2)
	struct appts *p1, *p2;
{
	/* times can be negative, so can't compare by subtracting */
	if (p1->a_time1 > p2->a_time1)
		return (1);
	else if (p1->a_time1 < p2->a_time1)
		return (-1);
	else
		return (0);		
}

cmp2(p1, p2)
	struct appts *p1, *p2;
{
	if (p1->a_clock != p2->a_clock)
		return (p1->a_clock - p2->a_clock);
	else
		return (cmp(p1, p2));
}

scandate(line)
	char	*line;
{
	int	x;
	register	char	*p, *r, c;
	
	while (isspace(*line))
		line++;
	while (*line) {
		p = line;
		while(*p && !isspace(*p) && *p != '/')
			p++;
		while(*p && isspace(*p) || *p == '/')
			p++;
		r = p;
		while(*p && isalnum(*p))
			p++;
		c = *p;
		*p = 0;
		x = cm_getdate(line, NULL);
		*p = c;
		if (x != -1)
			return(x);
		line = r;
	}
	return (-1);
}

