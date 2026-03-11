#ifndef lint
static char sccsid[] = "@(#)token1.c 2.4 91/04/02 Copyr 1988 Sun Micro";
#endif
/* token1.c */

#include "token.h"
#include "util.h"
#include <string.h>


int
is_monday (h)
	Token h;
{
	char *temp=NULL;
	skip(h, NULL, white_space, true);
	temp = strncat(temp, &h->stop, 1);
	switch(h->stop) {
	  case 't':
		if (invalid_char(h, temp, 'u') || invalid_char(h, temp, 'e')) {
			free(temp);
			return(ERROR);
		}
		else {
			free(temp);
			return(true);
		}
	  default:
		return(false);
	}
}

int
is_tuesday (h)
	Token h;
{
	char *temp;

	temp = (char *) malloc(4);
	skip(h, NULL, white_space, true); 
	temp = strncat(temp, &h->stop, 1);
	switch(h->stop) {
	  case 't':
		if (invalid_char(h, temp, 'u') || invalid_char(h, temp, 'e')) {
			free(temp);
			return(ERROR);
		}
		else {
			free(temp);
			return(true);
		}
	  default:
		free(temp);
		return(false);
	}
}


int
is_wednesday (h)
	Token h;
{
	char *temp=NULL;
	skip(h, NULL, white_space, true);
	temp = strncat(temp, &h->stop, 1);
	switch(h->stop) {
	  case 't':
		if (invalid_char(h, temp, 'u') || invalid_char(h, temp, 'e')) {
			free(temp);
			return(ERROR);
		}
		else {
			free(temp);
			return(true);
		}
	  default:
		return(false);
	}
}


int
is_thursday (h)
	Token h;
{
	char *temp=NULL;
	skip(h, NULL, white_space, true);
	temp = strncat(temp, &h->stop, 1);
	switch(h->stop) {
	  case 't':
		if (invalid_char(h, temp, 'u') || invalid_char(h, temp, 'e')) {
			free(temp);
			return(ERROR);
		}
		else {
			free(temp);
			return(true);
		}
	  default:
		return(false);
	}
}

