#ifndef lint
static char sccsid[]= "@(#)misc.c 1.7 87/12/21 Copyr 1986 Sun Micro";
#endif lint

/*
 *	Copyright (c) 1986 by Sun Microsystems, Inc	[Remotely from S5R2]
 */

#include "defs.h"
#include "funny.h"
#include <varargs.h>

extern   char            *get_current_path();

/*
 *	Hash name strings to nameblocks
 */
Name
getname_fn(name, len, options)
	char			*name;
	register int		len;
	register int		options;
{
	register unsigned int	hashsum= 0;
	register int		length;
	register Name		*hashslot;
	register char		*cap= name;
	register Name		np;
	static struct Name	empty_Name;
	register char		*cbp;

	/* First figure out how long the string is. If the len argument is -1 */
	/* we count the chars here */
	if (len == FIND_LENGTH) {
		for (; *cap != NUL; hashsum <<= 1, hashsum += *cap++);
		length= cap - name;
	} else {
		length= len;
		for (; --len >= 0; hashsum <<= 1, hashsum += *cap++);
	};
	/* Run down the chain looking for the string */
	for (hashslot= &hashtab[hashsum % HASHSIZE], np= *hashslot;
	     (np != NULL) && ((len= np->hash.length) <= length);
	     hashslot= &(np->next), np= *hashslot) {
		if ((hashsum == np->hash.sum) && (length == len)) {
			compare_string(np->string, name, length, not_this_one, cap, cbp);
			/* We found it. Just return the Name */
			if (options & FILE_TYPE)
				np->stat.is_file= true;
			return(np);
		};
not_this_one:	;
	};
	if (options & DONT_ENTER)
		return(NULL);
	/* New name. Enter it */
	np= alloc(Name);
	*np= empty_Name;
	/* Get some memory for the namestring and copy it */
	np->string= Malloc(length + 1);
	copy_string(np->string, name, length, cap, cbp);
	/* Fill in the new Name */
	np->string[length]= NUL;
	np->hash.length= length;
	np->hash.sum= hashsum;
	np->stat.time= FILE_NO_TIME;
	if (*hashslot != NULL)
		np->next= *hashslot;
	*hashslot= np;
	/* Scan the namestring to classify it */
	for (cap= name, len= 0; --length >= 0;)
		len |= funny[*cap++];
	np->dollar= boolean((len & DOLLAR_FUNNY) != 0);
	np->meta= boolean((len & META_FUNNY) != 0);
	np->percent= boolean((len & PERCENT_FUNNY) != 0);
	np->wildcard= boolean((len & WILDCARD_FUNNY) != 0);
	np->stat.is_file= boolean(options & FILE_TYPE);
	return(np);
}

/*
 *	Cover funtion for free() to make it possible to insert advises
 */
void
Free(p)
	register char		*p;
{
	(void)free(p);
}

/*
 *	malloc() version that checks the returned value
 */
char                   *
Malloc(size)
	register int		size;
{
	extern char            *malloc();
	register char          *result= malloc((unsigned) size);

	if (result == NULL)
		fatal("Out of memory");
	return(result);
}

/*
 *	String manipulation
 */
/*
 *	expand_string() allocates more memory for strings that run out
 */
void
expand_string(string, length)
	register String		*string;
	register int		length;
{
	register char		*p;

	if (string->buffer.start == NULL) {
		/* For strings that have no memory allocated */
		string->buffer.start= string->text.p= string->text.end= Malloc(length);
		string->buffer.end= string->buffer.start + length;
		string->text.p[0]= NUL;
		string->free_after_use= true;
		return;
	};
	if (string->buffer.end - string->buffer.start >= length)
		/* If we really dont need more memory */
		return;
	/* Get more memory, copy the string and free the old buffer if it is was */
	/* malloc()ed */
	p= Malloc(length);
	(void)strcpy(p, string->buffer.start);
	string->text.p= p + (string->text.p - string->buffer.start);
	string->text.end= p + (string->text.end - string->buffer.start);
	string->buffer.end= p + length;
	if (is_true(string->free_after_use))
		Free(string->buffer.start);
	string->buffer.start= p;
	string->free_after_use= true;
}

/*
 *	Append a C string to a make string growing it if nessecary
 */
void
append_string(from, to, length)
	register char		*from;
	register String		*to;
	register int		length;
{
	register char		*cap;
	register char		*cbp;

	if (length == FIND_LENGTH) {
		length_string(from, length, cap);
	};
	if (to->buffer.start == NULL)
		expand_string(to, 32 + length);
	if (to->text.p + length >= to->buffer.end)
		expand_string(to, (to->buffer.end - to->buffer.start) * 2 + length);
	if (length > 0) {
		copy_string(to->text.p, from, length, cap, cbp);
		to->text.p += length;
	};
	*(to->text.p)= NUL;
}

/*
 *	Append one char to a make string growing it if nessecary
 */
void
append_char(from, to)
	char			from;
	register String		*to;
{
	if (to->buffer.start == NULL)
		expand_string(to, 32);
	if (to->text.p + 2 >= to->buffer.end)
		expand_string(to, to->buffer.end - to->buffer.start + 32);
	*(to->text.p)++= from;
	*(to->text.p)= NUL;
}

/*
 *	Nameblock property handling
 */
/*
 *	Create a new property and append it to the property list of a Name
 */
