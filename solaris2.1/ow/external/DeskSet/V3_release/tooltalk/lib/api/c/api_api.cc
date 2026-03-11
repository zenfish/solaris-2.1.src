/*
 *
 * api_api.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 *
 * This file contains the implementation of functions that are "pure api":
 * that is, functions which exist only to make the api interface easier to
 * use, not to actually perform any ToolTalk function.
 */

#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include <stdlib.h>     
#include <memory.h>
#include "api/c/tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_storage.h"
#include "api/c/api_xdr.h"
#include "util/tt_string.h"
#include "util/tt_gettext.h"
#include "util/tt_xdr_utils.h"  
#if !defined(NO_I18N)
#include <libintl.h>
#endif  


// Error pointer values are actually pointers into this array.  The 
// pointers are never dereferenced, so we really just burn a page
// of address space.  (it would be nice if we could put this off on
// a page by itself, but I don't know how to do that.)
char _tt_api_status_page[(int)TT_STATUS_LAST];

_Tt_api_stg_stack *stgstack;

int
_tt_mark(void)
{
	if (stgstack==0) {
		stgstack = new _Tt_api_stg_stack;
	}
	return stgstack->mark();
}

void
_tt_release(int mark)
{
	if (stgstack==0) {
		stgstack = new _Tt_api_stg_stack;
	}
	stgstack->release(mark);
	return;			// Unimplemented yet.
}

caddr_t
_tt_malloc(size_t s)
{
	if (stgstack==0) {
		stgstack = new _Tt_api_stg_stack;
	}
	return stgstack->malloc(s);	
}

char *
_tt_strdup(const char * s)
{
	size_t l;

	if ((char *)0==s) return (char *)0;
	l = strlen(s)+1;

	if (stgstack==0) {
		stgstack = new _Tt_api_stg_stack;
	}
	char *result = stgstack->malloc(l);
	strcpy(result,s);
	return result;
}

char *
_tt_strdup(const char * s, int len)
{
	if ((char *)0==s) return (char *)0;
	if (stgstack==0) {
		stgstack = new _Tt_api_stg_stack;
	}
	char *result = stgstack->malloc(len+1);
	memcpy(result, s, len);
	result[len] = '\0';
	return result;
}

void
_tt_free(caddr_t p)
{
	if (stgstack==0) {
		stgstack = new _Tt_api_stg_stack;
	}
	stgstack->free(p);
	return;			// Unimplemented, storage just leaks...
}

caddr_t
_tt_take(caddr_t p)
{
	if (stgstack==0) {
		stgstack = new _Tt_api_stg_stack;
	}
	return stgstack->take(p);
}

