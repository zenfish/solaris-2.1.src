/*
 *  Tool Talk Database Server - dm_server_svc.cc
 *
 *  Copyright (c) 1989 Sun Microsystems, Inc.
 *
 *  This file contains the db server main rpc program _tt_dbserver_prog_1.
 */

#include "tt_options.h"
#include "util/tt_new.h"
#include "util/copyright.h"
#include "dm_access_cache.h"
#include "dm/dm_server.h"
#include "dm/dm_key_desc.h"
#include "dm/dm_mfs.h"
#include "dm/dm.h"
#include "util/tt_log.h"
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
/* HACK: C++2.1 beta unistd.h declares setuid differently from stdlib.h
 * and sysent.h [unistd.h is arguably right, but outnumbered.]  #define
 * away the declaration here.
 */
#define setuid _Tt_unused
#include <unistd.h>
#undef setuid 

#if defined(sgi)
#include <getopt.h>
#endif

/*
 * Hide the broken prototypes in the SVr4 C++ rpc header files.
 */
#if defined(SVR4)
#define pmap_unset		_Tt_undeclare_pmap_unset
#endif /* SVR4 */
#include <rpc/pmap_clnt.h>
#if defined(SVR4)
#undef pmap_unset
extern "C" bool_t pmap_unset (u_long, u_long);
#endif /* SVR4 */

#if defined(SVR4)
#define svcudp_create		_Tt_undeclare_svcudp_create
#define svctcp_create		_Tt_undeclare_svctcp_create
#define svc_register		_Tt_undeclare_svc_register
#include <rpc/svc_soc.h>
#undef svcudp_create
#undef svctcp_create
#undef svc_register
extern "C" SVCXPRT *svcudp_create (int);
extern "C" SVCXPRT *svctcp_create (int, u_int, u_int);
extern "C" bool_t svc_register (SVCXPRT *, u_long, u_long, void (*)(struct svc_req *, SVCXPRT *), int);
#endif /* SVR4 */

#include <string.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <signal.h>

#if _TT_DBSERVER

#define _TT_TREC_INFO (sizeof(int) + sizeof(long) + sizeof(u_int))

extern "C" { int isclose(int); }
extern "C" { int iscntl(int, int, ...); }
extern "C" { int isopen(const char*, int); }
extern "C" { int isrewrec(int, long, char*); }
extern "C" { int iswrite(int, char*); }
extern char *optarg;
extern int opterr;
extern _Tt_dm_status _tt_update_mfs_info();
static void _tt_dbserver_prog_1(struct svc_req*, SVCXPRT*);
void install_signal_handler();
void sig_handler(int sig);

// Not needed because the library including the copyright is statically linked
// TT_INSERT_COPYRIGHT
#ifdef OPT_PATCH
static char PatchID[] = "Patch Id: 100626_03.";
static int Patch_ID100626_03;
#endif
const char *_TT_UNIX_OPT = "unix";
const char *_TT_DES_OPT = "des";
const int _TT_UMASK = 0022;	/* rwxr-xr-x max permissions. */

/* global variables */
#if defined(SVR4)
uid_t _tt_uid;
gid_t _tt_gid, _tt_gidlist[NGROUPS];
#else
int _tt_uid;
int _tt_gid, _tt_gidlist[NGROUPS];
#endif /* SVR4 */
int _tt_auth_level, _tt_gidlen;
keydesc _tt_oid_keydesc;
_Tt_oid_access_queue_ptr _tt_oa_cache;
_Tt_link_access_queue_ptr _tt_la_cache;
char _tt_log_file[MAXPATHLEN];
_Tt_db_info _tt_db_table[_TT_MAX_ISFD];	/* table of NetISAM db opened */
// _tt_refclock is a "pseudo clock" that's just incremented every time
// a reference is made to an fd; the resulting value is placed 
// the _tt_db_table[fd].reftime field, so we can figure out which 
// fd is Least Recently Used when it comes time to re-use one.
int _tt_refclock=0;;
_Tt_mfs_list_ptr _tt_mfs_table;	/* mounted file systems cache */
time_t _tt_mtab_last_mtime;
static char _tt_log_buf[ISMAXRECLEN];
static char _tt_target_db[MAXPATHLEN];
int access_checking = 1;

