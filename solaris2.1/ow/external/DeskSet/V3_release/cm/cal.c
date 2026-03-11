#ifndef lint
static  char sccsid[] = "@(#)cal.c 2.8 91/07/17 Copyr 1991 Sun Microsystems, Inc.";
#endif 

/* cal.c */

#include	<stdio.h>
#include "gettext.h"

/* 
 * Modified code from cal(1)
 */
static char  *dayw = NULL;
static	char	string[432];
static	char	*lines[9];
extern	char	*months[];

/* flags for cal */
#define WEEKDAY	1
#define MONTHLN	2

char **
getcal(month, year)
{
	register i, j;
	static	char buf[20];

	/* STRING_EXTRACTION cm.messages : Days of the week abbreviations from Sunday to Saturday.
	 */
	dayw = MGET(" S  M  T  W  T  F  S");

	sprintf(buf, "%s", months[month]);
	lines[0] = buf;
	lines[1] = (char *)dayw;
	memset (string, 0, sizeof(string));
	cal(month, year, string, 24, 0);
	for(i=0, j=2; i<6*24; i+=24, j++)
		pstr(string+i, 24, j);
	return (lines);
}

pstr(str, n, ind)
char *str;
{
	register i;
	register char *s;

	s = str;
	i = n;
	while(i--)
		if(*s++ == '\0')
			s[-1] = ' ';
	i = n+1;
	while(i--)
		if(*--s != ' ')
			break;
	s[1] = '\0';
	lines[ind] = str;
}

char	mon[] = {
	0,
	31, 29, 31, 30,
	31, 30, 31, 31,
	30, 31, 30, 31,
};

int
cal(m, y, p, w, flag)
char *p;
{
	register d, i;
	register char *s;

	s = p;
	d = cal_jan1(y);
	mon[2] = 29;
	mon[9] = 30;

	switch((cal_jan1(y+1)+7-d)%7) {

	/*
	 *	non-leap year
	 */
	case 1:
		mon[2] = 28;
		break;

	/*
	 *	1752
	 */
	default:
		mon[9] = 19;
		break;

	/*
	 *	leap year
	 */
	case 2:
		;
	}
	if (flag & MONTHLN)
		return(mon[m]);
	for(i=1; i<m; i++)
		d += mon[i];
	if (flag & WEEKDAY)
		return(d);
	d %= 7;

	s += 3*d;
	for(i=1; i<=mon[m]; i++) {
		if(i==3 && mon[m]==19) {
			i += 11;
			mon[m] += 11;
		}
		if(i > 9)
			*s = i/10+'0';
		s++;
		*s++ = i%10+'0';
		s++;
		if(++d == 7) {
			d = 0;
			s = p+w;
			p = s;
		}
	}
}

/*
 *	return day of the week
 *	for given day, month, yr
 *	Doesn't work for before 1752
 */

dayofweek(day, month, yr)
{
	return((cal(month, yr, string, 24, WEEKDAY) + day - 1) % 7);
}

monthln(month, yr)
{
	return((cal(month, yr, string, 24, MONTHLN)));
}

/*
 *	return day of the week
 *	of jan 1 of given year
 */

cal_jan1(yr)
{
	register y, d;

/*
 *	normal gregorian calendar
 *	one extra day per four years
 */

	y = yr;
	d = 4+y+(y+3)/4;

/*
 *	julian calendar
 *	regular gregorian
 *	less three days per 400
 */

	if(y > 1800) {
		d -= (y-1701)/100;
		d += (y-1601)/400;
	}

/*
 *	great calendar changeover instant
 */

	if(y > 1752)
		d += 3;

	return(d%7);
}

