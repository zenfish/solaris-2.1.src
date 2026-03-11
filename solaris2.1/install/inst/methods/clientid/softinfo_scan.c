/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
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
        NASA FAR Supplement.
 */

#ident	 "@(#)softinfo_scan.c 1.4 91/08/30 SMI"



#include	<stdio.h>
#include	<limits.h>
#include	<string.h>
#include	<ctype.h>
#include	"softinfo_scan.h"
#include	"infofile.h"
#include	"wildcard.h"
#include	"field_parse.h"


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif


#define		ROOT_FIELDS	3
#define		ROOT_PKGID	0
#define		ROOT_SIZE	1
#define		ROOT_VERSION	2

/*
 * Prototypes for internal functions
 */
static char	*isolate_str(char *, char *, char *, int, int, int);


/*LINTLIBRARY*/

/*
 * This routine will process a description line from the softinfo file for
 * either USR_PATH or KVM_PATH. The format of that line is:
 *
 *	USR_PATH=<inst_arch>.<impl_arch>:/path
 *
 * This routine is passed everything to the right of the "="
 *
 * Steps involved:
 *
 *	1.  Decide if line is well-formed; return -1 if not
 *	2.  Check if architecture spec matches the requested architecture; if
 *	    not, return 0
 *	3.  Check if the output path area already has a path in it; if so
 *	    return -1
 *	4.  Make sure path specification begins with a "/"
 *	5.  Store path portion in out_path, return 0
 */

int
process_path(
	char		*entry,		/* Text of directory description */
	char		*inst_set_arch,	/* Instruction set architecture */
	char		*imp_arch,	/* Implementation architecture */
	char		*out_path,	/* Place to store directory name */
	int		wildcards)	/* TRUE if wildcard architectures OK */
{
	char		*path_part;	/* Pointer to pathname part of entry */

	/*
	 * Step 1.  Decide if line is well-formed; return -1 if not
	 */
	if (! wildcard(SOFTINFO_ENTRY_MATCH, entry)) {
		/*
		 * The line is in an incorrect form
		 */
		return (-1);
	}

	/*
	 * Step 2.  Check if architecture spec matches the requested
	 *	    architecture; if not, return 0
	 *
	 * Get pointer to string to right of ":" in softinfo entry, but only
	 * if the architecture is a match. If the architecture does not match,
	 * NULL is returned.
	 */
	path_part = softinfo_match(entry, inst_set_arch, imp_arch, wildcards);
	if (path_part == NULL)
		return (0);	/* Not a match for requested architecture */

	/*
	 * Step 3.  Check if the output path area already has a path in it;
	 *	    if so return -1
	 */
	if (out_path[0] != '\0') {
		return (-1);
	}

	/*
	 * Step 4.  Make sure path specification begins with a "/"
	 */
	if (*path_part != '/') {
		return (-1);
	}

	/*
	 * Step 5.  Store path portion in out_path, return 0
	 */
	strcpy(out_path, path_part);
	return (0);
}


/*
 * This routine will return the size of a root package from a"ROOT=" spec.
 * If the architecture does not match, we return SINFO_NO_MATCH (-1). If
 * the entry is ill-formed, we return SINFO_BAD_SPEC (-2). Otherwise, we
 * return the value of the size field.
 */
long
process_root_size(
	char		*entry,		/* Text of directory description */
	char		*inst_set_arch,	/* Instruction set architecture */
	char		*imp_arch)	/* Implementation architecture */
{
	char		*pkgspec;
	char		*root_fields[ROOT_FIELDS];	/* For field_parse */
	long		size;
	register char	*np;

	if (! wildcard(SOFTINFO_ROOT_MATCH, entry)) {
		return (SINFO_BAD_SPEC);	/* Ill-formed spec */
	}

	/*
	 * Get pointer past the architecture part
	 */
	pkgspec = softinfo_match(entry, inst_set_arch, imp_arch, TRUE);
	if (pkgspec == NULL) {		/* Architecture did not match */
		return (SINFO_NO_MATCH);
	}

	/*
	 * Break remainder of line into its constituent strings
	 */
	if (field_parse(entry, SOFTINFO_ROOT_DELIMITER,
			ROOT_FIELDS, root_fields) != ROOT_FIELDS) {
		return (SINFO_BAD_SPEC);  /* Thought we already checked that */
	}
	np = root_fields[ROOT_SIZE];
	size = 0;
	while (*np != '\0') {
		if ((*np >= '0') && (*np <= '9')) {
			size = (size * 10) + (*np - '0');
			np++;
		}
		else
			break;
	}
	if (*np != '\0') {
		return (SINFO_BAD_SPEC);
	}
	return (size);
}


/*
 * The softinfo_match routine is used to qualify entries from a softinfo file
 * by architecture. The routine is given a pointer to an entry of the form:
 *
 *	<inst_set_arch>.<imp_arch>:<who cares>
 *
 * If the architecture spec matches the input parameters, a pointer to the
 * first non-blank character after the ":" is returned to the caller; otherwise
 * NULL is returned.
 *
 * If the "wildcards" parameter is TRUE, this allows wildcard matches on either
 * half of the architecture to succeed. That is, either of the architecture
 * specifications on the input line can be the special value "all", which
 * matches any architecture requested.
 */
