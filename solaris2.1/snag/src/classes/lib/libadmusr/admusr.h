/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _ADMUSR_H
#define _ADMUSR_H

#pragma	ident	"@(#)admusr.h	1.5	92/08/10 SMI"

#ifdef  __cplusplus
extern "C" {
#endif

/*
 * Constants for "delete" operation masks.
 */

#define PASSWD_OP	0x01
#define GROUP_OP	0x02
#define AUTOHOME_OP	0x04
#define ALIAS_OP	0x08
#define ALIASES_OP	0x10
#define CRED1_OP	0x20
#define CRED2_OP	0x40
#define ALL_OP		-1

/*
 * C language APIs to the methods:
 */

extern	int	usr_add_db_entries
			(int *err_code, int *err_clean, char *err_msg,
			 int ns_code, char *ns, char *domain, char *db_server,
			 char *username, char *gcos, char *epasswd, char *uid,
			 char *gid, char *groups, char *shell, char *min,
			 char *max, char *warn, char *inactive, char *expire,
			 char *home_server, char *home_path, char *auto_home,
			 char *mail_server, char *cred, char *pubkey,
			 char *eseckey, char *root_update);

extern	int	usr_modify_db_entries
			(int *err_code, int *err_clean, char *err_msg,
			 char *r_uid, char *r_home_server, char *r_home_path,
			 int ns_code, char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *username,
			 char *gcos, char *epasswd, char *uid, char *gid,
			 char *groups, char *shell, char *min, char *max,
			 char *warn, char *inactive, char *expire,
			 char *home_server, char *home_path, char *auto_home,
			 char *mail_server, char *cred, char *pubkey,
			 char *eseckey, char *root_update);

extern	int	usr_delete_db_entries
			(int *err_code, int *err_clean, char *err_msg,
			 char *username, char *uid, char *mail_server,
			 char *home_server, char *home_path, int op_mask,
			 int ns_code, char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *root_update);

extern	int	usr_view_db_entries
			(int *err_code, int *err_clean, char *err_msg,
			 int ns_code, char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *view,
			 char *username, char *gcos, char *sp_passwd,
			 char *epasswd, char *uid, char *gid, char *groups,
			 char *shell, char *min, char *max, char *warn,
			 char *inactive, char *expire, char *home_server,
			 char *home_path, char *auto_home, char	*mail_server,
			 char *cred);

extern	int	usr_add_user
			(int *err_code, int *err_clean, char *err_msg,
			 char *ns, char *domain, char *db_server,
			 char *username, char *gcos, char *sp_passwd,
			 char *passwd, char *uid, char *gid, char *groups,
			 char *shell, char *min, char *max, char *warn,
			 char *inactive, char *expire, char *home_create,
			 char *home_server, char *home_path, char *home_mode,
			 char *skel_path, char *auto_home, char *mail_server,
			 char *cred, char *root_update);

extern	int	usr_modify_user
			(int *err_code, int *err_clean, char *err_msg,
			 char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *username,
			 char *gcos, char *sp_passwd, char *passwd, char *uid,
			 char *gid, char *groups, char *shell, char *min,
			 char *max, char *warn, char *inactive, char *expire,
			 char *home_server, char *home_path, char *home_mode,
			 char *skel_path, char *auto_home, char *mail_server,
			 char *cred, char *root_update);

extern	int	usr_delete_user
			(int *err_code, int *err_clean, char *err_msg,
			 char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *delete_home,
			 char *delete_mbox, char *root_update);

extern	int	usr_view_user
			(int *err_code, int *err_clean, char *err_msg,
			 char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *view,
			 char *username, char *gcos, char *sp_passwd,
			 char *epasswd, char *uid, char *gid, char *groups,
			 char *shell, char *min, char *max, char *warn,
			 char *inactive, char *expire, char *home_server,
			 char *home_path, char *home_mode, char *auto_home,
			 char *mail_server, char *cred);

extern	int	usr_list_users
			(int *err_code, int *err_clean, char *err_msg,
			 char *ns, char *domain, char *db_server, char *view,
			 int *nitems);

extern	int	usr_next_user
			(int *err_code, int *err_clean, char *err_msg,
			 char *ns, char *domain, char *db_server, char *view,
			 char **username, char **gcos, char **sp_passwd,
			 char **epasswd, char **uid, char **gid, char **groups,
			 char **shell, char **min, char **max, char **warn,
			 char **inactive, char **expire, char **home_server,
			 char **home_path, char **home_mode, char **auto_home,
			 char **mail_server, char **cred);

#ifdef  __cplusplus
}
#endif

#endif /* !_ADMUSR_H */

