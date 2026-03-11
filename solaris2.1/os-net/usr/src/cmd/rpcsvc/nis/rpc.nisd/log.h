/*
 * @(#)log.h	1.3 92/04/27   Copyright 1992 Sun Microsystems Inc.
 *
 *	Definitions for this server's log implementation. This is server
 * dependent and may change from implementation to implementation.
 */

extern bool_t xdr_log_entry();

/*
 * The update log is mapped into memory from the file <hostname>.log.
 * This mapping is accomplished by the nis_main function when it starts.
 * When the directory checkpoints, it may truncate the log by making a
 * copy of it.
 */
struct log_upd {
	u_long		lu_magic;   /* Update magic number		*/
	u_long		lu_xid;     /* Update transaction ID		*/
	u_long		lu_time;    /* Time of this update		*/
	nis_name	lu_dirname; /* Directory of this update		*/
	struct log_upd	*lu_next;   /* pointer to next update		*/
	struct log_upd	*lu_prev;   /* pointer to previous update	*/
	u_long		lu_size;    /* size of the data buffer		*/
	u_char		lu_data[4]; /* pointer to XDR'd log_entry	*/
};
typedef struct log_upd log_upd;

struct log_hdr {
	u_long		lh_magic;  /* Log header magic number	    */
	u_long		lh_state;  /* Updating/Stable/Checkpointing */
	struct log_hdr	*lh_addr;  /* Current address 		    */
	u_long		lh_num;	   /* Number of updates in the log  */
	u_long		lh_xid;	   /* Last stable transaction	    */
	u_long		lh_first;  /* Timestamp of earliest update  */
	u_long		lh_last;   /* Timestamp of last update	    */
	log_upd		*lh_head; /* pointer to the "first" update */
	log_upd		*lh_tail; /* pointer to the "last" update  */
};
typedef struct log_hdr log_hdr;

#define LOG_HDR_MAGIC	0x5551212	/* It is a directory service! */
#define LOG_UPD_MAGIC	0x5552223
					/* Tune these */
/* XXX these need to be tuned */
#define MAXLOGLEN	0xC00000	/* 4 MB log file 	*/
#define HIWATER		0xB00000	/* 3 MB high water mark */

#define LOG_STABLE	1
#define LOG_CHECKPOINT	2
#define LOG_UPDATE	3
#define LOG_RESYNC	4

#define BACKUP_LOG	".BACKUP_LOG"

/*
 * This macro returns the next longword aligned address.
 */
#define NISRNDUP(x) (((x) & 3) ? ((x) + 4) & ~3 : (x))

/*
 * This macro defines the linear XID size of a transaction update
 * in the file. The "end address" of the log, and the log size in bytes.
 */
#define	XID_SIZE(u)	(NISRNDUP(sizeof(log_upd) + 		\
				 (u)->lu_size +			\
				 strlen((u)->lu_dirname)+1))

#define	LOG_END(log)	NISRNDUP(((u_long)(log->lh_tail) + XID_SIZE(log->lh_tail)))
#define LOG_SIZE(log) 	(LOG_END(log) - (u_long)(log))

/* Function prototypes */
#ifdef __STDC__
extern char *__make_name(log_entry *);
extern int __log_resync(log_hdr *);
#else
extern char *__make_name();
extern int __log_resync();
#endif

/* global data */
extern log_hdr	*__nis_log;

