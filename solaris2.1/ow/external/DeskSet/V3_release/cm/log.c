#ifndef lint
static  char sccsid[] = "@(#)log.c 2.8 91/02/25 Copyr 1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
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

#include <stdio.h>
#include <errno.h>
#include <pwd.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <rpc/rpc.h>
#include "util.h"
#include "appt.h"
#include "lexer.h"
#include "log.h"

char		*current_owner;
extern char	*pgname;
static char	*spool_dir = DEFAULT_DIR;

int yyylineno;

yyyerror(s)
         char *s;
{
        (void)fprintf (stderr, "%s\n", s);
        (void)fprintf (stderr, "at line %d\n", yyylineno);
/*
        exit(-1);
*/
}
 
extern int
report_err(s)
         char *s;
{
         (void)fprintf (stderr, s);
/*
         exit (-1);
*/
}

static void
periodtostr(i, q)
	Interval i; char *q;
{
	if (q==NULL) return;
	q[0]=NULL;
	switch (i) {
		case single:
			cm_strcpy (q, "single");
			break;
		case daily:
			cm_strcpy (q, "daily");
			break;
		case weekly:
			cm_strcpy (q, "weekly");
			break;
		case biweekly:
			cm_strcpy (q, "biweekly");
			break;
		case monthly:
			cm_strcpy (q, "monthly");
			break;
		case yearly:
			cm_strcpy (q, "yearly");
			break;
		default:
			cm_strcpy (q, "single");
			break;
	}
}

static
privacytostr(p, q)
	Privacy_Level p; char *q;
{
	if (q==NULL) return;
	q[0]=NULL;
	switch(p) {
	case public:
		cm_strcpy(q, "public");
		break;
	case private:
		cm_strcpy(q, "private");
		break;
	case semiprivate:
		cm_strcpy(q, "semiprivate");
		break;
	default:
		cm_strcpy(q, "public");
		break;
	}
}

static
apptstatustostr(p, q)
	Appt_Status p; char *q;
{
	if (q==NULL) return;
	q[0]=NULL;
	switch(p) {
	case active:
		cm_strcpy(q, "active");
		break;
	case pendingAdd:
		cm_strcpy(q, "pendingAdd");
		break;
	case pendingDelete:
		cm_strcpy(q, "pendingDelete");
		break;
	case committed:
		cm_strcpy(q, "committed");
		break;
	case cancelled:
		cm_strcpy(q, "cancelled");
		break;
	case completed:
		cm_strcpy(q, "completed");
		break;
	default:
		cm_strcpy(q, "active");
		break;
	}
}

static
tagstostr(p, q)
	Event_Type p; char *q;
{
	if (q==NULL) return;
	q[0]=NULL;
	switch(p) {
	case appointment:
		cm_strcpy(q, "appointment");
		break;
	case reminder:
		cm_strcpy(q, "reminder");
		break;
	case otherTag:
		cm_strcpy(q, "otherTag");
		break;
	case holiday:
		cm_strcpy(q, "holiday");
		break;
	case toDo:
		cm_strcpy(q, "toDo");
		break;
	default:
		cm_strcpy(q, "appointment");
		break;
	}
}
	
	
extern char *
find_directory(who)
	char *who;
{
        struct passwd   *pw=NULL;
        char            *buf=NULL;
 
        pw = getpwnam(who);
        if (pw == NULL) {
		fprintf (stderr, "Can't find home directory\n");
		return (NULL);
	}
	buf = (char *) ckalloc (cm_strlen(pw->pw_dir) + 2);
	cm_strcpy (buf, pw->pw_dir);
        return (buf);
}

static char *
get_fname (dir,fname,who)
	char *dir; char *fname; char *who;
{
	char *buf;

	buf = (char *) ckalloc (cm_strlen(dir) + cm_strlen(fname) + cm_strlen(who) + 3);
	if (buf != NULL)
		sprintf (buf, "%s/%s.%s", dir, fname, who);
        return (buf);
}

extern char *
get_log(who)
	char *who;
{
	return (get_fname (spool_dir, DEFAULT_LOG, who));
}
 
extern char *
get_bak(who)
	char *who;
{
	return (get_fname (spool_dir, DEFAULT_BAK, who));
}
 
extern char *
get_tmp(who)
	char *who;
{
	return (get_fname (spool_dir, DEFAULT_TMP, who));
}

extern void
unlock_log(fd)
	int fd;
{
	lockf(fd, F_ULOCK, 0);
}

extern int
lock_log(fd)
	int fd;
{
	int i;
	int tries=3;
	int locked=0;
	
	for (i=0; i<tries; i++) {
		locked = lockf(fd, F_TLOCK, 0);
		if (locked) {
			sleep(1);
		}
		else return(locked);
	}
	return(locked);
}

