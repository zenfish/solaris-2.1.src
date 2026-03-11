
/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 *	adm_find_method.c			9/14
 *
 *	A set of routines to for locating a class method.
 *	Major routine takes a class and a message, and returns
 *	a path to an executable method.  Provides multiple
 *	inheritance
 *
 * adm_find_super_class()
 *	Returns a list of superclasses of a class
 * adm_find_object_class()
 *	searches a path variable for a directory called object
 * adm_find_class()
 *	Given a class name, find subdirectory.
 * adm_find_method()
 *	Given a class and method, return path to executable.
 *	Calls adm_find_class to locate the class
 * adm_find_domain()
 *	Given a class and method, return a list of textdomains
 *
 * XXX: system calls which do not report EINTR
 *	fopen, fclose, fgets, getenv
 */

#pragma	ident	"@(#)adm_find_method.c	1.53	92/09/04 SMI"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <errno.h>
#include <netdb.h>
#include <fcntl.h>
#include <sys/param.h>
#include <locale.h>
#include <unistd.h>
#include <dirent.h>
#include <assert.h>

#include <stdarg.h>

#include "adm_fw.h"
#include "adm_err_msgs.h"	/* Also found via adm_fw.h		*/
#include "adm_fw_impl.h"
#include "adm_om_impl.h"	/* Definitions of constants, strings 	*/
#include "adm_om_proto.h"	/* External IF of this module		*/
#include "adm_cache.h"		/* Interface of OM cache		*/

extern char *getenv();
extern int closedir();
extern int close();

extern pid_t getpid();
extern int vprintf();

extern char adm_obj_path[];
extern adm_cache adm_om_cache;
/*
extern static char *target; */	/* Global that holds target of match */

/* Function declarations */

void adm_build_path(char *s1, char *s2);
void adm_build_name (char *s1, char *s2);
void adm_remove_component(char *path);
int  adm_find_first(char *path, int buf_len, char *target, char match[],
	int (*cmp)(char *, char*));

static int find_method(char *class_name, char *c_version, char *method_name,
	char path[], int buf_len);
static int om_write_err(char *output_buf, ...);
static int pprefix(char *s1, char *s2);
static void load_adm_path_list(char adm_path_list[]);

/*
 *	Local Macros
 */

#define	P(s)	((s == (char *)NULL) ? "(null)" : s)
#define	SP(s)	((s == (char *)NULL) ? "" : s)
#define ADM_FIND_METHOD_DEBUG_ON 0

/*
 *	Function definitions
 */

/*
 *	pprefix(s1, s2)
 *
 *	Is string s1 a proper prefix of s2?
 */

static int
pprefix(char *s1, char *s2)
{
	const int separator = '.';
					/*
					 * Crossroot compiler has trouble
					 * with asserts
					 */
/*	assert(s1);
	assert(s2);
 */

	for (; *s1 == *s2; s1++, s2++)	{
	}

	return ((*s1 == '\0') && (*s2 == separator));
}


/*
 *	adm_find_first
 *
 * 	This function steps through a directory, looking for a file
 *	that matches an arbitrary predicate
 *
 *	If a match is found, it is copied back into string "match"
 *	Function value just holds error condition
 *
 *	This was designed to hold a functional argument
 */
int
adm_find_first(char *path, int buf_len, char *target, char match[],
	int (*cmp)(char *s1, char *s2))
{
	DIR *dir_d_p;		/* Pointer to directory descriptor */
	struct dirent *dir_e_p;	/* Pointer to directory entry 	*/

/*	assert(target);
 */

	match[0] = '\0';

	if ((path == (char *)NULL) || (match == (char *)NULL))	{
		return (om_write_err(path, buf_len, ADM_ERR_NULLSTRING,
		    FINDFIRST));
	}

	dir_d_p = opendir(path);
	if (dir_d_p == (DIR *)NULL)	{
		return (om_write_err (path, buf_len, ADM_ERR_OPENDIR,
		    FINDFIRST, P(path), P(strerror(errno))));
	}

	/* Step through the directory, looking for a file 	*/
	while ((void *)(dir_e_p = readdir(dir_d_p)) != NULL) {
		if (cmp(target, dir_e_p->d_name)) {
			strcpy(match, dir_e_p->d_name);
			break;
		}
	}

	if (closedir(dir_d_p))	{
		return (om_write_err(path, buf_len, ADM_ERR_CLOSEDIR, FINDFIRST,
		    P(path), P(strerror(errno))));
	} else {
		return (ADM_SUCCESS);
	}
}

