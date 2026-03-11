/*-*-C++-*-
 * Tool Talk Database Manager (DM) - dm_server.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * This file contains the declaration of structures for rpc calls to the database
 * server.
 *
 */

#if _TT_DBSERVER

#ifndef  _TT_DM_SERVER_H
#define  _TT_DM_SERVER_H

#include <isam.h>
#include <rpc/rpc.h>
#include <util/tt_string.h>

/* declarations for keydesc */

typedef struct keypart keypart;
bool_t xdr_keypart(XDR*, keypart*);

typedef struct keydesc keydesc;
bool_t xdr_keydesc(XDR*, keydesc*);

/* declaration for structure containing results of NetISAM operations */

struct _Tt_isam_results {
	int result;
	int iserrno;
};
typedef struct _Tt_isam_results _Tt_isam_results;
bool_t xdr__Tt_isam_results(XDR*, _Tt_isam_results*);

/* structure containing arguments for NetISAM isaddindex operation */

struct _Tt_isaddindex_args {
	int isfd;
	keydesc *key;
};
typedef struct _Tt_isaddindex_args _Tt_isaddindex_args;
bool_t xdr__Tt_isaddindex_args(XDR*, _Tt_isaddindex_args*);

/* structure containing arguments for NetISAM isbuild operation */

struct _Tt_isbuild_args {
	char *path;
	int reclen;
	keydesc *key;
	int mode;
	int isreclen;
};
typedef struct _Tt_isbuild_args _Tt_isbuild_args;
bool_t xdr__Tt_isbuild_args(XDR*, _Tt_isbuild_args*);

/* structure containing arguments for NetISAM iscntl operation */

struct _Tt_iscntl_args {
	int isfd;
	int func;
	struct {
		u_int arg_len;
		char *arg_val;
	} arg;
};
typedef struct _Tt_iscntl_args _Tt_iscntl_args;
bool_t xdr__Tt_iscntl_args(XDR*, _Tt_iscntl_args*);

struct _Tt_iscntl_results {
	int result;
	int iserrno;
	struct {
		u_int arg_len;
		char *arg_val;
	} arg;
};
typedef struct _Tt_iscntl_results _Tt_iscntl_results;
bool_t xdr__Tt_iscntl_results(XDR*, _Tt_iscntl_results*);

/* structure containing arguments for NetISAM isdelrec operation */

struct _Tt_isdelrec_args {
	int isfd;
	long recnum;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
};
typedef struct _Tt_isdelrec_args _Tt_isdelrec_args;
bool_t xdr__Tt_isdelrec_args(XDR*, _Tt_isdelrec_args*);

/* structure containing arguments for NetISAM isopen operation */

struct _Tt_isopen_args {
	char *path;
	int mode;
};
typedef struct _Tt_isopen_args _Tt_isopen_args;
bool_t xdr__Tt_isopen_args(XDR*, _Tt_isopen_args*);

/* structure containing arguments for NetISAM isread operation */

struct _Tt_isread_args {
	int isfd;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
	int mode;
	long isrecnum;
};
typedef struct _Tt_isread_args _Tt_isread_args;
bool_t xdr__Tt_isread_args(XDR*, _Tt_isread_args*);

/* structure containing results for NetISAM isread operation */

struct _Tt_isread_results {
	_Tt_isam_results isresult;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
	int isreclen;
	long isrecnum;
};
typedef struct _Tt_isread_results _Tt_isread_results;
bool_t xdr__Tt_isread_results(XDR*, _Tt_isread_results*);

/* structure containing arguments for NetISAM isrewrec operation */

struct _Tt_isrewrec_args {
	int isfd;
	long recnum;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
};
typedef struct _Tt_isrewrec_args _Tt_isrewrec_args;
bool_t xdr__Tt_isrewrec_args(XDR*, _Tt_isrewrec_args*);

/* structure containing arguments for NetISAM isstart operation */

struct _Tt_isstart_args {
	int isfd;
	keydesc *key;
	int key_len;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
	int mode;
};
typedef struct _Tt_isstart_args _Tt_isstart_args;
bool_t xdr__Tt_isstart_args(XDR*, _Tt_isstart_args*);

/* structure containing arguments for test and set operation */

struct _Tt_test_and_set_args {
	int isfd;
	keydesc *key;
	int key_len;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
};
typedef struct _Tt_test_and_set_args _Tt_test_and_set_args;
bool_t xdr__Tt_test_and_set_args(XDR*, _Tt_test_and_set_args*);

/* structure containing results of test and set operation */

struct _Tt_test_and_set_results {
	_Tt_isam_results isresult;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
	int isreclen;
	long isrecnum;
};
typedef struct _Tt_test_and_set_results _Tt_test_and_set_results;
bool_t xdr__Tt_test_and_set_results(XDR*, _Tt_test_and_set_results*);

/* structure containing a list of transaction records */

typedef struct _Tt_trans_record *_Tt_trans_record_list;
bool_t xdr__Tt_trans_record_list(XDR*, _Tt_trans_record_list*);