void sig_handler(int sig);

int
isamfatalerror(char *msg)
{
	char errmsg[200];

	sprintf(errmsg, "NetISAM fatal error (%s) has occurred, exiting", msg);
	if (DM_DEBUG(1)) {
		LOG_ERR(-1, errmsg);
	}
	return 1;
}

int
main(int argc, char** argv)
{
	char *progname;
	void install_signal_handler();
	SVCXPRT *transp;

	/* set minimum authentication requirement */
        _tt_auth_level = AUTH_UNIX;	/* default to UNIX authentication */

	/*
	 * We create an instance of _Tt_db_manager ONLY to hold debug_flag.
	 * This instance is never init'ed.
	 */
	_tt_dm = new _Tt_db_manager();
	char *debug_env_var = getenv("TT_DM_DEBUG");
	if (debug_env_var) {
		_tt_dm->debug_flag = atoi(debug_env_var);
	} else {
		_tt_dm->debug_flag = 0;
	}
	progname = *argv;
	if (argc>1) {
		opterr = 0;
// remove authentication option
//		int c = getopt(argc, argv, "vt:dna:");
		int c = getopt(argc, argv, "vt:dn");
		switch (c) {
		      case 'v':
// for some reason _TT_PRINT_VERSIONS wont compile under saber
#if !defined(SABER)			
			_TT_PRINT_VERSIONS(progname)
#endif			
			exit(0);
		      case 'n':
			access_checking = 0;
			break;
		      case 'a':
			// this is now disabled (see comment above)
			if (strcmp(optarg, _TT_DES_OPT) == 0) {
				_tt_auth_level = AUTH_DES;
			} else if (strcmp(optarg, _TT_UNIX_OPT) != 0) {
				fprintf(stderr,
					"%s: authentication option %s "
					"is not supported\n",
					argv[0], optarg);
				exit(1);
			}
			break;
		      case 't':
			_tt_dm->debug_flag = atoi(optarg);
			break;
		      case 'd':
			_tt_dm->debug_flag = 1;
			break;
		      case '?': default:
			fprintf(stderr,
				"usage: dm_server_svc [-n] [-v] [-t <trace level>]");
//				"[-a <auth level>]\n");
			exit(1);
		}
	}
	/* setup oid key descriptor for access control */
	_tt_oid_keydesc.k_flags = ISNODUPS;
	_tt_oid_keydesc.k_nparts = 1;
	_tt_oid_keydesc.k_part[0].kp_start = 0;
	_tt_oid_keydesc.k_part[0].kp_leng = OID_KEY_LENGTH;
	_tt_oid_keydesc.k_part[0].kp_type = BINTYPE;

	install_signal_handler();

	/* set NetISAM fatal error handler */
	if (iscntl(ALLISFD, ISCNTL_FATAL, isamfatalerror) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "can't set NetISAM fatal error handler");
		}
		exit(1);
	}

	/* setup database file creation mask */
	mode_t pmask = umask(_TT_UMASK);

	/* initialize access control cache */
	_tt_oa_cache = new _Tt_oid_access_queue();
	_tt_la_cache = new _Tt_link_access_queue();

	/* initialize opened database table */

	for (int i = 0; i < _TT_MAX_ISFD; i++) {
		_tt_db_table[i].db_path = 0;
		_tt_db_table[i].opener_uid = -1;
		_tt_db_table[i].reftime = 0;
		_tt_db_table[i].server_has_open = 0;
		_tt_db_table[i].client_has_open = 0;
	}

	/* initialize mounted file system cache */
	struct stat mtab_stat;
	if (stat("/etc/mtab", &mtab_stat) == 0) {
		_tt_mtab_last_mtime = mtab_stat.st_mtime;
	}
	_tt_mfs_table = new _Tt_mfs_list();
	_tt_update_mfs_info();

	/* setup the server daemon */
	(void)pmap_unset(TT_DBSERVER_PROG, TT_DBSERVER_VERS);
	transp = svcudp_create(RPC_ANYSOCK);
	if (transp == NULL) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "cannot create udp service");
		}
		exit(1);
	}
	if (!svc_register(transp, TT_DBSERVER_PROG, TT_DBSERVER_VERS, _tt_dbserver_prog_1, IPPROTO_UDP)) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "unable to register (TT_DBSERVER_PROG, TT_DBSERVER_VERS, udp)");
		}
		exit(1);
	}

	transp = svctcp_create(RPC_ANYSOCK, 0, 0);
	if (transp == NULL) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "cannot create tcp service");
		}
		exit(1);
	}
	if (!svc_register(transp, TT_DBSERVER_PROG, TT_DBSERVER_VERS, _tt_dbserver_prog_1, IPPROTO_TCP)) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "unable to register (TT_DBSERVER_PROG, TT_DBSERVER_VERS, tcp)");
		}
		exit(1);
	}
	svc_run();
	if (DM_DEBUG(1)) {
		LOG_ERR(-1, "svc_run returned");
	}
	exit(1);
}