/*
 *	adm_find_first_prefix
 *
 *	This simply "curries" adm_find_first, calling it with
 *	a known function.  This allows us to match the parameters
 *	to adm_search_dir's pattern
 */

static int
adm_find_first_prefix(char *path, int buf_len, char *target)
{
	char match[MAXPATHLEN];

/*	assert(target);		*/

	return (adm_find_first(path, buf_len, target, match, pprefix));
}

/*
 *	adm_find_best
 *
 * 	This function steps through a directory, looking for a file
 *	that matches an arbitrary predicate.  It compares all matches,
 *	looking for a best match.
 *
 *	This was designed to hold two functional arguments
 *		Filter	- a condition that any candidate must meet
 *		cmp	- Method to compare candidates
 *			  The function pervious_version is one comparator
 */
int
adm_find_best(
	char *path,
	int buf_len,
	char *target,
	char match[],
	int (*filter)(char *s1, char *s2),
	int (*cmp)(char *s1, char *s2, int len))
{
	DIR *dir_d_p;		/* Pointer to directory descriptor */
	struct dirent *dir_e_p;	/* Pointer to directory entry 	*/
	int found;
	char best_match[MAXPATHLEN];
	int len;	/* Length of target */
/*
	assert(path);
	assert(target);
 */

	match[0] = '\0';
	best_match[0] = '\0';

	found = 1;

	if ((path == (char *)NULL) || (match == (char *)NULL))	{
		return (om_write_err(path, buf_len, ADM_ERR_NULLSTRING,
		    FINDBEST));
	}

	dir_d_p = opendir(path);
	if (dir_d_p == (DIR *)NULL)	{
		return (om_write_err(path, buf_len, ADM_ERR_OPENDIR, FINDBEST,
		    P(path), P(strerror(errno))));
	}

	len = strlen(target) + 1;

	/* Step through the directory, looking for a match */
	while ((void *)(dir_e_p = readdir(dir_d_p)) != NULL) {
		if (filter(target, dir_e_p->d_name)) {
			strcpy(match, dir_e_p->d_name);
			if (found == 1)	{
				found = 0;
				strcpy(best_match, match);
			} else {
				if (cmp(best_match, match, len) > 0) {
					strcpy(best_match, match);
				}
			}
		}
	}
	strcpy(match, best_match);

	if (closedir(dir_d_p))	{
		return (om_write_err(path, buf_len, ADM_ERR_CLOSEDIR,
		    FINDBEST, P(path), P(strerror(errno))));
	} else {
		if (found == 1)	{
			return (ADM_ERR_NOMETHOD);
		} else {
			return (ADM_SUCCESS);
		}
	}
}

/*
 *	previous_version()
 *
 *	This predicate tells if one version preceeds another
 *	This uses sscanf, assumes that syntax is name.digit
 */

static int
previous_version(char *s1, char *s2, int len)
{
	int v1, v2;		/* Holds version numbers */
	int read1, read2;	/* Numbers read */
/*
	assert(s1);
	assert(s2);
	assert(strcmp(s1, s2));	*/ /* Names should be different */

	s1 = s1 + len;
	s2 = s2 + len;
/*
 *	ADM_DBG("o", ("ObjMgr: Comparing versions -%s-%s-", s1, s2));
 */

	read1 = sscanf(s1, "%d", &v1);
	read2 = sscanf(s2, "%d", &v2);

	if ((read1 < 1) && (read2 < 1))	{	/* Both non-numeric */
		return (!strcmp(s1, s2));
	} else if ((read1 < 1) || (read2 < 1)){	/* One non-numeric */
		return (read2 - read1);
	} else if (v1 != v2)	{		/* Two != numbers */
		return (v2 - v1);
	} else {				/* Equal numbers: check rest */
		return (!strcmp(s1, s2));	/* names _should_ differ */
	}
}



/*
 * om_write_err();
 *
 * Return error message in the caller's buffer
 *
 * Expected Call: om_write_err(output_buff, buf_len, code, s1, s2, ...)
 *	char *output_buff; int buf_len; char *format; char *s1, *s2, ...)
 */

