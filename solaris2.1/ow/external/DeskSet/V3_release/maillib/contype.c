#ident "@(#)contype.c	2.2 28 Jan 1992 Copyright 1987-1991 Sun Microsystems, Inc."

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

/* Handle top-level RFC-MIME Content-Type header field */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "headers.h"
#include "ck_strings.h"
#include "bool.h"

#define DEBUG_FLAG mt_debugging
extern int mt_debugging;
#include "debug.h"

static int co_read();
static int co_write();
static int co_copy();
static int co_concat();
static void co_destroy();
static char *co_find();
static void co_set();

struct __co_methods co_methods = {
	co_read,
	co_write,
	co_copy,
	co_concat,
	co_destroy,
	co_find,
	co_set,
};

extern char *skipwhite();
extern char *findchar();

char *
mempbrk(buf, bufend, brkset)
register char *buf;
register char *bufend;
register char *brkset;
{
	register char *p;

	while (buf < bufend)
	{
		for (p=brkset; *p != '\0' && *p != *buf; ++p)
			;
		if (*p != '\0')
			return(buf);
		buf++;
	}
	return(buf);
}

static char *
get_token(buf, bufend, brkset, quoted, token)
register char *buf;
register char *bufend;
char *brkset;
bool *quoted;
char **token;
{
	register int len;
	register char *end;

	buf = skipwhite (buf, bufend);
	if (buf >= bufend)
		return(buf);

	if (*buf != '"')
		*quoted = FALSE;
	else
	{
		buf++;
		*quoted = TRUE;
		brkset = "\"";
	}

	end = mempbrk (buf, bufend, brkset);
	if ((len = end - buf) <= 0)
		*token = NULL;
	else
	{
		*token = ck_malloc (len+1);
		strncpy (*token, buf, len);
		(*token)[len] = '\0';
	}
	
	if (end < bufend)
	{
		if (*end == '"')
			end++;
		if (isspace(*end))
			end = skipwhite (end, bufend);
	}
	return(end);
}

static int
co_read (ct, buf, bufend)
struct cotype *ct;
register char *buf;
register char *bufend;
{
	int len;
	int quoted;
	static char *brkset = "/; (";		/* don't change the order */
#ifdef	NEVER
	static char *brkset = "/; ()<>@,:\\[]";	/* don't change the order */
#endif	NEVER

	/* Initialize all fields in content-type */
	memset ((char *) ct, 0, sizeof (*ct));

	/* Get the type field which is required field! */
	buf = get_token(buf, bufend, brkset, &quoted, &ct->co_type);
	ct->co_tquoted = quoted;
	if (buf >= bufend)
		return(0);
	if (ct->co_type == NULL)
		return (-1);
	
	/* Get the subtype field */
	if (*buf == '/')
	{
		buf = get_token(++buf, bufend, &brkset[1], &quoted,
				&ct->co_subtype);
		ct->co_squoted = quoted;
		if (buf >= bufend)
			return(0);
	}
	
	/* Get all parameters into a single field.  ZZZ: we should provide
	 * a function to parse the parameters which maybe attribute-value
	 * pairs or just values.
	 */
	if (*buf == ';')
	{
		buf = get_token(++buf, bufend, &brkset[3], &quoted,
				&ct->co_parameter);
		ct->co_pquoted = quoted;
		if (buf >= bufend)
			return(0);
	}

	/* Get the comment field */
	if (*buf++ == '(')
	{
		/* Exclude the '(' and ')' from the comment field */
		bufend = findchar (')', buf, bufend);
		if ((len = bufend - buf) > 0)
		{
			ct->co_comment = ck_malloc (len+1);
			strncpy (ct->co_comment, buf, len);
			ct->co_comment[len] = '\0';
		}
	}
	return (0);
}

static int
put_token (quoted, token, func, arg)
int quoted;
char *token;
int (*func)();
void *arg;
{
	int	err;
	static char QUOTATION[] = { '"' };

	if (quoted)
	{
		if (err = (*func)(QUOTATION, 1, arg))
			return (err);
	}
	if (err = (*func)(token, strlen(token), arg))
		return (err);
	if (quoted)
	{
		if (err = (*func)(QUOTATION, 1, arg))
			return (err);
	}
	return (0);
}