int
_tt_write_trans_record(int isfd, _Tt_trans_record *trec)
{
	if (DM_DEBUG(2)) {
		char msg[500];
		sprintf(msg, "_tt_write_trans_record: trec - newp = %d, num = %d, len = %d\n", trec->newp, trec->recnum, trec->rec.rec_len);
		LOG_ERR(0, msg);
	}
	/* if new record, writes it; otherwise updates it */
	isreclen = trec->rec.rec_len;
	if (trec->newp) {
		if (iswrite(isfd, trec->rec.rec_val) == -1) {
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno, "iswrite failed in _tt_write_trans_record");
			}
			return 0;
		}
	} else {
		if (isrewrec(isfd, trec->recnum, trec->rec.rec_val) == -1) {
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno, "isrewrec failed in _tt_write_trans_record");
			}
			return 0;
		}
	}
	return 1;
}

/*
 *  _tt_dbserver_prog_cleanup - closes the log file and the target database file
 *  when the database transacation processing fails.
 */

void
_tt_dbserver_prog_cleanup(int log_fd, int isfd = -1)
{
	/* close the log file */
	if ((log_fd != -1) && (close(log_fd) == -1)) {
		if (DM_DEBUG(1)) {
			LOG_ERR(errno, "transaction log file close failed");
		}
	}
	/* close the target NetISAM database */
	if ((isfd != -1) && (cached_isclose(isfd) == -1)) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isclose failed");
		}
	}
}

/*
 *  _tt_process_transaction - process the log file by reading records stored
 *  in the log file and writing them out to the target database.  If the
 *  transaction flag is set, then the transaction was not successfully committed.
 *  In this case, the log file is removed.  If the transaction flag is clear,
 *  then process the log file and then removes it.
 */