static int
om_write_err(char *output_buf, ...)
{
	int buf_len;
	int code;		/* Message code */
	char *msg_format;
	va_list ap;		/* Varargs argument list pointer */
	char local_buff[2*MAXPATHLEN];

	/* Get the error status code and message buffer arguments */

	va_start(ap, output_buff);
	buf_len = va_arg(ap, int);

	/* Internationalize the message */
	code = va_arg(ap, int);
	msg_format = adm_err_msg(code);

		/* Get the error message text and substitute arguments */
		/*   These arguments have not been internationalized   */
	vsprintf(local_buff, msg_format, ap);
	va_end(ap);

		/* Copy from staging area to user's buffer: check length */
	if ((int) strlen(local_buff) < buf_len) {
		strcpy(output_buf, local_buff);
	} else {
		strncpy(output_buf, local_buff, (size_t) buf_len);
		if (buf_len > 1) {
			*(output_buf + buf_len - 2) = '\n';
			*(output_buf + buf_len - 1) = '\0';
		}
	}
	return (code);		/* used as return message */
}

/*
 * adm_find_object_class() searches for a directory called classes,
 * Uses environment variable ADMINPATH as well as default directory
 * Sets global variable adm_path_list
 *
 * Returns path or null string
 */

int
adm_find_object_class(char object_path[], int buf_len)
{
	char *next;
	char  adm_path_list[MAXPATHLIST];
	char *source;
	int   err;
	static char terminal[] = ":";	/* separator in path variable */

	if (adm_obj_path[0] != '\0')	{
		if ((int) strlen(adm_obj_path) > buf_len)	{
			return (om_write_err(object_path, buf_len,
			    ADM_ERR_BUF2SHORT, FINDOBJECT));
		} else	{
			(void) strcpy(object_path, adm_obj_path);
			if (ADM_FIND_METHOD_DEBUG_ON)
				ADM_DBG("o", 
				    ("ObjMgr: adm_find_object returns %s",
				    P(object_path)));

			return (ADM_SUCCESS);
		}
	}	/* else adm_obj_path is not defined */

	(void) load_adm_path_list(adm_path_list);
	source = adm_path_list;			/* Start stepping down copy */

	ADM_DBG("o", ("ObjMgr: Search for class hierarchy in list: %s",
	    P(source)));

	for (;;) {

		next = strtok(source, terminal);
		if (!next)	{
			return (om_write_err(object_path, buf_len,
			    ADM_ERR_NOOBJECT, FINDOBJECT));
		}

		source = NULL;

		err = adm_search_dir(next, MAXPATHLEN, OBJ);
		if (err == FOUND) {
			if ((int)(strlen(next) + strlen(OBJ)) > buf_len) {
				return (om_write_err(object_path, buf_len,
				    ADM_ERR_BUF2SHORT, FINDOBJECT));
			}
			(void) strcpy(object_path, next);
			adm_build_path(object_path, OBJ);

				/* Make permanent record */
			if ((int) strlen(object_path) >= MAXPATHLIST)	{
				return (om_write_err(object_path, buf_len,
				    ADM_ERR_BUF2SHORT, FINDOBJECT));
			} else {
				(void) strcpy(adm_obj_path, object_path);
				return (ADM_SUCCESS);
			}
		} else if (err != NOTFOUND) {
			return (err);	/* search dir returns error message */
		} /* else err = NOTFOUND, and we try next component */
	}
}

/*
 * adm_find_super_class() takes a class name and searches an ASCII file
 * for the super-classes of the class.
 * Returns a string with superclasses, with ':' between each class.
 * Later versions will replace the ASCII file  with a NIS+ database.
 * For versioning: take the "full" name of the file
 *
 * Bugs: Does not use NIS+
 */