extern int
start_log(target, file)
	char *target;
	char *file;	/* .callog | .caltemp */
{
	struct tm *tm;
	char	*name;
	int	uid;
	int	fd;
	int	tmval;
	char	*tmstr;
	FILE	*f;

	if ((name = str_to_name (target)) == NULL)
		return(CERROR);
	else
	{
		struct stat info;
		struct passwd *pw = getpwnam (name);

		/* ZZZ: we are blindly assumed that it is user's machine. */
		free (name);
		if (pw == NULL)
			return(PWERROR);
		uid = pw->pw_uid;
	}

	/* If the file ownership is incorrect; the file will be renamed to
	 * prevent a Trojan horse.  Also, self-corrects the file permission.
	 */
	check_mode(file, uid, daemon_gid, DEFAULT_MODE);

	f = fopen(file, "r");
	if (f == NULL) {
		/* Read by owner and Read/Write by group (gid must be daemon) */
		fd = open(file, O_WRONLY|O_CREAT, DEFAULT_MODE);
		if (fd < 0) {
			fd = errno;
			fprintf(stderr,"%s: unable to open log file %s\n",
				pgname, file);
			errno = fd;
			perror("reason:");
			return(CERROR);
		}

		set_mode(file, uid, daemon_gid, DEFAULT_MODE);

		tmval = time((time_t *) 0);
		tm = localtime((time_t*)&tmval);
		tmstr  = asctime(tm);
		tmstr[24] = NULL;		/* strip off CR */

		if ((f = fdopen(fd, "w")) == NULL)
			fprintf (stderr, "%s: fdopen failed\n", pgname);
		if (fputs("Version: 1\n", f)==EOF) {
			perror(pgname);
			(void) fclose(f);
			return(CERROR);
		}
	  	if (fputs("**** start of log on ", f)==EOF) {
			perror(pgname);
			(void) fclose(f);
			return(CERROR);
		}
	  	if (fputs(tmstr, f)==EOF) {
			perror(pgname);
			(void) fclose(f);
			return(CERROR);
		}
	  	if (fputs(" ****\n\n", f)==EOF) {
			perror(pgname);
			(void) fclose(f);
			return(CERROR);
		}
	  	if (fclose(f)==EOF) {
			perror(pgname);
			(void) fclose(f);
			return(CERROR);
		}
	  	f = fopen(file, "r");
		if (f==NULL) {
			fprintf(stderr, "%s: unable to open log file %s\n",
				pgname, file);
			return(CERROR);
		}
	}
	setinput(f);
	/* THIS IS GROSS, COMMUNICATING THRU A GLOBAL */
	if (current_owner != NULL) {
		free(current_owner);
		current_owner = NULL;
	}
	current_owner = (char *)cm_strdup(target);
	if (yyyparse() == -1) {
		fprintf(stderr, "%s: unable to parse %s\n", pgname, file);
/*
		Close is done by lexer.
		if (fclose(f)==EOF) {
			perror(pgname);
		}
*/
		return(CERROR);
	}
/*
	Close is done by lexer.
	if (fclose(f)==EOF) {
		perror(pgname);
		return(CERROR);
	}
*/
	return(0);
}

extern int
append_log (file, appt, action)
	char *file; Appt *appt; Transaction action;
{
	FILE	*f;
	int	ecode;
	char	buff[256];

	if ((f = fopen(file, "a")) != NULL) {
		ecode = append_log_internal (f, appt, action);
		if (ecode!=0)
			perror(pgname);
		if (fclose(f)==EOF) {
			perror(pgname);
			return(CERROR);
		}
		if (ecode==0)
			return(ecode);
	}
	cm_strcpy(buff, pgname);
	cm_strcat(buff, ": ");
	cm_strcat(buff, file);
	perror(buff);
	return(CERROR);
}