char *
softinfo_match(
	char *entry,		/* Pointer to input line */
	char *inst_set_arch,	/* Pointer to instruction set architecture */
	char *imp_arch,		/* Pointer to implementation architecture */
	int  wildcards)		/* TRUE if OK to match on wildcard (all) arch */
{
	register char	*rp, *op;	/* Two roving pointers */
	char		temp[INFO_KEYWORD_MAXLEN];  /* Store partial strings */

	rp = entry;
	op = temp;

	while ((*rp != '\0') && (*rp != SOFTINFO_ARCH_DELIMITER)) {
		if (op >= &temp[sizeof temp - 1])
			return (NULL);	/* I hate errors with no recourse */
		if ((*rp != ' ') && (*rp != '\t'))	/* Ignore whitespace */
			*op++ = *rp++;
	}
	*op = '\0';
	rp++;			/* Skip over "." */

	if (igncase_cmp(temp, inst_set_arch) != 0) {
		if ((! wildcards) ||
		    (igncase_cmp(temp, INST_SET_ARCH_ANY) != 0)) {
			return (NULL);	/* Failure */
		}
	}

	op = temp;
	while ((*rp != '\0') && (*rp != SOFTINFO_ENTRY_DELIMITER)) {
		if (op >= &temp[sizeof temp - 1])
			return (NULL);
		if ((*rp != ' ') && (*rp != '\t'))	/* Ignore whitespace */
			*op++ = *rp++;
	}
	*op = '\0';

	if (igncase_cmp(temp, imp_arch) != 0) {
		if ((! wildcards) ||
		    (igncase_cmp(temp, IMP_ARCH_ANY) != 0)) {
			return (NULL);	/* Failure */
		}
	}
	rp++;			/* Skip over ":" */
	while ((*rp == ' ') || (*rp == '\t'))	/* Ignore whitespace */
		rp++;
	
	return (rp);
}


/*
 * get_inst_arch and get_imp_arch isolate the instruction architecture and
 * implementation architecture out of a standard softinfo line. They end up
 * as lower-case null-terminated strings in static buffers. Both routines
 * return NULL if the input appears malformed.
 */

static char		sv_inst_arch[INFO_KEYWORD_MAXLEN];
static char		sv_imp_arch[INFO_KEYWORD_MAXLEN];
static char		sv_pkg_id[INFO_KEYWORD_MAXLEN];


char *
get_inst_arch(
	char *in_line)		/* Everything to the right of the "=" */
{
	return (isolate_str(in_line,
			    sv_inst_arch,
			    &sv_inst_arch[sizeof sv_inst_arch],
			    '\0',	/* Start from beginning of line */
			    SOFTINFO_ARCH_DELIMITER,
			    TRUE /* Translate to lower case */));
}



char *
get_imp_arch(
	char *in_line)		/* Everything to the right of the "=" */
{
	return (isolate_str(in_line,
			    sv_imp_arch,
			    &sv_imp_arch[sizeof sv_imp_arch],
			    SOFTINFO_ARCH_DELIMITER,
			    SOFTINFO_ENTRY_DELIMITER,
			    TRUE /* Translate to lower case */));
}


/*
 * get_pkg_id isolates the package id portion of a root spec, and returns
 * a pointer to a null-terminated copy in static memory. If the spec is
 * malformed, it returns NULL
 */
char *
get_pkg_id(
	char *in_line)		/* Everything to the right of the "=" */
{
	return (isolate_str(in_line,
			    sv_pkg_id,
			    &sv_pkg_id[sizeof sv_pkg_id],
			    '\0',	/* Package id is first thing */
			    SOFTINFO_ROOT_DELIMITER,	/* ',' */
			    FALSE /* Don't translate to lower case */));
}


/*
 * This routine is used by the "get_*" routines above to scan off a piece
 * of a line into a static buffer. Given the null-terminated input line,
 * an output area, the begninning and ending delimiters, this routine will
 * store a copy of the desired portion of the string into the output area.
 * If the input does not contain the right delimiters, or the string is
 * too long to fit, NULL is returned; otherwise, a pointer ro the resulting
 * null-terminted string is returned.
 *
 * Note that if the start_delim is '\0', matching begins at the beginning
 * of the string, and if the end_delim is '\0', matching continues to the
 * end of the string. White space is always trimmed from both the beginning
 * and end of the stored string.
 */
static char	*
isolate_str(
	char		*in_line,	/* Pointer to input */
	char		*out_bufp,	/* Pointer to beginning of output */
	char		*out_endp,	/* Pointer to end of output */
	int		start_delim,	/* Delimiter to start string or '\0' */
	int		end_delim,	/* Delimiter to end string or '\0' */
	int		lower_case)	/* TRUE to translate to lower case */
{
	register char		*ip, *op, *ep;	/* Roving pointers */

	ip = in_line;
	op = out_bufp;
	ep = out_endp;

	if (start_delim != '\0') {
		while ((*ip != '\0') && (*ip != (char)start_delim)) {
			ip++;		/* Skip over inst_arch part of spec */
		}
		if (*ip != (char)start_delim)
			return (NULL);
		ip++;
	}

	while ((*ip == ' ') && (*ip == '\t'))	/* Skip whitespace */
		ip++;
	
	while ((*ip != '\0') && (*ip != (char)end_delim)) {
		if (op >= ep)
			return (NULL);	/* Too big */
		if  ((*ip != ' ') && (*ip != '\t')) {	/* Skip whitespace */
			if (lower_case)
				*op++ = tolower(*ip);
			else
				*op++ = *ip;
		}
		ip++;
	}

	if (*ip != (char)end_delim)
		return (NULL);
	else {
		*op = '\0';
		if (op > out_bufp)
			return (out_bufp);
		else
			return (NULL);
	}
}