int
adm_find_super_class(
	char *class_name,
	char  super_class_list[],
	int   buf_len)
{
#define	COMMENT		'#'		/* Skip comments in file */
	FILE *fp = (FILE *)NULL;
	char *next_class, *p;
	char file_name[MAXPATHLEN];	/* Path to superclass file name */
	char buf[MAXSUPERCLASS];	/* Holds entry from table */
	static char terminal[] = "\n\t ";	/* To skip white space */
	int status = ADM_ERR_UNLISTEDCLASS;
/*
	assert(class_name);
 */

	super_class_list[0] = '\0';	/* Clear result in case class=object */

			/* Class Object has no super classes: special case */
	if (strcmp(class_name, OBJECT) == 0) {
		return (ADM_SUCCESS);
	}

			/* See if this is in the cache */
	status = adm_cache_lookup(class_name, ADM_SUPER_CTYPE, super_class_list,
	    buf_len, &adm_om_cache);
	if ((status == ADM_SUCCESS) && (super_class_list[0] != '\0'))	{
		ADM_DBG("c", ("ObjMgr: adm_find_super cache hit: %s -> %s",
		    class_name, super_class_list));
		return (ADM_SUCCESS);   /* results in super_class_list */
	}

	status = adm_find_object_class(file_name, MAXPATHLEN);
	if (status != ADM_SUCCESS) {
		strncpy(super_class_list, file_name, (size_t) buf_len);
		return (status);
	}
	adm_build_path(file_name, SUPERCLASSFILE);

	fp = fopen(file_name, READONLY);
	if (fp == NULL) {
		return (om_write_err(super_class_list, buf_len,
		    ADM_ERR_OPENFILE, FINDSUPERCLASS, P(file_name),
		    P(strerror(errno))));
	}

	while (fgets(buf, MAXSUPERCLASS, fp) != NULL) {
		if ((buf[0] == COMMENT) || ((next_class = strtok(buf, terminal))
		    == (char *)NULL))	{
			continue;
		}

		if (strcmp(next_class, class_name) != 0) {
			continue;
		}

		next_class = strtok((char *)NULL, terminal);
		if (next_class == (char *) NULL) {
			break;	/* No superclass: return null */
				/* Caller assumes obj. class */
		}
				/* Remove trailing comments */
		p = strchr(next_class, COMMENT);
		if (p != (char *)NULL)	{
			*p = '\0';
		}

				/* Do we have enough room? */
		if ((int) strlen(next_class) > buf_len){
			status = om_write_err(super_class_list, buf_len,
			    ADM_ERR_BUF2SHORT, FINDSUPERCLASS);
			break;
		}

		strcpy(super_class_list, next_class);
		status = ADM_SUCCESS;
		ADM_DBG("o",  ("ObjMgr: adm_find_super found = %s",
		    P(super_class_list)));

				/* insert result in cache */
		(void) adm_cache_insert(class_name, ADM_SUPER_CTYPE,
		    super_class_list, strlen(super_class_list) + 1,
		    &adm_om_cache);

		break;
	}

	if (fclose(fp) != 0)	{
		return (om_write_err(super_class_list, buf_len,
		    ADM_ERR_CLOSEFILE, FINDSUPERCLASS, P(file_name),
		    P(strerror(errno))));
	} else if ((status == ADM_SUCCESS) || (status == ADM_ERR_BUF2SHORT)) {
		return (status);
	} else {
		return (om_write_err(super_class_list, buf_len,
		    ADM_ERR_UNLISTEDCLASS, P(class_name), P(file_name)));
	}
}

/*
 * load_adm_path_list() loads read the environment variable "ADMINPATH".
 */

static void
load_adm_path_list(char adm_path_list[])
{
	char *source;
	static char defaultpath[] = "/usr/snadm";

	if (ADM_FIND_METHOD_DEBUG_ON)
		ADM_DBG("o", ("ObjMgr: Set adm_path_list"));

	/*
	 * ADM_DBG("c", ("ObjMgr: Initializing the cache"));
	 * adm_cache_on(&adm_om_cache);
	 */


	source = getenv(PATHENVV);

	if (source == NULL)	{
		source = defaultpath;
	}

	if ((int) strlen(source) > MAXPATHLEN) {
		(void) strncpy(adm_path_list, source, (size_t) MAXPATHLEN);
		/* This should be an error: have no way to return */
	} else {
		(void) strcpy(adm_path_list, source);
	}

}



/*
 * adm_find_locale() returns a path to the directories containing
 * localized messages
 *
 * Returns path or null string
 */

int
adm_find_locale(char locale_path[], int buf_len)
{
	int   status;

	status = adm_find_object_class(locale_path, buf_len);
	if (status == ADM_SUCCESS) {
		if ((int) strlen(locale_path) + (int) strlen(LOCALE)
		    > buf_len)	{
			status = om_write_err(locale_path, buf_len,
			    ADM_ERR_BUF2SHORT, FINDLOCALE);
		} else	{
			adm_build_path(locale_path, LOCALE);
			status = ADM_SUCCESS;
		}
	}
	return (status);	/* Error message should be in place */
}