struct _Tt_trans_record {
	int newp;
	long recnum;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
	_Tt_trans_record_list next;
};
typedef struct _Tt_trans_record _Tt_trans_record;
bool_t xdr__Tt_trans_record(XDR*, _Tt_trans_record*);

/* structure containing arguments for the transaction operation */

struct _Tt_transaction_args {
	int isfd;
	_Tt_trans_record_list recs;
};
typedef struct _Tt_transaction_args _Tt_transaction_args;
bool_t xdr__Tt_transaction_args(XDR*, _Tt_transaction_args*);

/* structure containing arguments for the NetISAM iswrite operation */

struct _Tt_iswrite_args {
	int isfd;
	struct {
		u_int rec_len;
		char *rec_val;
	} rec;
};
typedef struct _Tt_iswrite_args _Tt_iswrite_args;
bool_t xdr__Tt_iswrite_args(XDR*, _Tt_iswrite_args*);

/* structure containing arguments for the setoiduser operation */

struct _Tt_oidaccess_args {
	int isfd;
	struct {
		u_int key_len;
		const char *key_val;
	} key;
	short value;
};
typedef struct _Tt_oidaccess_args _Tt_oidaccess_args;
bool_t xdr__Tt_oidaccess_args(XDR*, _Tt_oidaccess_args*);

struct _Tt_oidaccess_results {
	uid_t uid;
	gid_t group;
	mode_t mode;
	int result;
	int iserrno;
};
typedef struct _Tt_oidaccess_results _Tt_oidaccess_results;
bool_t xdr__Tt_oidaccess_results(XDR*, _Tt_oidaccess_results*);

struct _Tt_prop {
	struct {
		u_int propname_len;
		char *propname_val;
	} propname;
	long recnum;
	struct {
		u_int value_len;
		char *value_val;
	} value;
};
typedef struct _Tt_prop _Tt_prop;
bool_t xdr__Tt_prop(XDR*, _Tt_prop*);

typedef struct {
	u_int props_len;
	_Tt_prop *props_val;
} _Tt_prop_array;

struct _Tt_spec_props {
	int isfd;
	keydesc *key;
	int key_len;
	struct {
		u_int oidkey_len;
		const char *oidkey_val;
	} oidkey;
	_Tt_prop_array props;
	int result;
	int iserrno;
};
typedef struct _Tt_spec_props _Tt_spec_props;
bool_t xdr__Tt_spec_props(XDR*, _Tt_spec_props*);

struct _Tt_session_args {
	int isfd;
	keydesc *key;
	int key_len;
	struct {
		u_int oidkey_len;
		const char *oidkey_val;
	} oidkey;
	struct {
		u_int session_len;
		char *session_val;
	} session;
};
typedef struct _Tt_session_args _Tt_session_args;
bool_t xdr__Tt_session_args(XDR*, _Tt_session_args*);

#define TT_DBSERVER_PROG 	((u_long)100083)
#define TT_DBSERVER_VERS 	((u_long)1)
#define _TT_MIN_AUTH_LEVEL 	((u_long)1)
#define _TT_ISADDINDEX 		((u_long)2)
#define _TT_ISBUILD 		((u_long)3)
#define _TT_ISCLOSE 		((u_long)4)
#define _TT_ISCNTL 		((u_long)5)
#define _TT_ISDELREC 		((u_long)6)
#define _TT_ISERASE 		((u_long)7)
#define _TT_ISOPEN 		((u_long)8)
#define _TT_ISREAD 		((u_long)9)
#define _TT_ISREWREC 		((u_long)10)
#define _TT_ISSTART 		((u_long)11)
#define _TT_ISWRITE 		((u_long)12)
#define _TT_TEST_AND_SET 	((u_long)13)
#define _TT_TRANSACTION 	((u_long)14)
#define _TT_MFS 		((u_long)15)
#define _TT_GETOIDACCESS	((u_long)16)
#define _TT_SETOIDUSER 		((u_long)17)
#define _TT_SETOIDGROUP		((u_long)18)
#define _TT_SETOIDMODE 		((u_long)19)
#define _TT_READSPEC		((u_long)20)
#define _TT_WRITESPEC		((u_long)21)
#define _TT_ADDSESSION		((u_long)22)
#define _TT_DELSESSION		((u_long)23)
#define _TT_GETTYPE		((u_long)24)

#ifdef _TT_DBCLIENT_SIDE