void
_tt_process_transaction()
{
	if (DM_DEBUG(1) > 1) {
		LOG_ERR(0, "_tt_process_transaction");
	}
	int log_fd;
	if (_tt_log_file[0] == '\0') {
		return;
	}
	if ((log_fd = open(_tt_log_file, O_RDWR | O_CREAT, S_IREAD + S_IWRITE))
	    == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(errno, "open failed");
		}
		return;
	}
	/* reset to beginning of log file */
	off_t offset;
	if ((offset = lseek(log_fd, 0, SEEK_SET)) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(errno, "lseek failed");
		}
		return;
	}
	/* Check the transaction flag */
	int nbytes = read(log_fd, _tt_log_buf, sizeof(int));
	if (nbytes < sizeof(int)) {
		if (DM_DEBUG(1)) {
			LOG_ERR(errno, "read failed");
		}
		_tt_dbserver_prog_cleanup(log_fd);
		return;
	}
	offset = sizeof(int);
	int flag = *((int *)_tt_log_buf);
	if (flag == 1) {	/* transaction failed */
		if (DM_DEBUG(1) > 1) {
			LOG_ERR(0, "Removing uncommitted transaction log");
		}
		_tt_dbserver_prog_cleanup(log_fd);
		if (unlink(_tt_log_file) == -1) {	/* remove log file */
			if (DM_DEBUG(1)) {
				LOG_ERR(errno, "unlink failed");
			}
		}
		return;
	}
	/* get the target database's path from the log file */
	nbytes = read(log_fd, _tt_log_buf, MAXPATHLEN+1);
	if (nbytes == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(errno, "read failed");
		}
		_tt_dbserver_prog_cleanup(log_fd);
		return;
	}
	strcpy(_tt_target_db, _tt_log_buf);
	/* open the NetISAM transaction target database */
	int isfd = cached_isopen(_tt_target_db, ISINOUT+ISFIXLEN+ISMANULOCK);
	if (isfd == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isopen failed");
		}
		_tt_dbserver_prog_cleanup(log_fd, isfd);
		return;
	}
	/* set the log seek pointer to the first record */
	offset += strlen(_tt_target_db) + 1;
	if ((offset = lseek(log_fd, offset, SEEK_SET))
	    == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(errno, "lseek failed");
		}
		_tt_dbserver_prog_cleanup(log_fd, isfd);
		return;
	}
	/* gets the records from the log file and writes them to the
	   target database */
	char *buf_rec;
	_Tt_trans_record trec;
	nbytes = read(log_fd, _tt_log_buf, _TT_TREC_INFO);
	while (nbytes) {
		if (nbytes < _TT_TREC_INFO) {
			if (DM_DEBUG(1)) {
				LOG_ERR(errno, "read failed");
			}
			_tt_dbserver_prog_cleanup(log_fd, isfd);
			return;
		}
		/* process the batch of records just read */
		buf_rec = _tt_log_buf;
		trec.newp = *((int *) buf_rec);
		buf_rec += sizeof(int);
		trec.recnum = *((long *) buf_rec);
		buf_rec += sizeof(long);
		trec.rec.rec_len = *((u_int *) buf_rec);
		buf_rec += sizeof(u_int);
		/* read the record as a whole */
		nbytes = read(log_fd, _tt_log_buf, trec.rec.rec_len);
		if (nbytes < trec.rec.rec_len) {
			if (DM_DEBUG(1)) {
				LOG_ERR(errno, "read failed");
			}
			_tt_dbserver_prog_cleanup(log_fd, isfd);
			return;
		}
		trec.rec.rec_val = _tt_log_buf;
		if (_tt_write_trans_record(isfd, &trec) == 0) {
			_tt_dbserver_prog_cleanup(log_fd, isfd);
			return;
		}
		nbytes = read(log_fd, _tt_log_buf, _TT_TREC_INFO);
	}
	_tt_dbserver_prog_cleanup(log_fd, isfd);
	/* remove the log file (not until actually close it) */
	if (unlink(_tt_log_file) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(errno, "unlink failed");
		}
	}
}

/*
 *  _tt_dbserver_prog_1 - the rpc db server program
 */