static int
co_write (ct, func, arg)
struct cotype *ct;
int (*func)();
void *arg;
{
	int	err;

	/* The type field is mandatory according RFC-MIME. */
	if (ct->co_type == NULL)
		return (-1);
	if (err = put_token(ct->co_tquoted, ct->co_type, func, arg))
		return (err);

	if (ct->co_subtype)
	{
		if (err = (*func)("/", 1, arg))
			return (err);
		if (err = put_token(ct->co_squoted, ct->co_subtype, func, arg))
			return (err);
	}

	if (ct->co_parameter)
	{
		if (err = (*func)("; ", 2, arg))
				return (err);
		if (err = put_token(ct->co_pquoted,ct->co_parameter,func,arg))
			return (err);
	}

	/* the comment field should not include (), they will be added. */
	if (ct->co_comment)
	{
		/* ZZZ: if the previous token is not a quoted-string, an extra
		 * space character (from " (") is added.  But it does not hurt.
		 */
		if (err = (*func)(" (", 2, arg))
			return (err);
		if (err = (*func)(ct->co_comment, strlen(ct->co_comment), arg))
			return (err);
		if (err = (*func)(")", 1, arg))
			return (err);
	}

	return (err);
}

static int
co_copy (c1, c2)
struct cotype *c1;
struct cotype *c2;
{
	c1->co_type = ck_strdup (c2->co_type);
	c1->co_subtype = ck_strdup (c2->co_subtype);
	c1->co_parameter = ck_strdup (c2->co_parameter);
	c1->co_comment = ck_strdup (c2->co_comment);
	c1->co_tquoted = c2->co_tquoted;
	c1->co_squoted = c2->co_squoted;
	c1->co_pquoted = c2->co_pquoted;

	return (0);
}

static int
co_concat (src, len, dst)
char *src;
int len;
char *dst;
{
	strncat (dst, src, len);
	return (0);
}

static void
co_destroy (ct)
struct cotype *ct;
{
	ck_free (ct->co_type);		ct->co_type = NULL;
	ck_free (ct->co_subtype);	ct->co_subtype = NULL;
	ck_free (ct->co_parameter);	ct->co_parameter = NULL;
	ck_free (ct->co_comment);	ct->co_comment = NULL;
}

/* Get a value of an attribute in the content-type parameter which has
 * attribute-value pairs separated by semi-colon.
 */
static char *
co_find (ct, attr)
struct cotype *ct;
char *attr;
{
	int match;
	int status;
	char *token;
	register char *end;
	register char *param;

	if ((param = ct->co_parameter) == NULL)
		return (NULL);
	end = strchr (param, '\0');
	while (param < end)
	{
		/* get the attribute */
		param = get_token(param, end, "= ", &status, &token);
		if ((param >= end) || (token == NULL))
			break;

		match = strcasecmp(token, attr);
		ck_free(token);

		/* get the value */
		token = NULL;
		param = get_token(++param, end, "; ", &status, &token);
		if (token == NULL)
			break;

		/* if the attribute is matched, return the value */
		if (match == 0)
			return (token);
		param++;
		ck_free(token);
	}
	return (NULL);
}

/*
 * This function appends the attribute-value pair to the content type
 * haeader as parameter.  The value is always quoted.
 */
static void
co_set (ct, attr, value)
struct cotype *ct;
char *attr;
char *value;
{
	int	len;
	char	*end;
	char	*delimiter;

	if (value == NULL || *value == '\0')
		return;

	/* calculate the total length for the attr=value pair */
	len = strlen(attr) + strlen(value) + 4;

	if (ct->co_parameter && (ct->co_parameter[0] != '\0'))
	{
		/* append new attribute/value pair */
		if (ct->co_parameter[0] != '\0')
			delimiter = "; ";
		else
			delimiter = "";
		len += strlen(ct->co_parameter) + strlen(delimiter);
		ct->co_parameter = (char *) realloc(ct->co_parameter, len);
		end = strchr(ct->co_parameter, '\0');
	}
	else
	{
		/* set the first attribute/value pair */
		delimiter = "";
		end = ct->co_parameter = ck_malloc(len);
	}

	sprintf (end, "%s%s=\"%s\"", delimiter, attr, value);
	ct->co_pquoted = 0;
}