extern int
append_log_internal (f, appt, action)
	FILE *f; Appt *appt; Transaction action;
{
	int fd, locked=0;
	char *tmstr;

	fd=0; locked=0;
	tmstr = ctime (&appt->appt_id.tick);
	tmstr[24] = NULL;		/* strip off CR */

	fd = fileno(f);   
/*	locked = lock_log(fd);   */
	if (locked!=0) {
		fprintf(stderr, "encountered locking problem during add.\n");
		return(CERROR);
	}

	switch (action) {
	case add:
		if (fprintf(f, "(add \"%s\" ", tmstr)==EOF) {
			return(CERROR);
		}
		if (fprintf(f, "key: %d ", appt->appt_id.key)==EOF) {
			return(CERROR);
		}
		if (appt->what) {
			char *temp = cr_to_str(appt->what);
			if (fprintf(f, "what: \"%s\" ", temp)==EOF) {
				free(temp);
				return(CERROR);
			}
			free(temp);
		}
		if (appt->client_data) {
			if (fprintf(f, "details: \"%s\" ", appt->client_data)==EOF)
				return(CERROR);
		}
		if (appt->duration) {
			if (fprintf (f, "duration: %d ", appt->duration)==EOF)
				return(CERROR);
		}
		tmstr[0]=NULL;  
		periodtostr (appt->period.period, tmstr);
		if (fprintf (f, "period: %s ", tmstr)==EOF) {
			return(CERROR);
		}
		if (fprintf (f, "ntimes: %d ", appt->ntimes)==EOF) {
			return(CERROR);
		}
		if (appt->exception != NULL) {
			struct Except *e = appt->exception;
			if (fprintf(f, "exceptions: (")==EOF) {
				return(CERROR);
			}
			while(e != NULL) {
				if (fprintf(f, "%d ", e->ordinal)==EOF) {
					return(CERROR);
				}
				e = e->next;
			}
			if (fprintf(f, ") ")==EOF) {
				return(CERROR);
			}
		}
/*
		if (appt->mailto != NULL && cm_strlen(appt->mailto)) {
			if (fprintf(f, "mailto: \"%s\" ", appt->mailto)==EOF) {
				return(CERROR);
			}
		}
*/
		if (appt->author != NULL) {
			if (fprintf(f, "author: \"%s\" ", appt->author)==EOF) {
				return(CERROR);
			}
		}
		if (appt->attr != NULL) {
			struct Attribute *item = appt->attr;
			if (fprintf(f, "attributes: (")==EOF) {
				return(CERROR);
			}
			while(item != NULL) {
				if (fprintf(f, "(\"%s\",\"%s\",\"%s\")",
					item->attr, item->value, item->clientdata)==EOF) {
					return(CERROR);
				}
				item = item->next;
			}
			if (fprintf(f, ") ")==EOF) {
				return(CERROR);
			}
		}
		if (appt->tag != NULL) {
			struct Tag *item = appt->tag;
			if (fprintf(f, "tags: (")==EOF) {
				return(CERROR);
			}
			while(item != NULL) {
				tmstr[0]=NULL;
				tagstostr(item->tag, tmstr);
				if (fprintf(f, "(%s , %d)", tmstr, item->showtime)==EOF){
					return(CERROR);
				}
				item = item->next;
			}
			if (fprintf(f, ") ")==EOF) {
				return(CERROR);
			}
		}


		tmstr[0]=NULL;
		apptstatustostr(appt->appt_status, tmstr);
		if (fprintf(f, "apptstat: %s ", tmstr)==EOF) {
			return(CERROR);
		}

		tmstr[0]=NULL;
		privacytostr(appt->privacy, tmstr);
		if (fprintf(f, "privacy: %s ", tmstr)==EOF) {
			return(CERROR);
		}
		
		if (fprintf (f, ")\n")==EOF) {
			return(CERROR);
		}
		break;    
	case cm_remove:
		if (fprintf (f, "(remove \"%s\" key: %d)\n", tmstr, appt->appt_id.key)==EOF) {
			return(CERROR);
		}
		break;    
	default:
		break;    
	}
/*	unlock_log(fd);		*/
	return(0);
}

extern int
append_access_log(file, types, lists)
char *file;
int  *types;
Access_Entry *lists[];
{
	int ecode;
	int i;
	FILE *f;
	char buff[256];

	if ((f = fopen(file, "a")) != NULL) {
		while (*types != 0)
		{
			ecode = append_access_log_internal(f,
						*lists++, *types++);
			if (ecode!=0) {
				perror(pgname);
				break;
			}
		}
		if (fclose(f)==EOF) {
			perror(pgname);
			return(CERROR);
		}
		return(ecode);
	}
	cm_strcpy(buff, pgname);
	cm_strcat(buff, ": ");
	cm_strcat(buff, file);
	perror(buff);
	return(CERROR);
}

extern int
append_access_log_internal(f, p, type)
	FILE *f; Access_Entry *p; int type;
{
	char	*p_type;

	if (type == access_read)
		p_type = "read";
	else if (type == access_write)
		p_type = "write";
	else if (type == access_delete)
		p_type = "delete";
	else if (type == access_exec)
		p_type = "exec";
	else
		return(0);

	if (fprintf(f, "(access %s ", p_type)==EOF) {
		return(CERROR);
	}

	while(p!=NULL) {
		if (fprintf(f, "\"%s\" ", p->who)==EOF) {
			return(CERROR);
		}
		p = p->next;
	}
	if (fprintf(f, ")\n")==EOF) {
		return(CERROR);
	}
	return(0);
}
