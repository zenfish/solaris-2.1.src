/*
 *
 * tt_catgets.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Copied from SunOS 4.1.1 source
 *
 */
/* X/OPEN XPG2 messaging interfaces 
 *   dumb interfaces to real routines
 */
#include <stdio.h>
#include <locale.h>
#include <memory.h>
#include <string.h>
#include <malloc.h>
#include "tt_nl_types.h"
#include "tt_gettext.h"

#define	MAXCATS	10



extern char *_current_domain;

static char _cat2domain[MAXCATS][MAXDOMAIN];


char *
_tt_catgets(tt_nl_catd catd, int set_num, int msg_num, char *s)
{
	char str[MAXDOMAIN];
	char *res;

	if ((catd>=MAXCATS) || (_cat2domain[catd][0] == 0))
		return s;

	sprintf(str,"%d:%d", set_num, msg_num);
	res = _tt_dgettext(_cat2domain[catd], str); 
	
	if (strcmp(res, str) == 0) 
		return s;
	else
  		return res;
}

char *
_tt_catgetmsg(tt_nl_catd catd, int set_id, int msg_id, char *buf, int buflen) 
{
	strncpy (buf, _tt_catgets(catd, set_id, msg_id,
				  (char *)memset(buf,'\0',buflen)), 
		buflen-1);
	return (buf);
}

/* catopen() fakes up to MAXCATS simultaneous catalogue opens.
 * Note that the real stacking of catalogues is done in gettext, where
 * the domains are cached. This locale stacking allows
 * the (bad style) use of multi catalogues in applications.
 */


tt_nl_catd 
_tt_catopen(char *name, int /*oflag*/)
{	
	register int i;

	if (name == NULL)
		return((tt_nl_catd) -1);

 	if (_current_domain == NULL) {
                if ((_current_domain = (char *)malloc(MAXDOMAIN)) == NULL)
                        return ((tt_nl_catd) -1);
	}
	if (*name == '\0')
		*name = ' ';

	strcpy(_current_domain, name);

	/* first look for a re-open of same catalogue. */

	for (i=0; i<MAXCATS; i++)  {
		if (strcmp(_cat2domain[i], name) == 0)
			return((tt_nl_catd) i);
	}
	
	/* Now assign first free catd */

	for (i=0; i<MAXCATS; i++)  {
		if (_cat2domain[i][0] == 0) {
			strcpy(_cat2domain[i], name);
			return ((tt_nl_catd) i);
		}

	}

	*_current_domain = 0;
	return ((tt_nl_catd) -1);	
}


int 
_tt_catclose (tt_nl_catd catd) 
{
	if (catd >= MAXCATS)
		return -1;
	/* Invalidate currently open catalogue */
	if (strcmp(_cat2domain[catd],_current_domain) == 0)
		*_current_domain = 0;
	_cat2domain[catd][0] = 0;
	return 0;
}        