/*
 * adm_find_method() takes two strings: a class name and a method
 * name.  It searches for an image to run, starting with the
 * class directory and working upwards in order to inherit methods
 *
 * It calls adm_find_class to return a hierarchy.
 *
 * adm_find_method is a front end to find_method.  The core routine
 * is recursive, and does not know when it has failed.  However, if
 * the front end gets an empty buffer, it knows that something has
 * gone wrong
 *
 * Bugs
 * 	Does not check that file is executable: has wrong uid to do so
 * For versions, we pass in strings with the versions
 */

int
adm_find_method(
	char *class_name,
	char *c_version,
	char *method_name,
	char  path[],
	int   buf_len)
{
	int err;
	char buf[MAXPATHLEN];	/* Build class version for error msg */

/*
 *	ADM_DBG("o", ("ObjMgr: Look for method %s, in class %s.%s",
 *		P(method_name), P(class_name), SP(c_version)));
 */
	if ((class_name == NULL) || (class_name[0] == '\0'))	{
		return (om_write_err(path, buf_len, ADM_ERR_EMPTYSTRING,
		    CLASS));
	}

	if ((method_name == NULL) || (method_name[0] == '\0'))	{
		return (om_write_err(path, buf_len, ADM_ERR_EMPTYSTRING,
		    METHOD));
	}

	path[0] = '\0';

	/* Tack version on the end of class name? */
	strcpy(buf, class_name);
	if ((c_version != (char *)NULL) && ((int) strlen(c_version) > 0)) {
		adm_build_name(buf, c_version);
	}
	adm_build_path(buf, method_name);
	buf[MAXPATHLEN-1] = '\0';

	/* try the cache */
	err = adm_cache_lookup(buf, ADM_PATH_CTYPE, path, buf_len, 
	    &adm_om_cache);
	if (err == ADM_SUCCESS)	{
		if (path[0] == '\0')	{
			ADM_DBG("o", ("ObjMgr: cache returned empty"));
			ADM_DBG("C", ("ObjMgr: cache returned empty"));
		} else { 
			ADM_DBG("o", ("ObjMgr: Found method %s in cache %s",
			    P(method_name), P(path)));
			return (ADM_SUCCESS);
		}
	}

	err = find_method(class_name, c_version, method_name, path, buf_len);

	if (err == ADM_SUCCESS)	{
		/* insert result in cache */
		(void) adm_cache_insert(buf, ADM_PATH_CTYPE, path,
		    strlen(path) + 1, &adm_om_cache);
		return (ADM_SUCCESS);		/* path holds result */
	} else {
		ADM_DBG("o", ("Error finding method"));
		if (err != ADM_ERR_NOMETHOD) {
			return (err);		/* path holds error */
		} else {
			strncpy(buf, class_name, MAXPATHLEN);
			buf[MAXPATHLEN-1] = '\0';
			adm_build_name(buf, P(c_version));
			om_write_err(path, buf_len, ADM_ERR_NOMETHOD,
			    P(method_name), P(buf));
			return (ADM_ERR_NOMETHOD);
		}
	}
}

/*
 * This recursive routine does all the work of finding the method
 * For versions, it sees the class version, but not the method version.
 * This preserves the correct I/F for adm_find_class and _method, while
 * cutting down on copying
 */

