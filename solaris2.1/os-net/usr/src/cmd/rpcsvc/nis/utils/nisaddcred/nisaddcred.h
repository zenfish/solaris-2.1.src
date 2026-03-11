/*
 *
 * @(#)nisaddcred.h	1.4 92/04/24   Copyright 1992 Sun Microsystems Inc.
 *
 */

#define	MAXIPRINT	(11)	/* max length of printed integer */

#define CRED_TABLE "cred.org_dir"
extern nis_object *init_entry(void);
extern char* default_principal(char*);
extern char* program_name;
extern uid_t my_uid;
extern nis_name my_nisname;
extern char* my_host;
extern char* my_group;
