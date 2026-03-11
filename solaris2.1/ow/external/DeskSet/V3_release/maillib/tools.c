/* @(#)tools.c	2.4 - 91/07/21 */

/* tools.c -- auxiliary functions */

#include <stdio.h>
#include <string.h>
#include "ck_strings.h"

/*
 * delete arpa RFC822 style information - () comments, <>, etc.
 *
 * implicitly assumes that processing makes the name get smaller,
 * never larger.
 */
char *
skin_arpa(oldname)
char *oldname;
{
	register int c;
	register char *in, *out;
	char *bufend;
	int gotlt, lastsp;
	int nesting;
	char *newname;
	int extra;

	if (oldname == NULL) {
		return(NULL);
	}


	/* count comma's; we may need up to one extra space per comma... */
	extra = 1;
	in = oldname;
	for(;;) {
		in = strchr(in, ',');

		if (!in) break;

		if (*++in != ' ' && *in != '\t') extra++;
	}

	newname = ck_malloc(strlen(oldname) + extra);


	if (strchr(oldname, '(') == NULL && strchr(oldname, '<') == NULL &&
		strchr(oldname, ' ') == NULL)
	{
		strcpy(newname, oldname);
		return(newname);
	}



	gotlt = 0;
	lastsp = 0;
	bufend = newname;
	for (in = oldname, out = bufend; c = *in++; ) {
		switch (c) {
		case '(':
			/*
			 * Start of a "comment".
			 * Ignore it.
			 */
			nesting = 1;
			while ((c = *in) != 0) {
				in++;
				switch (c) {
				case '\\':
					if (*in == 0)
						goto outcm;
					in++;
					break;
				case '(':
					nesting++;
					break;

				case ')':
					--nesting;
					break;
				}

				if (nesting <= 0)
					break;
			}
		outcm:
			lastsp = 0;
			break;

		case '"':
			/*
			 * Start of a "quoted-string".
			 * Copy it in its entirety.
			 */

			if (lastsp) {
				*out++ = ' ';
				lastsp = 0;
			}

			while ((c = *in) != 0) {
				in++;
				switch (c) {
				case '\\':
					if ((c = *in) == 0)
						goto outqs;
					in++;
					break;
				case '"':
					goto outqs;
				}
				*out++ = c;
			}
		outqs:
			lastsp = 0;
			break;

		case ' ':
		case '\t':
			lastsp = 1;
			break;

		case ',':
			*out++ = ',';
			bufend = out;
			lastsp = 1;
			break;

		case '<':
			out = bufend;
			gotlt++;
			if (out == newname)
				lastsp = 0;
			else
				lastsp = 1;
			break;

		case '>':
			if (gotlt) {
				gotlt = 0;
				while (*in != ',' && *in != '<' && *in != 0)
					in++;
				if (*in == 0 )
					goto done;
				if (*in == '<')
					*out++ = ',';
				else
					*out++ = *in++;
				lastsp = 1;
				bufend = out;
				break;
			}

			/* Fall into . . . */

		default:
			if (lastsp) {
				lastsp = 0;
				*out++ = ' ';
			}
			*out++ = c;
			break;
		}
	}
done:
	*out = 0;

#ifdef DEBUG
	if( out - newname >= strlen(oldname) + extra) {
		printf( "skin_arpa: blown buffer\n" );
		abort();
	}
#endif DEBUG

	return(newname);
}