Property
append_prop(target, type)
	register Name		target;
	register Property_id	type;
{
	register Property	*insert= &target->prop;
	register Property	prop= *insert;
	register int		size;

	switch (type) {
	    case conditional_prop:
		size= sizeof(struct Conditional);
		break;
	    case line_prop:
		size= sizeof(struct Line);
		break;
	    case macro_prop:
		size= sizeof(struct Macro);
		break;
	    case makefile_prop:
		size= sizeof(struct Makefile);
		break;
	    case member_prop:
		size= sizeof(struct Member);
		break;
	    case recursive_prop:
		size= sizeof(struct Recursive);
		break;
	    case sccs_prop:
		size= sizeof(struct Sccs);
		break;
	    case suffix_prop:
		size= sizeof(struct Suffix);
		break;
	    case target_prop:
		size= sizeof(struct Target);
		break;
	    case vpath_alias_prop:
		size= sizeof(struct Vpath_alias);
		break;
	    case long_member_name_prop:
		size= sizeof(struct Long_member_name);
		break;
	    default:
		fatal("Internal error. Unknown prop type %d", type);
	};
	for (; prop != NULL; insert= &prop->next, prop= *insert);
	size += PROPERTY_HEAD_SIZE;
	*insert= prop= (struct Property *) Malloc(size);
	bzero((char *)prop, size);
	prop->type= type;
	prop->next= NULL;
	return(prop);
}

/*
 *	Scan the property list of a Name to find the next property of a given type
 */
Property
get_prop(start, type)
	register Property	start;
	register Property_id	type;
{
	for (; start != NULL; start= start->next)
		if (start->type == type)
			return(start);
	return(NULL);
}

/*
 *	Append a property to the Name if none of this type exists
 *	else return the one already there
 */
Property
maybe_append_prop(target, type)
	register Name		target;
	register Property_id	type;
{
	register Property	prop;

	if ((prop= get_prop(target->prop, type)) != NULL)
		return(prop);
	return(append_prop(target, type));
}

/*
 *	Print a message and die
 */
/*VARARGS*/
void
fatal(va_alist)
	va_dcl
{
	va_list args;
	char	*message;

	va_start(args);
	(void)fflush(stdout);
	(void)fprintf(stderr, "make: Fatal error: ");
	message = va_arg(args, char *);
	(void)vfprintf(stderr, message, args);
	(void)fprintf(stderr, "\n");
	va_end(args);
	if (is_true(flag.report_pwd)) {
		check_current_path();
		(void)fprintf(stderr, "Current working directory %s\n",
			current_path->string);
	};
	(void)fflush(stderr);
	if (is_true(fatal_in_progress))
		_exit(1);
	fatal_in_progress = true;
#ifdef PARALLEL
	/* Let all parallel children finish */
	if (parallel_process_cnt > 0) {
		(void)fprintf(stderr, "Waiting for %d %s to finish\n",
			      parallel_process_cnt,
			      parallel_process_cnt==1? "child":"children");
		(void)fflush(stderr);
	}
	while (parallel_process_cnt > 0) {
		await_parallel(true);
		finish_children(false);
	}
#endif
	exit(1);
}

/*
 *	Print a message but continue
 */
/*VARARGS*/
void
warning(va_alist)
	va_dcl
{
	va_list args;
	char	*message;

	va_start(args);
	(void)fflush(stdout);
	(void)fprintf(stderr, "make: Warning: ");
	message = va_arg(args, char *);
	(void)vfprintf(stderr, message, args);
	(void)fprintf(stderr, "\n");
	va_end(args);
	if (is_true(flag.report_pwd)) {
		check_current_path();
		(void)fprintf(stderr, "Current working directory %s\n",
			current_path->string);
	};
	(void)fflush(stderr);
}

/*
 *	Return the error message for a system call error
 */
char *
errmsg(errnum)
	int			errnum;
{
	extern int		sys_nerr;
	extern char 	       *sys_errlist[];
	static char		errbuf[6+1+11+1];

	if (errnum < 0 || errnum > sys_nerr) {
		(void)sprintf(errbuf, "Error %d", errnum);
		return (errbuf);
	} else
		return (sys_errlist[errnum]);
}

/*
 *	time_to_string() take a numeric time value and produces a proper string representation.
 */
char *
time_to_string(time)
	Timetype		time;
{
	char			*string;

	if (time == FILE_DOESNT_EXIST)
		return("File does not exist");
	if (time == FILE_MAX_TIME)
		return("Younger than any file");
	string= ctime(&time);
	string[strlen(string)-1]= NUL;
	return(strcpy(Malloc(strlen(string)+1), string));
}

/*
 *	Stuff pwd[] with the current path if it isnt there already
 */
void
check_current_path()
{
	char			pwd[MAXPATHLEN];

	if (current_path == NULL) {
		(void)getwd(pwd);
		if (pwd[0] == NUL) {
			pwd[0] == SLASH;
			pwd[1]= NUL;
		};
		current_path= getname(pwd, FIND_LENGTH);
	};
}


/*
 *	get_current_path()
 *
 *	Stuff current_path with the current path if it isnt there already.
 *
 *	Parameters:
 *
 *	Global variables used:
 */
char *
get_current_path()
{
	char			pwd[MAXPATHLEN];
static	char			*current_path;

	if (current_path == NULL) {
		(void) getwd(pwd);
		if (pwd[0] == (int) NULL) {
			pwd[0] = (int) '/';
			pwd[1] = (int) NULL; 
		}
		current_path = strdup(pwd);
	}
	return current_path;
}