static void
_tt_dbserver_prog_1(struct svc_req *rqstp, SVCXPRT *transp)
{
	union arg_union {
		char *_tt_min_auth_level_1_arg;
		_Tt_isaddindex_args _tt_isaddindex_1_arg;
		_Tt_isbuild_args _tt_isbuild_1_arg;
		int _tt_isclose_1_arg;
		_Tt_iscntl_args _tt_iscntl_1_arg;
		_Tt_isdelrec_args _tt_isdelrec_1_arg;
		char *_tt_iserase_1_arg;
		_Tt_isopen_args _tt_isopen_1_arg;
		_Tt_isread_args _tt_isread_1_arg;
		_Tt_isrewrec_args _tt_isrewrec_1_arg;
		_Tt_isstart_args _tt_isstart_1_arg;
		_Tt_iswrite_args _tt_iswrite_1_arg;
		_Tt_test_and_set_args _tt_test_and_set_1_arg;
		char *_tt_mfs_1_arg;
		_Tt_oidaccess_args _tt_getoidaccess_1_arg;
		_Tt_spec_props _tt_readspec_1_arg;
		_Tt_session_args _tt_addsession_1_arg;
	} argument;
	char *result;
	bool_t (*xdr_argument)(), (*xdr_result)();
	char *(*local)();

	struct authunix_parms *unix_cred;
	struct authdes_cred *des_cred;

	if (rqstp->rq_proc == NULLPROC) {
		(void)svc_sendreply(transp, (xdrproc_t)xdr_void, (caddr_t)NULL);
		return;
	} else if ((rqstp->rq_proc != _TT_MIN_AUTH_LEVEL) &&
		   (rqstp->rq_proc != _TT_MFS)) {
		/* extract the uid and gids from the client's credential */
		switch (rqstp->rq_cred.oa_flavor) {
		      case AUTH_UNIX:
			/* Check authentication level */
			if (_tt_auth_level == AUTH_DES) {
				svcerr_weakauth(transp);
				return;
			}
			unix_cred = (struct authunix_parms*) rqstp->rq_clntcred;
			_tt_uid = unix_cred->aup_uid;
			_tt_gid = unix_cred->aup_gid;
			_tt_gidlen = unix_cred->aup_len;
			int i;
			for (i = 0; i < _tt_gidlen; i++) {
				_tt_gidlist[i] = unix_cred->aup_gids[i];
			}
			break;
#if defined(OPT_SECURE_RPC)
		      case AUTH_DES:
			des_cred = (struct authdes_cred*) rqstp->rq_clntcred;
			if (!netname2user(des_cred->adc_fullname.name,
					  &_tt_uid, &_tt_gid, &_tt_gidlen,
					  _tt_gidlist)) {
				svcerr_systemerr(transp);
				return;
			}
			break;
#endif			
		      case AUTH_NONE:
		      default:
			svcerr_weakauth(transp);
			return;
		}
	}

	/* Bind the service procedure */
	switch (rqstp->rq_proc) {
	      case _TT_MIN_AUTH_LEVEL:
		xdr_argument = (bool_t (*)()) xdr_wrapstring;
		xdr_result = (bool_t (*)()) xdr_int;
		local = (char *(*)()) _tt_min_auth_level_1;
		break;

	      case _TT_ISADDINDEX:
		xdr_argument = (bool_t (*)()) xdr__Tt_isaddindex_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_isaddindex_1;
		break;

	      case _TT_ISBUILD:
		xdr_argument = (bool_t (*)()) xdr__Tt_isbuild_args;
		xdr_result =(bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_isbuild_1;
		break;

	      case _TT_ISCLOSE:
		xdr_argument = (bool_t (*)()) xdr_int;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_isclose_1;
		break;

	      case _TT_ISCNTL:
		xdr_argument = (bool_t (*)()) xdr__Tt_iscntl_args;
		xdr_result = (bool_t (*)()) xdr__Tt_iscntl_results;
		local = (char *(*)()) _tt_iscntl_1;
		break;

	      case _TT_ISDELREC:
		xdr_argument = (bool_t (*)()) xdr__Tt_isdelrec_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_isdelrec_1;
		break;

	      case _TT_ISERASE:
		xdr_argument = (bool_t (*)()) xdr_wrapstring;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_iserase_1;
		break;

	      case _TT_ISOPEN:
		xdr_argument = (bool_t (*)()) xdr__Tt_isopen_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_isopen_1;
		break;

	      case _TT_ISREAD:
		xdr_argument = (bool_t (*)()) xdr__Tt_isread_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isread_results;
		local = (char *(*)()) _tt_isread_1;
		break;

	      case _TT_ISREWREC:
		xdr_argument = (bool_t (*)()) xdr__Tt_isrewrec_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_isrewrec_1;
		break;

	      case _TT_ISSTART:
		xdr_argument = (bool_t (*)()) xdr__Tt_isstart_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_isstart_1;
		break;

	      case _TT_ISWRITE:
		xdr_argument = (bool_t (*)()) xdr__Tt_iswrite_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_iswrite_1;
		break;

	      case _TT_TEST_AND_SET:
		xdr_argument = (bool_t (*)()) xdr__Tt_test_and_set_args;
		xdr_result = (bool_t (*)()) xdr__Tt_test_and_set_results;
		local = (char *(*)()) _tt_test_and_set_1;
		break;

	      case _TT_TRANSACTION:
		xdr_argument = (bool_t (*)()) xdr__Tt_transaction_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_transaction_1;
		break;

	      case _TT_MFS:
		xdr_argument = (bool_t (*)()) xdr_wrapstring;
		xdr_result = (bool_t (*)()) xdr_wrapstring;
		local = (char *(*)()) _tt_mfs_1;
		break;

	      case _TT_GETOIDACCESS:
		xdr_argument = (bool_t (*)()) xdr__Tt_oidaccess_args;
		xdr_result = (bool_t (*)()) xdr__Tt_oidaccess_results;
		local = (char *(*)()) _tt_getoidaccess_1;
		break;

	      case _TT_SETOIDUSER:
		xdr_argument = (bool_t (*)()) xdr__Tt_oidaccess_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_setoiduser_1;
		break;

	      case _TT_SETOIDGROUP:
		xdr_argument = (bool_t (*)()) xdr__Tt_oidaccess_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_setoidgroup_1;
		break;

	      case _TT_SETOIDMODE:
		xdr_argument = (bool_t (*)()) xdr__Tt_oidaccess_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_setoidmode_1;
		break;

	      case _TT_READSPEC:
		xdr_argument = (bool_t (*)()) xdr__Tt_spec_props;
		xdr_result = (bool_t (*)()) xdr__Tt_spec_props;
		local = (char *(*)()) _tt_readspec_1;
		break;

	      case _TT_WRITESPEC:
		xdr_argument = (bool_t (*)()) xdr__Tt_spec_props;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_writespec_1;
		break;

	      case _TT_ADDSESSION:
		xdr_argument = (bool_t (*)()) xdr__Tt_session_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_addsession_1;
		break;

	      case _TT_DELSESSION:
		xdr_argument = (bool_t (*)()) xdr__Tt_session_args;
		xdr_result = (bool_t (*)()) xdr__Tt_isam_results;
		local = (char *(*)()) _tt_delsession_1;
		break;

	      case _TT_GETTYPE:
		xdr_argument = (bool_t (*)()) xdr__Tt_spec_props;
		xdr_result = (bool_t (*)()) xdr__Tt_spec_props;
		local = (char *(*)()) _tt_gettype_1;
		break;

	      default:
		svcerr_noproc(transp);
		return;
	}

	/* get the input arguments */
	memset((char *)&argument, 0, sizeof(argument));
	if (!svc_getargs(transp, (xdrproc_t)xdr_argument, (caddr_t)&argument)) {
		svcerr_decode(transp);
		return;
	}
	char *(*local_t)(caddr_t) = (char *(*)(caddr_t)) local;
	
	/* call the service procedure */
	result = (*local_t)((caddr_t)&argument);

	/* return the results to client */
	if ((result != NULL) && !svc_sendreply(transp, (xdrproc_t) xdr_result,
					       (caddr_t)result)) {
		svcerr_systemerr(transp);
	}

	/* free memory */
	if (!svc_freeargs(transp, (xdrproc_t)xdr_argument, (caddr_t)&argument)) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "svc_freeargs failed");
		}
		exit(1);
	}

	/* process the transaction log file if there were a transaction */
	if (rqstp->rq_proc == _TT_TRANSACTION) {
		_tt_process_transaction();
	}
}

