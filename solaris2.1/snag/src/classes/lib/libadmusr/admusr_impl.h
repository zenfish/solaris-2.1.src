/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _ADMUSR_IMPL_H
#define _ADMUSR_IMPL_H

#pragma	ident	"@(#)admusr_impl.h	1.7	92/10/01 SMI"

#include "cl_user_errs.h"

#ifdef  __cplusplus
extern "C" {
#endif

/*
 * Name service numeric constants.
 */

#define USR_UNSPECIFIED	0
#define USR_UFS		1
#define USR_NIS		2
#define USR_NIS_PLUS	3

/*
 * Required argument flags.
 */

#define USR_FSCOPE_REQ	0x01	/* Name service req.: ufs, NIS, NIS+ */
#define USR_LSCOPE_REQ	0x02	/* Name service req.: ufs, NIS+ */
#define USR_CID_REQ	0x04	/* CURR_UID and/or CURR_USERNAME PARs req. */
#define USR_NID_REQ	0x08	/* USERNAME, UID, GCOS, and PASSWD PARs req. */

/*
 * Mail alias constants.
 */

#define USR_ALIAS_SEP	  "@"
#define USR_ALIAS_FMT	  "%s" USR_ALIAS_SEP "%s"

/*
 * Automount constants.
 */

#define USR_AUTO_SEP	  ":"
#define USR_AUTO_FMT	  "%s" USR_AUTO_SEP "%s"

/*
 * Other constants.
 */

#define USR_MAXFIELDLEN   1024	  /* Maximum attribute length */
#define USR_DOT		  '.'	  /* NIS+ name separator */

#define USR_MBOX_PREFIX	  "/var/mail/"	/* Default mail box location */

/*
 * Macros for operating on strings that accept NULL pointers.
 */

#define ZSTRCMP(s1, s2) (s1 == NULL ? (s2 == NULL ? 0 : -1) \
				    : (s2 == NULL ? 1 : strcmp(s1, s2)))

#define ZVAL(s)		(s == NULL ? CL_USER_ERRS(USR_NULL) : s)

#define ZSTRCPY(s1, s2)	if (s1 != NULL) {			\
				if (s2 != NULL) {		\
					strcpy(s1, s2);		\
				} else {			\
					*s1 = NULL;		\
				}				\
			}

/*
 * Macros for switching between space and comma separators in a list.
 */

#define USR_SPACE	  " "
#define USR_COMMA	  ","
#define USR_GROUP_SEPS	  USR_SPACE USR_COMMA  /* Group list name separators */

#define USR_COMMA_SEP(s) _usr_switch_sep(s, USR_SPACE, USR_COMMA)
#define USR_SPACE_SEP(s) _usr_switch_sep(s, USR_COMMA, USR_SPACE)

/*
 * Function declarations.
 */

extern	void	_usr_u2a
			(u_int u, int min_len, char *p);

extern	int	_usr_strsplit
			(char *s, char *split, char *t1, char *t2);

extern	void	_usr_switch_sep
			(char *s, char *original_sep, char *final_sep);

extern	int	_usr_ns2code
			(int *ecode, char **arg1, int *ns_code, char *ns);

extern	int	_usr_get_input
			(int *err_code, char **err_msg, char **arg1, int *arg2,
			 char **ns, char **domain, char **db_server,
			 char **username, char **gcos, char **sp_passwd,
			 char **passwd, char **epasswd, char **uid, char **gid,
			 char **groups, char **shell, char **min, char **max,
			 char **warn, char **inactive, char **expire,
			 char **home_server, char **home_path, char **home_mode,
			 char **skel_path, char **auto_home, char **mail_server,
			 char **cred, char **cuid, char **cusername,
			 char **home_create, char **delete_home,
			 char **delete_mbox, char **root_update, char **view,
			 char **publickey, char **esecretkey);

extern	int	_usr_validate_input
			(int flags, int *err_code, char **err_msg, char **arg1,
			 int *arg2, int *ns_code, char *ns, char *domain,
			 char *db_server, char *username, char *gcos,
			 char *sp_passwd, char *passwd, char *uid, char *gid,
			 char *groups, char *shell, char *min, char *max,
			 char *warn, char *inactive, char *expire,
			 char *home_server, char *home_path, char *home_mode,
			 char *skel_path, char *auto_home, char *mail_server,
			 char *cred, char *cuid, char *cusername,
			 char *home_create, char *delete_home,
			 char *delete_mbox, char *root_update, char *view);

extern	int	_usr_supply_defaults
			(int ns_code, char *def_view, char **ns, char **domain,
			 char **db_server, char **username, char **gcos,
			 char **sp_passwd, char **passwd, char **uid,
			 char **gid, char **groups, char **shell, char **min,
			 char **max, char **warn, char **inactive,
			 char **expire, char **home_server, char **home_path,
			 char **home_mode, char **skel_path, char **auto_home,
			 char **mail_server, char **cred, char **cuid,
			 char **cusername, char **home_create,
			 char **delete_home, char **delete_mbox,
			 char **root_update, char **view);

extern	int	_usr_gen_cred
			(int *err, char *cname, char *netname, char *username,
			 char *uid, char *domain);

extern	int	_usr_gen_keys
			(int *err, char *pubkey, char *seckey, char *eseckey,
			 char *sp_passwd, char *passwd);

extern	int	_usr_encrypt_password
			(char *sp_passwd, char *passwd, char *epasswd);

extern	int	_usr_todaydays
			(int *err, char *ndays);

extern	int	_usr_date2days
			(int *err, char *cdate, char *ndays);

extern	int	_usr_days2date
			(int *err, char *ndays, char *cdate);

#ifdef  __cplusplus
}
#endif

#endif /* !_ADMUSR_IMPL_H */