char	*
_tt_status_message(Tt_status ttrc)
{
	char *result;
	
#ifdef NO_I18N
#define dgettext(domain,text) text
#else
	static char tt_err_domain[] = "Sun_ToolTalk";
	static int bindtextdomain_done = 0;
	
	if (!bindtextdomain_done) {
		char *envvar;
		_Tt_string path;
		
		// For development purposes, find
		// the catalogs under $TOOLTALKHOME/locale.
		// When running normally, as part of Open Windows,
		// find the catalogs under $OPENWINHOME/lib/locale.
		// Otherwise try /usr/openwin/lib/locale, the standard
		// location, as a last resort.
		
		if(envvar = getenv("TOOLTALKHOME")) {
			path = envvar;
			path = path.cat("/locale");
		} else if (envvar = getenv("OPENWINHOME")) {
			path = envvar;
			path = path.cat("/lib/locale");
		} else {
			path = "/usr/openwin/lib/locale";
		}
		bindtextdomain(tt_err_domain, path);
		bindtextdomain_done = 1;
	}
#endif /* NO_I18N */
	switch (ttrc) {
	      case TT_OK:
		result = dgettext(tt_err_domain,
				  "TT_OK\tRequest successful.");
		break;
	      case TT_WRN_NOTFOUND:
		result = dgettext(tt_err_domain,
				  "TT_WRN_NOTFOUND\tThe object was not removed because it was not found.");
		break;
	      case TT_WRN_STALE_OBJID:
		result = dgettext(tt_err_domain,
				  "TT_WRN_STALE_OBJID\tThe object attribute in the message has been replaced with a newer one. Update the place from which the object id was obtained.");
		break;
	      case TT_WRN_STOPPED:
		result = dgettext(tt_err_domain,
				  "TT_WRN_STOPPED\tThe query was halted by the filter procedure.");
		break;
	      case TT_WRN_SAME_OBJID:
		result = dgettext(tt_err_domain,
				  "TT_WRN_SAME_OBJID\tThe moved object retains the same objid.");
		break;
	      case TT_WRN_START_MESSAGE:
		result = dgettext(tt_err_domain,
				  "TT_WRN_START_MESSAGE\tThis message caused this process to be started.  This message should be replied to even if it is a notice.");
		break;
	      case TT_WRN_APPFIRST:
		result = dgettext(tt_err_domain,
				  "TT_WRN_APPFIRST\tThis code should be unused.");
		break;
	      case TT_WRN_LAST:
		result = dgettext(tt_err_domain,
				  "TT_WRN_LAST\tThis code should be unused.");
		break;
	      case TT_ERR_CLASS:
		result = dgettext(tt_err_domain,
				  "TT_ERR_CLASS\tThe Tt_class value passed is invalid.");
		break;
	      case TT_ERR_DBAVAIL:
		result = dgettext(tt_err_domain,
				  "TT_ERR_DBAVAIL\tA required database is not available. The condition may be temporary, trying again later may work.");
		break;
	      case TT_ERR_DBEXIST:
		result = dgettext(tt_err_domain,
				  "TT_ERR_DBEXIST\tA required database does not exist. The database must be created before this action will work.");
		break;
	      case TT_ERR_FILE:
		result = dgettext(tt_err_domain,
				  "TT_ERR_FILE\tFile object could not be found.");
		break;
	      case TT_ERR_MODE:
		result = dgettext(tt_err_domain,
				  "TT_ERR_MODE\tThe Tt_mode value is not valid.");
		break;
	      case TT_ERR_ACCESS:
		result = dgettext(tt_err_domain,
				  "TT_ERR_ACCESS\tAn attempt was made to access a ToolTalk object in a way forbidden by the protection system.");
		break;
	      case TT_ERR_NOMP:
		result = dgettext(tt_err_domain,
				  "TT_ERR_NOMP\tNo ttsession process is running, probably because tt_open() has not been called yet. If this code is returned from tt_open() it means ttsession could not be started, which generally means ToolTalk is not installed on this system.");
		break;
	      case TT_ERR_NOTHANDLER:
		result = dgettext(tt_err_domain,
				  "TT_ERR_NOTHANDLER\tOnly the handler of the message can do this.");
		break;
	      case TT_ERR_NUM:
		result = dgettext(tt_err_domain,
				  "TT_ERR_NUM\tThe integer value passed is not valid.");
		break;
	      case TT_ERR_OBJID:
		result = dgettext(tt_err_domain,
				  "TT_ERR_OBJID\tThe object id passed does not refer to any existing object spec.");
		break;
	      case TT_ERR_OP:
		result = dgettext(tt_err_domain,
				  "TT_ERR_OP\tThe operation name passed is not syntactically valid.");
		break;
	      case TT_ERR_OTYPE:
		result = dgettext(tt_err_domain,
				  "TT_ERR_OTYPE\tThe object type passed is not the name of an installed object type.");
		break;
	      case TT_ERR_ADDRESS:
		result = dgettext(tt_err_domain,
				  "TT_ERR_ADDRESS\tThe Tt_address value passed is not valid.");
		break;
	      case TT_ERR_PATH:
		result = dgettext(tt_err_domain,
				  "TT_ERR_PATH\tOne of the directories in the file path passed does not exist or cannot be read.");
		break;
	      case TT_ERR_POINTER:
		result = dgettext(tt_err_domain,
				  "TT_ERR_POINTER\tThe opaque pointer (handle) passed does not indicate an object of the proper type.");
		break;
	      case TT_ERR_PROCID:
		result = dgettext(tt_err_domain,
				  "TT_ERR_PROCID\tThe process id passed is not valid.");
		break;
	      case TT_ERR_PROPLEN:
		result = dgettext(tt_err_domain,
				  "TT_ERR_PROPLEN\tThe property value passed is too long.");
		break;
	      case TT_ERR_PROPNAME:
		result = dgettext(tt_err_domain,
				  "TT_ERR_PROPNAME\tThe property name passed is syntactically invalid.");
		break;
	      case TT_ERR_PTYPE:
		result = dgettext(tt_err_domain,
				  "TT_ERR_PTYPE\tThe process type passed is not the name of an installed process type.");
		break;
	      case TT_ERR_DISPOSITION:
		result = dgettext(tt_err_domain,
				  "TT_ERR_DISPOSITION\tThe Tt_disposition value passed is not valid.");
		break;
	      case TT_ERR_SCOPE:
		result = dgettext(tt_err_domain,
				  "TT_ERR_SCOPE\tThe Tt_scope value passed is not valid.");
		break;
	      case TT_ERR_SESSION:
		result = dgettext(tt_err_domain,
				  "TT_ERR_SESSION\tThe session id passed is not the name of an active session.");
		break;
	      case TT_ERR_VTYPE:
		result = dgettext(tt_err_domain,
				  "TT_ERR_VTYPE\tThe value type name passed is not valid.");
		break;
	      case TT_ERR_NO_VALUE:
		result = dgettext(tt_err_domain,
				  "TT_ERR_NO_VALUE\tNo property value with the given name and number exists.");
		break;
	      case TT_ERR_INTERNAL:
		result = dgettext(tt_err_domain,
				  "TT_ERR_INTERNAL\tInternal error (bug)");
		break;
	      case TT_ERR_READONLY:
		result = dgettext(tt_err_domain,
				  "TT_ERR_READONLY\tThe attribute cannot be changed.");
		break;
	      case TT_ERR_NO_MATCH:
		result = dgettext(tt_err_domain,
				  "TT_ERR_NO_MATCH\tNo handler could be found for this message, and the disposition was not queue or start.");
		break;
	      case TT_ERR_UNIMP:
		result = dgettext(tt_err_domain,
				  "TT_ERR_UNIMP\tFunction not implemented.");
		break;
	      case TT_ERR_OVERFLOW:
		result = dgettext(tt_err_domain,
				  "TT_ERR_OVERFLOW\tToo many active messages (try again later).");
		break;
	      case TT_ERR_PTYPE_START:
		result = dgettext(tt_err_domain,
				  "TT_ERR_PTYPE_START\tAttempt to launch instance of ptype failed.");
		break;
	      case TT_ERR_CATEGORY:
		result = dgettext(tt_err_domain,
				  "TT_ERR_CATEGORY\tPattern object has no category set.");
		break;
	      case TT_ERR_APPFIRST:
		result = dgettext(tt_err_domain,
				  "TT_ERR_APPFIRST\tThis code should be unused.");
		break;
	      case TT_ERR_LAST:
		result = dgettext(tt_err_domain,
				  "TT_ERR_LAST\tThis code should be unused.");
		break;
	      case TT_STATUS_LAST:
		result = dgettext(tt_err_domain,
				  "TT_STATUS_LAST\tThis code should be unused.");
		break;
	      default:
		result = dgettext(tt_err_domain,"Unknown Tt_status value.");
	}
	
	result = _tt_strdup(result);
	return result;
#ifdef NO_I18N
#undef dgettext
#endif
}