void
install_signal_handler()
{
	// It's important to ignore SIGPIPES so we don't die when clients do.
	// SIGUSR1 is used to turn logging on or off.
	// SIGHUP probably *ought* to be used to force any caches to flush
	// For robustness, ought to catch SIGINT/TERM so we finish the current
	// RPC call and write out files..
#ifdef SVR4
//	(void)sigset(SIGHUP,  &sig_handler);
//	(void)sigset(SIGTERM, &sig_handler);
//	(void)sigset(SIGINT,  &sig_handler);
	(void)sigset(SIGUSR1, &sig_handler);
//	(void)sigset(SIGCHLD, &sig_handler);
	(void)sigset(SIGPIPE, &sig_handler);
#else
	(void)signal(SIGUSR1, (SIG_PF)&sig_handler);
	(void)signal(SIGPIPE, (SIG_PF)&sig_handler);
#endif
}

void
sig_handler(int sig)
{
	switch (sig) {
	      case SIGPIPE:
		// Ignore these, just means some TCP client went away
		break;
	      case SIGUSR1:
		// turn trace on (level 1) if it was off. turn trace off
		// if it was on.
		_tt_dm->debug_flag = (0==_tt_dm->debug_flag);
		break;
	      default:
		break;
	}
}


#else
main()
{
	(void)fprintf(stderr,"rpc.ttdbserverd compiled without"
		      "_TT_DBSERVER option!\n");
}
#endif