static int
find_method(
	char *class_name,
	char *c_version,
	char *method_name,
	char  path[],
	int   buf_len)
{
	char super_class_list[MAXSUPERCLASS];
	char method_path[MAXPATHLEN];
	char *list;
	char *next;
	int err;
/*
	assert(class_name);
	assert(method_name);
 */
	if (ADM_FIND_METHOD_DEBUG_ON)
		ADM_DBG("o", ("ObjMgr: Look for method %s in class %s(%s)",
		    P(method_name), P(class_name), SP(c_version)));

	err = adm_find_class(class_name, c_version, path, buf_len);
	if (err != ADM_SUCCESS)
	{
		ADM_DBG("o", ("ObjMgr: find_method could not find class %s",
		    P(class_name)));
		return (err);	/* Error should have been recorded */
	}

/*
 *	ADM_DBG("o", ("ObjMgr: Check %s", P(path)));
 */

	if ((int) (strlen(path) + strlen(method_name)) > buf_len) {
		return (om_write_err(path, buf_len, ADM_ERR_BUF2SHORT,
		    FINDMETHOD));
	}

	strcpy(method_path, path);
	adm_build_path(method_path, method_name);

	while (((err = access(method_path, X_OK)) < 0) && (errno == EINTR)) {
		ADM_DBG("o", ("ObjMgr: adm_find_method hit by interupt"));
	}

	if (err == ADM_SUCCESS) {
		ADM_DBG("o", ("ObjMgr: found method %s", P(method_path)));
		strcpy(path, method_path);
		return (ADM_SUCCESS);
	} else {
		if (errno != ENOENT)	{
			ADM_DBG("o", 
			    ("ObjMgr: find_method access: errno %d", errno));
			return (err);
		/* XXX Need new error message */
		}
	}

	/* We didn't find it here: does it have a superclass? */
	if (strcmp(class_name, OBJECT) == 0)	{
		if (ADM_FIND_METHOD_DEBUG_ON)
 			ADM_DBG("o", ("ObjMgr: Hit class object"));
		return (ADM_ERR_NOMETHOD);
	}

	/* Let's try in the superclass */
	adm_remove_component(path);	/* remove class  name */

	if (ADM_FIND_METHOD_DEBUG_ON)
		ADM_DBG("o", ("ObjMgr: find method calls find_super with %s %s",
		    P(class_name), P(path)));

	err = adm_find_super_class(class_name, super_class_list, buf_len);
	if (err != ADM_SUCCESS) {
		strncpy(path, super_class_list, MAXSUPERCLASS);
		ADM_DBG("o", ("ObjMgr: no super for %s", P(class_name)));
		return (err);		/* Error has been written */
	}
	list = super_class_list;
	next = list;

/*
 *	ADM_DBG("o", ("ObjMgr: find method will try list %s", P(list)));
 */

			/* We have a list of super classes */
	while ((list != (char *) NULL) && (strcmp(list, "") != 0))	{

		/* get next component */
		if (ADM_FIND_METHOD_DEBUG_ON)
			ADM_DBG("o", ("ObjMgr: Superclass list = %s next = %s",
	    		    P(list), P(next)));

		next = adm_strtok(&list, ":");
		if (find_method (next, "", method_name, path, buf_len)
		    == ADM_SUCCESS)	{
			return (ADM_SUCCESS);
		}
	}

	/* We hope this was a recursive call.  Look elsewhere */
	path[0] = '\0';
	return (ADM_ERR_NOMETHOD);
}


/*
 * adm_find_class() takes a string, and searches for a subdirectory
 * of the object directory of that name
 * Returns pathname for class directory, or null string
 *
 * Bugs: currently this assumes that there is a file
 * in the object directory with the right items in it.
 * This should be a NIS+ directory.
 * We may alter this design
 *
 * New design assumes a flat name-space: all class directories
 * are in the object directory
 *
 * Returns ADM_SUCCESS or error condition on file access
 */