extern int *_tt_min_auth_level_1(char**, CLIENT*, clnt_stat *status);
extern _Tt_isam_results *_tt_isaddindex_1(_Tt_isaddindex_args*, CLIENT*);
extern _Tt_isam_results *_tt_isbuild_1(_Tt_isbuild_args*, CLIENT*);
extern _Tt_isam_results *_tt_isclose_1(int*, CLIENT*);
extern _Tt_iscntl_results *_tt_iscntl_1(_Tt_iscntl_args*, CLIENT*);
extern _Tt_isam_results *_tt_isdelrec_1(_Tt_isdelrec_args*, CLIENT*);
extern _Tt_isam_results *_tt_iserase_1(char**, CLIENT*);
extern _Tt_isam_results *_tt_isopen_1(_Tt_isopen_args*, CLIENT*);
extern _Tt_isread_results *_tt_isread_1(_Tt_isread_args*, CLIENT*);
extern _Tt_isam_results *_tt_isrewrec_1(_Tt_isrewrec_args*, CLIENT*);
extern _Tt_isam_results *_tt_isstart_1(_Tt_isstart_args*, CLIENT*);
extern _Tt_isam_results *_tt_iswrite_1(_Tt_iswrite_args*, CLIENT*);
extern _Tt_test_and_set_results *_tt_test_and_set_1(_Tt_test_and_set_args*,
						    CLIENT*);
extern _Tt_isam_results *_tt_transaction_1(_Tt_transaction_args*, CLIENT*);
extern char **_tt_mfs_1(char**, CLIENT*);
extern _Tt_oidaccess_results *_tt_getoidaccess_1(_Tt_oidaccess_args*, CLIENT*);
extern _Tt_isam_results *_tt_setoiduser_1(_Tt_oidaccess_args*, CLIENT*);
extern _Tt_isam_results *_tt_setoidgroup_1(_Tt_oidaccess_args*, CLIENT*);
extern _Tt_isam_results *_tt_setoidmode_1(_Tt_oidaccess_args*, CLIENT*);
extern _Tt_spec_props *_tt_readspec_1(_Tt_spec_props*, CLIENT*);
extern _Tt_isam_results *_tt_writespec_1(_Tt_spec_props*, CLIENT*);
extern _Tt_isam_results *_tt_addsession_1(_Tt_session_args*, CLIENT*);
extern _Tt_isam_results *_tt_delsession_1(_Tt_session_args*, CLIENT*);
extern _Tt_spec_props *_tt_gettype_1(_Tt_spec_props*, CLIENT*);

#else

extern int *_tt_min_auth_level_1(char**);
extern _Tt_isam_results *_tt_isaddindex_1(_Tt_isaddindex_args*);
extern _Tt_isam_results *_tt_isbuild_1(_Tt_isbuild_args*);
extern _Tt_isam_results *_tt_isclose_1(int*);
extern _Tt_iscntl_results *_tt_iscntl_1(_Tt_iscntl_args*);
extern _Tt_isam_results *_tt_isdelrec_1(_Tt_isdelrec_args*);
extern _Tt_isam_results *_tt_iserase_1(char**);
extern _Tt_isam_results *_tt_isopen_1(_Tt_isopen_args*);
extern _Tt_isread_results *_tt_isread_1(_Tt_isread_args*);
extern _Tt_isam_results *_tt_isrewrec_1(_Tt_isrewrec_args*);
extern _Tt_isam_results *_tt_isstart_1(_Tt_isstart_args*);
extern _Tt_isam_results *_tt_iswrite_1(_Tt_iswrite_args*);
extern _Tt_test_and_set_results *_tt_test_and_set_1(_Tt_test_and_set_args*);
extern _Tt_isam_results *_tt_transaction_1(_Tt_transaction_args*);
extern char **_tt_mfs_1(char**);
extern _Tt_oidaccess_results *_tt_getoidaccess_1(_Tt_oidaccess_args*);
extern _Tt_isam_results *_tt_setoiduser_1(_Tt_oidaccess_args*);
extern _Tt_isam_results *_tt_setoidgroup_1(_Tt_oidaccess_args*);
extern _Tt_isam_results *_tt_setoidmode_1(_Tt_oidaccess_args*);
extern _Tt_spec_props *_tt_readspec_1(_Tt_spec_props*);
extern _Tt_isam_results *_tt_writespec_1(_Tt_spec_props*);
extern _Tt_isam_results *_tt_addsession_1(_Tt_session_args*);
extern _Tt_isam_results *_tt_delsession_1(_Tt_session_args*);
extern _Tt_spec_props *_tt_gettype_1(_Tt_spec_props*);

extern const char *_TT_LOG_FILE;

// Here follow a bunch of common declarations for dbserver components.
// They really should have their own file. (dbserver_commmon.h?)

#define _TT_MAX_ISFD  128

/* structure containing info open ISAM files: full path and opener's uids */
struct _Tt_db_info {
	_Tt_string	db_path;
	int		opener_uid;
	int		open_mode;	// mode file was opened with
	int		client_has_open; // 1 iff we think somebodys using it
	int		server_has_open; // 1 iff we opened it
	int		reftime;	 // "time" of last reference for LRU
};

int cached_isopen(const char *filepath, int mode);
int cached_isclose(int isfd);

#endif /* _TT_DBCLIENT_SIDE */


#endif /* _TT_DBSERVER */

#endif /* _TT_DM_SERVER_H */