Tt_status
_tt_pointer_error(void *pointer)
{
	if ((char *)pointer < _tt_api_status_page ||
	    (char *)pointer > _tt_api_status_page + (int)TT_STATUS_LAST) {
		return TT_OK;
	} else {
		return (Tt_status)((char *)pointer - _tt_api_status_page);
	}
}

Tt_status
_tt_int_error(int n)
{
	if (n>=0) {
		return TT_OK;
	} else {
		return (Tt_status) -n;
	}
}

void *
_tt_error_pointer(Tt_status s)
{
	return error_pointer(s);
}

int
_tt_error_int(Tt_status s)
{
	return error_int(s);
}

// The following two "secret" API calls exist because they
// were the only part of Link Manager being used by things
// in OpenWindows v3, so we had to continue supporting them
// even after LM was pulled.  They don't exist in any
// header file, so that we can continue to keep their
// existence a secret. RFM 05/28/91

extern "C" {
	int _tt_string_list_encode(const char **, unsigned char **);
	int _tt_string_list_decode(const unsigned char *, int, char ***);
}

/*
 * Encode this NULL-terminated string list into a byte string, point
 * *opaque_data_ptr at the malloc'd string, and return the length of
 * the byte string, or zero if the encoding failed.
 *
 * Caller is responsible for tt_free()ing *opaque_data_ptr.
 * strings.
 */
int
_tt_string_list_encode(const char **list, unsigned char **opaque_data_ptr)
{
	unsigned long bufsize;
	unsigned char *buf;
	XDR bufstream;
	char ***listaddr = (char ***)&list;
	
	bufsize = tt_xdr_sizeof((xdrproc_t)_tt_xdr_cstring_list, &list);

	if (0==bufsize) return 0;

	buf = (unsigned char *)_tt_malloc((size_t)bufsize);
	xdrmem_create(&bufstream, (char *)buf, (u_int)bufsize, XDR_ENCODE);
	if (!_tt_xdr_cstring_list(&bufstream, listaddr)) {
		return 0;
	}
	*opaque_data_ptr = buf;
	return (int)bufsize;
}

/*
 * Decode this opaque byte string into a NULL-terminated string list,
 * and return the number of strings put into the list.  Caller should
 * tt_free the string list, and all the strings in it as well.
 */
int
_tt_string_list_decode(const unsigned char *opaque_data, int opaque_data_len,
		       char ***list_ptr)
{
	int count;
	int i;
	char **tar;
	XDR bufstream;

	xdrmem_create(&bufstream, (char *)opaque_data,
		      (u_int)opaque_data_len, XDR_DECODE);
	if (!_tt_xdr_cstring_list(&bufstream, list_ptr)) return 0;

	tar = *list_ptr;
	while (*tar++);
	count = tar-*list_ptr-1; // Don't count the null at the end.
	tar = *list_ptr;

	// The XDR routine used genuine malloc to allocate the storage.
	// Use _tt_take to put all the storage elements in the storage
	// stack so tt_release will get 'em.

	_tt_take((caddr_t)tar);
	for (i=0;i<count;++i) {
		_tt_take(tar[i]);
	}
	return count;
}