int
adm_find_class(char *class_name, char *c_version, char path[], int buf_len)
{
	char  name[MAXPATHLEN];
	char  buf [MAXPATHLEN];
	char *c_name;
	char  empty = 0;
	int   status;
	int   no_version = 0;

	if (ADM_FIND_METHOD_DEBUG_ON)
		ADM_DBG("o", 
		    ("ObjMgr: Looking for class = %s.%s", P(class_name),
		    SP(c_version)));

	if ((class_name == NULL) || (class_name[0] == '\0'))	{
		return (om_write_err(path, buf_len, ADM_ERR_EMPTYSTRING,
		    CLASS));
	}

	if (c_version == (char *)NULL)	{
		c_version = &empty;
	}
	
	status = adm_find_object_class(path, buf_len);
	if (status != ADM_SUCCESS) {
		return (status);		/* Error is already recorded */
	}

	if ((int)(strlen(class_name) + strlen(c_version) + strlen(path))
	    >= buf_len) {
		return (om_write_err(path, buf_len, ADM_ERR_BUF2SHORT,
		    FINDCLASS));
	}

	if ((c_version != NULL) && (c_version[0] != '\0'))	{
		/* Class version is non-null */
		strcpy(name, class_name);
		adm_build_name(name, c_version);
		c_name = name;
	} else {	/* version is null */
		no_version = 1;
		c_name = class_name;
	}

	buf[0] = '\0';
	status = adm_cache_lookup(c_name, ADM_PATH_CTYPE, buf, buf_len,
	    &adm_om_cache);
	if (status == 0) {
		ADM_DBG("o", ("ObjMgr: Found class %s in cache: %s", 
		    P(c_name), P(buf)));
		strcpy(path, buf);
		return (ADM_SUCCESS);
	}

	adm_build_path(path, c_name);
	/* 
	 * ADM_DBG("o", ("ObjMgr: Look for class in path %s", P(path)));
	 */

	while (((status = access(path, X_OK)) < 0) && (errno == EINTR))	{
		ADM_DBG("o", ("ObjMgr: adm_find_class hit by interupt"));
	}

	if (status == ADM_SUCCESS) {
		if (ADM_FIND_METHOD_DEBUG_ON)
			ADM_DBG("o", ("ObjMgr: found class %s", P(path)));
		(void) adm_cache_insert(c_name, ADM_PATH_CTYPE, path,
		    strlen(path) + 1, &adm_om_cache);
		return (status);
	} else {
		ADM_DBG("o", ("ObjMgr: Find class did not find class"));
		if (errno != ENOENT)	{
			ADM_DBG("o", 
			    ("ObjMgr: adm_find_class access w/ errno %d",
			    errno));
			return (status);
		/* XXX Need new error message */
		}
	}

	/* ((status != ADM_SUCCESS) && (errno == ENOENT)) */
	/* class not found: look for default version */
	adm_remove_component(path);

	if (adm_find_best(path, buf_len, class_name, buf, pprefix, 
	    previous_version) != ADM_SUCCESS)	{
		status = om_write_err(path, buf_len, ADM_ERR_NOCLASS, 
		    P(c_name));
		return (status);
	}

	/* Found something: Was it right version? */
	if ((int) (strlen(path) + strlen(buf)) >= buf_len) {
		status = om_write_err(path, buf_len,
		    ADM_ERR_BUF2SHORT, FINDCLASS);
		return (status);
	}

	adm_build_path(path, buf);

	while (((status = access(path, X_OK)) < 0) && (errno == EINTR))	{
		ADM_DBG("o", ("ObjMgr: adm_find_class hit by interupt"));
	}

	if (status == ADM_SUCCESS) {
		if (no_version)	{
			ADM_DBG("o", ("ObjMgr: Found %s", P(path)));
		} else { /* looking for wrong version */
			status = om_write_err(path, buf_len, ADM_ERR_CLASSVER,
			    class_name, SP(c_version), P(buf));
		}
	}

	if (status == ADM_SUCCESS)	{	/* insert into cache */
		(void) adm_cache_insert(c_name, ADM_PATH_CTYPE, path,
		    strlen(path) + 1, &adm_om_cache);
	}

	return (status);
}

/* adm_remove_component() takes a string, and removes the last
 * path component.  Given /etc/admin/obj/str it returns /etc/admin/obj
 * Writes over path
 */

void
adm_remove_component(char *path)
{
	char *p;

/*
	assert(path);
 */

	p = strrchr(path, (int) SEPARATOR); 	/* find last '/' */
	if (p == NULL) {
		*path = '\0';			/* set path to null str	*/
	} else {
		*p = '\0';			/* zap it 		*/
	}
}


/*
 * adm_search_dir()	takes a path name and a file name and returns
 * a bit telling if the file was found in the directory
 */

int
adm_search_dir(char *path, int buf_len, char *file_name)
{
	char full_path[MAXPATHLEN];
	int len;
	int status;
/*
	assert(path);
	assert(file_name);
 */

/*
 *	ADM_DBG("o", ("ObjMgr: adm_search_dir tries %s for %s", P(path),
 *	    P(file_name)));
 */

/*	The next test is unduly stringent: asks if there is room enough in the
 *	local buffer.  However, users slap these together in their buf
 */

	len = strlen(path) + strlen(file_name);
	if ((len > buf_len) || (len > MAXPATHLEN))	{
		return (om_write_err(path, buf_len, ADM_ERR_BUF2SHORT,
		    SEARCHDIR));
	}

	strcpy(full_path, path);
	adm_build_path(full_path, file_name);

	while (((status = access(full_path, F_OK)) < 0) && 
	    (errno == EINTR))	{
		ADM_DBG("o", ("ObjMgr: adm_search_dir hit by interupt"));
	}

	if (status < 0)	{
		if (errno == ENOENT)	{
			ADM_DBG("o", ("ObjMgr: adm_search_dir didn't find %s",
			    P(full_path)));
		} else {
			ADM_DBG("o", 
			    ("ObjMgr: adm_search_dir hit errno %d on access",
			    errno));
		}
		return (NOTFOUND);
	} else {
		ADM_DBG("o", ("ObjMgr: Found %s", P(full_path)));
		return (FOUND);
	}
}


