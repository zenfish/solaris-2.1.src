#ident "@(#)sls.c	1.2 91/07/06 LIBFOLIO SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <ctype.h>
#include <time.h>

/* form a "key" from the font name and host that will be encrypted along
 * with the rest of the password.  The purpose of this is to make sure
 * that the password corresponds to the correct machine.  We can afford
 * to lose information here if need be.
 */

_sls_make_encrypted_key(key, fname, host)
	char	*key;
	char	*fname;
	char	*host;
{
	int	i;
	
	for(i = 0; *fname; fname++) {
		if(isupper(*fname) || isdigit(*fname)) {
			i += *fname;
		} else if(islower(*fname)) {
			i += toupper(*fname);
		}
	}

	key[0] = i % 26 + 'A';
	
	for(i = 0; *host; host++) {
		if(isupper(*host) || isdigit(*host)) {
			i += *host;
		} else if(islower(*host)) {
			i += toupper(*host);
		}
	}
	
	key[1] = i % 26 + 'A';
	
	key[2] = '\0';
	
}

_sls_make_encrypted_date(month, day, year, date)
	char	*month;
	char	*day;
	char	*year;
	char	*date;
{
	strcpy(date, "0000000");
	switch(strlen(month)) {
	case 1:
		date[1] = month[0];
		break;
	case 2:
		date[0] = month[0];
		date[1] = month[1];
		break;
	default:
		/* illegal date */
		fprintf(stderr, "make_encrypted_date:  invalid month (%s)\n",
				month);
		exit(-1);
	}
	switch(strlen(day)) {
	case 1:
		date[2] = day[0];
		break;
	case 2:
		date[2] = day[0];
		date[3] = day[1];
		break;
	default:
		/* illegal date */
		fprintf(stderr, "make_encrypted_date:  invalid day (%s)\n",
				day);
		exit(-1);
	}
	switch(strlen(year)) {
	case 1:
		date[6] = year[0];
		break;
	case 2:
		date[5] = year[0];
		date[6] = year[1];
		break;
	case 3:
		date[4] = year[0];
		date[5] = year[1];
		date[6] = year[2];
		break;
	default:
		fprintf(stderr, "make_encrypted_date:  invalid year (%s)\n",
				year);
		exit(-1);
	}

}

_sls_get_unencrypted_date(date, month, day, year)
	char	*date;
	int		*month;
	int		*day;
	int		*year;
{
	char	c;

	c = date[7];
	date[7] = '\0';
	sscanf(&date[4], "%d", year);
	date[7] = c;
	c = date[2];
	date[2] = '\0';
	sscanf(date, "%d", month);
	date[2] = c;
	c = date[4];
	date[4] = '\0';
	sscanf(&date[2], "%d", day);
	date[4] = c;
}

_sls_is_expired(date, rest)
	char	*date;
	char	**rest;
{
	struct	tm	*tm;
	long	dummy;
	int	last_month;
	int	last_day;
	int	last_year;
	
	dummy = time(0);
	tm = localtime(&dummy);
	
	_sls_get_unencrypted_date(date, &last_month, &last_day, &last_year);
	*rest = &date[7];
	/* Note that tm->tm_mon is in [0,11], while last_month is [1-12] */
	last_month--;
	if(last_year < tm->tm_year ||
			(last_year == tm->tm_year && last_month < tm->tm_mon) ||
			(last_year == tm->tm_year && last_month == tm->tm_mon &&
			last_day < tm->tm_mday))
		return(1);
	else
		return(0);
	
}
