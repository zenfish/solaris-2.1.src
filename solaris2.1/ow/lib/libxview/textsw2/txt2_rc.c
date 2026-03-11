#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_rc.c 1.8 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_rc.c	-- routines to load .textswrc file
 * 
 * This is used to read and parse the file `.textswrc', which lives in the
 * user's home directory. A sample file is as follows:
 * 
 * KEY_TOP(2) FILTER insert_brackets { }
 * 
 * F1 FILTER echo "Got key F1 from textswrc"
 * 
 * F8 FILTER echo "Got key F8"
 * 
 * F9 FILTER echo 'echo "Got key F9"'
 * 
 * F12 FILTER echo 'echo "got F12"'
 * 
 * KEY_LEFT(1) FILTER echo 'echo "Got key F11"'
 * 
 * Note that this code is stolen from the txt_filter.c file in the original
 * implementation. This provides identical parse logic, although not the
 * structure of the rewrite in general.
 */

#include <xview_private/txt2_impl.h>
#include <xview_private/tty2_actions.h>

#include <dirent.h>
#include <xview_private/filter.h>

/*
 * Parser of the .textswrc file at startup time
 */

extern STREAM  *xv_file_input_stream();
extern STREAM  *xv_filter_comments_stream();

Xv_private char *xv_getlogindir();

static short unsigned type_for_filter_rec();

/* (this should be static, but *textedit* declares this!) */
static int
match_in_table(to_match, table)	/* Modified from ucb/lpr/lpc.c */
    register char  *to_match;
    register char **table;
{
    register char  *p, *q;
    int             found, index, nmatches, longest;

    longest = nmatches = 0;
    found = index = -1;
    for (p = *table; p; p = *(++table)) {
	index++;
	for (q = to_match; *q == *p++; q++)
	    if (*q == 0)	/* exact match? */
		return (index);
	if (!*q) {		/* the to_match was a prefix */
	    if (q - to_match > longest) {
		longest = q - to_match;
		nmatches = 1;
		found = index;
	    } else if (q - to_match == longest)
		nmatches++;
	}
    }
    if (nmatches > 1)
	return (-1);
    return (found);
}

extern int
text_load_rc_file(textsw)
    Textob         *textsw;
{
    char           *base_name = ".textswrc", file_name[MAXNAMLEN], *login_dir;
    STREAM         *rc_stream = NULL;
    STREAM         *rc_wo_comments_stream = NULL;
    char            buffer[256];
    char          **p;
    int             i;
    short unsigned  type;
    short           event_code;
    int             result = 0;
    struct filter_rec **filters = NULL;

    /* printf("start parse of textswrc file\n"); */

    if ((login_dir = (char *) xv_getlogindir()) == NULL)
	return (1);
    (void) sprintf(file_name, "%s/%s", login_dir, base_name);
    if ((rc_stream = xv_file_input_stream(file_name, (FILE *) 0)) == NULL) {
	result = 2;
	goto Done;
    }
    if ((rc_wo_comments_stream = xv_filter_comments_stream(rc_stream))
	== NULL) {
	result = 3;
	goto Done;
    }
    if ((filters = xv_parse_filter_table(rc_wo_comments_stream, base_name)) == NULL) {
	result = 4;
	goto Done;
    }
    for (i = 0; filters[i]; i++) {

	if ((event_code = event_code_for_filter_rec(filters[i])) == -1) {
	    /* printf("bad event code for %s\n", filters[i] ); */
	    continue;
	}
	if ((type = type_for_filter_rec(filters[i])) == TEXTSW_NO_MAP) {
	    /* printf("bad type for %s\n", filters[i] ); */
	    continue;
	}
	/*
	 * printf("filter[%d] %s event_code %d is type %d\n", i, filters[i],
	 * event_code, type );
	 */
	/*
	 * this scheme is really brain dead. who ever thought of this filter
	 * junk for this project. now i decode the argv[] array into a char
	 * array, so i can do something useful with it..
	 */

	p = filters[i]->call;
	XV_BZERO(buffer, sizeof(buffer));

	while (*p != NULL) {
	    strcat(buffer, *p++);
	    strcat(buffer, " ");
	}

	txt2_table_remap_key(textsw, event_code, buffer, type);
    }
    /* printf("end of parse\n"); */
Done:
    if (rc_stream != NULL)
	stream_close(rc_stream);
    if (rc_wo_comments_stream != NULL)
	stream_close(rc_wo_comments_stream);
    if (filters != NULL)
	xv_free_filter_table(filters);
    return (result);
}

static char    *type_groups[] = {
    "FILTER", "SMART_FILTER", "MACRO", NULL
};

static short unsigned
type_for_filter_rec(rec)
    struct filter_rec *rec;
{
    int             count;

    count = match_in_table(rec->class, type_groups);

    switch (count) {
      case -1:
	return 0;
      case TEXTSW_TEXT_FILTER:
      case TEXTSW_TEXT_SMART_FILTER:
      case TEXTSW_TEXT_MACRO:
	return (count);
      default:
	return TEXTSW_NO_MAP;
    }
}

static char    *key_groups[] = {
    "KEY_LEFT", "KEY_TOP", "KEY_RIGHT", "KEY_BOTTOM",
    "L", "T", "F", "R", "B", NULL
};

static int
event_code_for_filter_rec(rec)
    struct filter_rec *rec;
{
    int             count;

    count = match_in_table(rec->key_name, key_groups);
    switch (count) {
      case -1:
	return (-1);
      case 0:
      case 4:
	return ((rec->key_num < 0 || rec->key_num > 15)
		? -1
		: KEY_LEFT(rec->key_num));
      case 1:
      case 5:
      case 6:
	return ((rec->key_num < 0 || rec->key_num > 15)
		? -1
		: KEY_TOP(rec->key_num));
      case 2:
      case 7:
	return ((rec->key_num < 0 || rec->key_num > 15)
		? -1
		: KEY_RIGHT(rec->key_num));
      case 3:
      case 8:
	return ((rec->key_num < 0 || rec->key_num > 1)
		? -1
		: KEY_BOTTOMLEFT + rec->key_num);
      default:
	/* LINT_IGNORE(ASSUME(0)); */
	return (-1);
    }
}