/*
 * adm_build_path() takes two strings and glues them together with SLASH
 * It overwrites the first parameter.
 */

void
adm_build_path(char *s1, char *s2)
{
/*
	assert(s1);
	assert(s2);
*/
	(void) strcat(strcat(s1, SLASH), s2);
}

/*
 * adm_build_name() takes two strings and glues them together to make
 * a file name.  It overwrites the first parameter.
 */

void
adm_build_name(char *s1, char *s2)
{
/*
	assert(s1);
	assert(s2);
*/
	(void) strcat(strcat(s1, EXTENSION), s2);
}

/*
 * adm_find_domain() takes a class, and returns a blank
 * separated list of text domains for internationalization
 *
 * Returns ADM_SUCCESS or error condition on file access
 */

int
adm_find_domain(char *class_name, char domain[], int buf_len)
{
	char  path[MAXPATHLEN];
	char  buf [MAXPATHLEN];
	char *temp, *p;
	int   status;
	static char terminal[] = "\n\t ";	/* To skip white space */
	FILE *fp = (FILE *)NULL;

	domain[0] = '\0';

/*
 *	ADM_DBG("o", ("ObjMgr: Find domain for class = %s", P(class_name)));
 */

	if ((class_name == NULL) || (class_name[0] == '\0'))	{
		return (om_write_err(domain, buf_len, ADM_ERR_EMPTYSTRING,
		    CLASS));
	}

	status = adm_cache_lookup(class_name, ADM_DOMAIN_CTYPE, domain, buf_len,
	    &adm_om_cache);
	if (status == ADM_SUCCESS)	{
		ADM_DBG("o", ("ObjMgr: Find domain %s in cache", P(domain)));
		return (ADM_SUCCESS);
	}

	status = adm_find_object_class(path, buf_len);
	if (status != ADM_SUCCESS) {
		return (status);		/* Error is already recorded */
	}

	adm_build_path(path, CLASS_2_DOMAIN);

	fp = fopen(path, READONLY);

	if (fp == NULL) {
		return (om_write_err(domain, buf_len, ADM_ERR_OPENFILE,
		    FINDDOMAIN, P(path), P(strerror(errno))));
	}

	while (fgets(buf, MAXPATHLEN, fp) != NULL) {
		p = &buf[0];
		if ((buf[0] == COMMENT) || ((temp = adm_strtok(&p, terminal))
		    == (char *)NULL))	{
			continue;
		}
		buf[MAXPATHLEN-1] = '\0';

		if (strcmp(buf, class_name) != 0) {
			continue;
		}

		temp = p;	/* p points to next token */

				/* Remove trailing comments */
		p = strchr(temp, COMMENT);
		if (p != (char *)NULL)	{
			*p = '\0';
		}
				/* Remove trailing newline */
		p = strrchr(temp, '\n');
		if (p != (char *)NULL)	{
			*p = '\0';
		}
				/* Do we have enough room? */
		if ((int) strlen(temp) > buf_len){
			status = om_write_err(domain, buf_len,
			    ADM_ERR_BUF2SHORT, FINDDOMAIN);
			break;
		}

		strcpy(domain, temp);

		status = ADM_SUCCESS;
		ADM_DBG("o",  ("ObjMgr: Found domain %s", P(domain)));

				/* insert result in cache */
		(void) adm_cache_insert(class_name, ADM_DOMAIN_CTYPE, domain,
		    strlen(domain) + 1, &adm_om_cache);

		break;	/* We found it: let's quit */
	}

	if (fclose(fp) != 0)	{
		return (om_write_err(path, buf_len, ADM_ERR_CLOSEFILE,
		    FINDDOMAIN, P(path), P(strerror(errno))));
	} else if ((status == ADM_SUCCESS) || (status == ADM_ERR_BUF2SHORT)) {
		return (status);
	} else {
		return (om_write_err(domain, buf_len, ADM_ERR_UNLISTEDCLASS,
		    P(class_name), P(path)));
	}
}
