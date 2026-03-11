#ifndef lint
static  char sccsid[] = "@(#)cal_svc_procs.c 2.3 91/04/11 Copyr 1991 Sun Microsystems, Inc.";
#endif
	/* cal_svc_procs.c */

#include <stdio.h>
#include <rpc/rpc.h>
#include <signal.h>
#include <pwd.h>
#include "util.h"
#include "cal_rpc.h"

extern int errno;
extern char *cm_strdup();
extern struct passwd *fgetpwent();

int pnum;
char *hostname;

/*	Server Routines */

/*
 *		Read the passwd file, return entries in a linked list
 *
 */		
extern passwd_list *
readpwd_svc_1(name)
	char **name;
{
	static passwd_list result;
	FILE *f;
	list pwdlist;
	list *ptr;
	struct passwd *qtr;

	f = fopen("/etc/passwd", "r");
	if (f==NULL) {
		result.errno = errno;
		return(&result);
	}
	
	xdr_free(xdr_passwd_list, &result); 

	ptr = &result.passwd_list_u.list;
	while ((qtr = fgetpwent(f)) != NULL) {   
		if (strcmp (*name, qtr->pw_name)==0) {
			pwdlist = *ptr = (passwd_node *)
				malloc (sizeof (passwd_node));
			pwdlist->pw_name = cm_strdup (qtr->pw_name);
			pwdlist->pw_dir = cm_strdup (qtr->pw_dir);
			ptr = &pwdlist->next;
		}
	} 
	*ptr = NULL;


	result.errno = 0;

	fclose(f);

	return(&result);
}

/*
 *		Return the default location for .callog, so the
 *		client can read/write it; problem: find_directory
 *		takes the uid of the person calling so if there's
 *		no environment variable set, it will return the
 *		home directory loc of the caller.  Need to fix this.		
 */

extern return_loc *
lookup_file_loc_svc_1(user)
	User *user;
{
	static return_loc loc;

	printf("%s\n", (*user)->user_name);
	xdr_free(xdr_return_loc, &loc);

	loc.return_loc_u.loc = (Location) malloc(sizeof (location_node));
	loc.return_loc_u.loc->path = cm_strdup(find_directory());
	loc.return_loc_u.loc->error=0;

	loc.errno=0;
	return(&loc);
}

	
/*	Remembers program number & hostname of the callback from client */
extern Code *
register_notify_svc_1(doit)
	Doit *doit;
{
	pnum = (*doit)->proc;
	hostname = cm_strdup((*doit)->host);
	/* return pnum just to return a non-zero code */
	return((Code *)&pnum);	
}

extern Locked *
request_lock_svc_1(loc)
	Location *loc;
{}

extern Locked *
release_lock_svc_1(loc)
	Location *loc;
{}
	
