#pragma ident	"@(#)nis_log_svc.c	1.9	92/09/04 SMI" 
/*
 * 	nis_log_svc.c
 * 
 * This is the other part of the NIS+ logging facility. It contains functions
 * used by the service. The other part, nis_log_common.c contains functions
 * that are shared between the service and nislog the executable. 
 *
 * These functions are implemented on top of the mmap primitives and
 * will change when user level threads are available. Mostly they can benefit
 * from having reader/writer locks in the log itself.
 *
 * The normal sequence of events is as follows : 
 * 	At boot time :
 *		map_log(SHARED);
 *
 * 	For each update :
 *		xid = begin_transaction(who);
 *		add_update(entry);
 *			...
 *	Then on commit :
 *		end_transaction(xid);
 * 	Else on abort :
 *		abort_transaction();
 */

#include <syslog.h>
#include <sys/fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <rpc/types.h>
#include <rpc/rpc.h>
#include <rpc/xdr.h>
#include <rpcsvc/nis.h>
#include "nis_proc.h"
#include "log.h"

int	in_checkpoint 	= FALSE;
int	in_update 	= FALSE;
extern log_hdr	*__nis_log;
extern int	__nis_logfd;
extern unsigned long __maxloglen;
extern unsigned long __loghiwater;

#ifndef TDRPC
#define getpagesize()	sysconf(_SC_PAGESIZE)
#endif

static int	pagesize = 0;

sync_update(upd)
	log_upd *upd;
{
	u_long	start, end, len;
	u_long	size;

	if (! pagesize)	/* msync misfeature */
		pagesize = getpagesize();
	/* round start to the nearest page */
	start = ((u_long) upd) & (~(pagesize-1));
	/* round end to the nearest page */
	end   = (((u_long) upd) + XID_SIZE(upd) + (pagesize-1)) & 
					(~(pagesize-1));
	size  = end - start;
	if (msync((caddr_t)start, size, 0)) {
		perror("msync:");
		syslog(LOG_CRIT, "Unable to msync LOG UPDATE.");
		abort();
	}
	
}

sync_header()
{
	if (! pagesize)	/* msync misfeature */
		pagesize = getpagesize();
	if (msync((caddr_t) __nis_log, pagesize, 0)) {
		perror("msync:");
		syslog(LOG_CRIT, "Unable to msync LOG HEADER.");
		abort();
	}
	return;
}

/*
 * grow_log()
 * 
 * This function will grow the transaction log by the specified
 * number of megabytes.
 */
int
grow_log(mb)
	int	mb;
{
	unsigned long oldlen;

	if (__nis_log->lh_state != LOG_STABLE)
		return (1); /* unable to grow log */

	oldlen = __maxloglen;
	__maxloglen = __maxloglen + (mb << 20);
	__loghiwater = (__maxloglen * 3) / 4;
	
	munmap((caddr_t)__nis_log, oldlen);
	close(__nis_logfd);
	return (map_log(0));
}

/*
 * abort_transaction()
 *
 * This function backs out a transaction in progress that was interrupted
 * by a server crash or some other unrecoverable error. 
 * Note that the updates are backed out in reverse order from the way they
 * were applied. This is currently not strictly required for correctness
 * but will be required if a gang-modify operation is ever supported.
 */
int
abort_transaction(n_xid)
	int	n_xid;
{
	log_hdr		*log = __nis_log;
	XDR		xdrs;
	u_char		*data;
	log_entry	le;
	log_upd		*cur, *upd;
	int		error;
	nis_error	stat;
	nis_db_result	*dbres;
	nis_db_list_result	*lres;
	u_long		xid;

	/*
	 * Check to see if the update was written to the
	 * log.
	 */
	upd = log->lh_tail;
	xid  = upd->lu_xid;
	for (cur = upd; cur->lu_xid > log->lh_xid; cur = cur->lu_prev) {
		xdrmem_create(&xdrs, (char *) cur->lu_data, cur->lu_size, XDR_DECODE);
		memset((char *)&le, 0, sizeof(le));
		if (! xdr_log_entry(&xdrs, &le)) {
			syslog(LOG_ERR, 
			    "Unable to decode transaction in log! Data LOST");
			continue;
		}
		switch (le.le_type) {
			case ADD_NAME : 
				dbres = db_lookup(le.le_name);
				if (dbres->status == NIS_SUCCESS) {
					stat = __db_remove(le.le_name, dbres->obj);
					if (stat != NIS_SUCCESS) {
						syslog(LOG_CRIT, 
	"abort_transaction: Failed to remove '%s'.",le.le_name);
						abort();
					}
				} else if (dbres->status != NIS_NOTFOUND) {
					syslog(LOG_CRIT, 
	"abort_transaction: Internal database error (%d)", dbres->status);
					abort();
				}
				/* Successfully backed it out */
				break;

			case REM_NAME :
				dbres = db_lookup(le.le_name);
				if (dbres->status == NIS_NOTFOUND) {
					stat = __db_add(le.le_name, 
							 &(le.le_object), 0);
					if (stat != NIS_SUCCESS) {
						syslog(LOG_CRIT, 
	"abort_transaction: Failed to add '%s'.",le.le_name);
						abort();
					}
				} else if (dbres->status != NIS_SUCCESS) {
					syslog(LOG_CRIT, 
	"abort_transaction: Internal database error.");
					abort();
				}
				/* Successfully backed it out */
				break;

			/* Skip the new modified object */
			case MOD_NAME_NEW :
					break;

			/* Add the old modified object over the new one */
			case MOD_NAME_OLD :
				dbres = db_lookup(le.le_name);
				if (dbres->status != NIS_SUCCESS) {
					syslog(LOG_CRIT, 
			"abort_transaction: Internal database error.");
					abort();
				}
				if (! same_oid(dbres->obj, &le.le_object)) {
					stat = __db_add(le.le_name, 
							&(le.le_object), 1);
					if (stat != NIS_SUCCESS) {
						syslog(LOG_CRIT, 
	"abort_transaction: Failed to unmodify '%s'.",le.le_name);
						abort();
					}
				} 
				/* Successfully backed it out */
				break;

			case ADD_IBASE :
				lres = db_list(le.le_name,
					  	    le.le_attrs.le_attrs_len,
						    le.le_attrs.le_attrs_val);
				if (lres->status == NIS_SUCCESS) {
					if (lres->numo > 1) {
						syslog(LOG_CRIT, 
	"abort_transaction: Internal error, log entry corrupt (%s).",
							__make_name(&le));
						abort();
					}
					stat = __db_remib(le.le_name,
					  	    le.le_attrs.le_attrs_len,
						    le.le_attrs.le_attrs_val);
					if (stat != NIS_SUCCESS) {
						syslog(LOG_CRIT, 
	"abort_transaction: Failed to remove '%s'.", __make_name(&le));
						abort();
					}
				} else if (lres->status != NIS_NOTFOUND) {
					syslog(LOG_CRIT, 
	"abort_transaction: Internal database error.");
					abort();
				}
				/* Successfully backed it out */
				break;
			case REM_IBASE :
				lres = db_list(le.le_name,
					  	    le.le_attrs.le_attrs_len,
						    le.le_attrs.le_attrs_val);
				if (lres->status == NIS_NOTFOUND) {
					stat = __db_addib(le.le_name,
					  	    le.le_attrs.le_attrs_len,
						    le.le_attrs.le_attrs_val,
						    &(le.le_object));
					if (stat != NIS_SUCCESS) {
						syslog(LOG_CRIT, 
	"abort_transaction: Failed to re-add '%s'.", __make_name(&le));
						abort();
					}
				} else if (lres->status == NIS_SUCCESS) {
					if (lres->numo > 1) {
						syslog(LOG_CRIT, 
	"abort_transaction: Internal error, log entry corrupt (%s).",
							__make_name(&le));
						abort();
					}
				} else {
					syslog(LOG_CRIT, 
	"abort_transaction: Internal database error.");
					abort();
				}
				break;
		}
		xdr_free(xdr_log_entry, (char *) &le);
		/* back up one update */
		log->lh_tail = cur->lu_prev;
	}

	if (log->lh_tail->lu_xid != log->lh_xid)
		return -1; /* Didn't back them all out! */

	log->lh_state = LOG_STABLE;
	sync_header();
	return 0;
}	

static u_long	cur_xid;
static nis_name	cur_princp;

/*
 * This function starts a logged transaction. When the function returns
 * the log is in the "update" state. If the function returns 0 then
 * the transaction couldn't be started (NIS_TRYAGAIN) is returned to
 * the client. Otherwise it returns the XID that should be used in
 * calls to add update.
 */
int
begin_transaction(princp)
	nis_name	princp;
{
	/* XXX for threads we set up a writer lock */

	/*
	 * Synchronization point. At this point we try to get
	 * exclusive access to the log. If this fails we return
	 * 0 so that the client can try again later.
	 */
	if (in_checkpoint)
		return 0;

	if (__nis_log->lh_state != LOG_STABLE)
		return 0;

	in_update = TRUE; /* XXX thread spin lock  */
	cur_xid = __nis_log->lh_xid + 1;
	cur_princp = princp;
	__nis_log->lh_state = LOG_UPDATE;
	sync_header();
	return cur_xid;
}

/* 
 * end_transaction
 *
 * This function does the actual commit, by setting the log header
 * to be stable, and to have the latest XID present. Further it updates
 * the time of the last update in the transaction to be 'ttime'. This
 * is the time that is sent to the replicates so that they will know
 * when they've picked up all of the updates up to this point.
 */
int
end_transaction(xid)
	int	xid;
{
	/* Check to see if add_update was called at all */
	if (__nis_log->lh_tail->lu_xid != __nis_log->lh_xid) {
		__nis_log->lh_xid++;
		if (__nis_log->lh_xid != xid) {
			syslog(LOG_CRIT, "end_transaction: Corrupted log!");
			abort();
		}
	}
	sync_update(__nis_log->lh_tail);

	__nis_log->lh_state = LOG_STABLE;
	sync_header();
	if ((__maxloglen - LOG_SIZE(__nis_log)) < (unsigned long) 1048576)
		grow_log(1);
	return 0;
}

/*
 * add_update()
 * 
 * This function adds an update from the current transaction into
 * the transaction log. It gets a bit tricky because it "allocates"
 * all of it's memory from the file. Basically the transactions are
 * laid down as follows :
 *
 *		:  prev  update  :
 *		+----------------+
 *		| log_upd header |
 *		+----------------+
 *		|   XDR Encoded  |
 *		:   object from  :
 *		|   log_entry    |
 *		+----------------+
 *		| Directory name |
 *		+----------------+
 *		:  next  update  :
 *
 *	The macro XID_SIZE calculates the offset to the start of the next
 *	update.
 * 	returns 0 if the msync fails, otherwise it returns the log time.
 */

u_long
add_update(le)
	log_entry	*le;
{
	XDR	xdrs;
	log_upd	*upd;

	if (in_checkpoint)
		abort(); /* Can't happen, because begin_trans would fail */

	if (CHILDPROC) {
		syslog(LOG_INFO,
		"add_update: attempt add transaction from readonly child.");
		return(0);
	}

	if (__nis_log->lh_tail)
		upd = (log_upd *)
		(((u_long)__nis_log->lh_tail) + XID_SIZE(__nis_log->lh_tail));
	else {
		upd = (log_upd *)((u_long)(__nis_log)+
					NISRNDUP(sizeof(log_hdr)));
		__nis_log->lh_head = upd;
	}

	if ((u_long)(upd) > ((u_long)(__nis_log) + __loghiwater)) {
		need_checkpoint = 1;
		force_checkpoint = 1;
	}

	upd->lu_magic = LOG_UPD_MAGIC;
	upd->lu_prev = __nis_log->lh_tail;
	upd->lu_next = NULL;
	upd->lu_xid = cur_xid;
	upd->lu_time = le->le_time;
	le->le_princp = cur_princp;
	upd->lu_size = xdr_sizeof(xdr_log_entry, le);
	xdrmem_create(&xdrs, (char *) upd->lu_data, upd->lu_size, XDR_ENCODE);
	xdr_log_entry(&xdrs, le);
	upd->lu_dirname = (char *)(NISRNDUP((((u_long) upd ) + sizeof (log_upd)
				 			      + upd->lu_size)));
	strcpy(upd->lu_dirname, le->le_object.zo_domain);
	sync_update(upd);
	if (__nis_log->lh_tail) 
		__nis_log->lh_tail->lu_next = upd;
	__nis_log->lh_tail = upd;
	__nis_log->lh_num++;
	sync_header();
	need_checkpoint = 1;
	return (1);
}

struct stamp_item {
	NIS_HASH_ITEM	item;
	u_long		utime;
};
typedef struct stamp_item stamp_item;

NIS_HASH_TABLE	stamp_list;

static int
add_stamp(name, utime)
	nis_name	name;
	u_long		utime;
{
	stamp_item	*si;

	si = (stamp_item *)(nis_find_item(name, &stamp_list));
	if (si) {
		if (si->utime < utime)
			si->utime = utime;
		return (0);
	}
	si = (stamp_item *)(XCALLOC(1, sizeof (stamp_item)));
	if (! si) {
		syslog(LOG_CRIT, "out of memory.");
		abort();
	}
	si->item.name = (nis_name) XSTRDUP(name);
	si->utime = utime;
	nis_insert_item((NIS_HASH_ITEM *)(si), &stamp_list);
	return (1); /* first time we've seen it. */
}

/*
 * checkpoint_log()
 *
 * This function removes all transactions up to the indicated time from
 * the log file. 
 */

int
checkpoint_log()
{
	log_upd		*cur, *nxt;
	u_long		logsize;
	u_long		addr_p, upd_size;
	int		error;
	int		fd, i, num = 0;
	XDR		xdrs;
	log_entry	le;
	int		first;
	stamp_item	*si;
	char		backup[1024];

	if (verbose)
		syslog(LOG_INFO, "Checkpointing the log.");
	memset((char *)(&stamp_list), 0, sizeof (NIS_HASH_TABLE));

	if (CHILDPROC) {
		syslog(LOG_INFO,
		"checkpoint_log: Called from readonly child, ignored.");
		return(0);
	}

	if (__nis_log->lh_state != LOG_STABLE) {
		syslog(LOG_INFO, 
			"checkpoint_log: Unable to checkpoint, log unstable.");
		return (0);
	}

	/* XXX This should be a spin locks for the transaction funcs */
	in_checkpoint = TRUE;
	strcpy(backup, nis_data(BACKUP_LOG));

	fd = open(backup, O_WRONLY+O_SYNC+O_CREAT+O_TRUNC, 0600);
	if (fd == -1) {
		syslog(LOG_ERR,
	"checkpoint_log: Unable to checkpoint, can't open backup log (%s).",
								backup);
		in_checkpoint = FALSE;
		return (0);
	}
	
	/*
	 * Make a backup of the log in two steps, write the size of the log
	 * and then a copy of the log.
	 */
	logsize = (__nis_log->lh_tail) ? LOG_SIZE(__nis_log) : sizeof(log_hdr);
	if (write(fd, &logsize, sizeof (long)) != sizeof (long)) {
		syslog(LOG_ERR,
			"checkpoint_log: Unable to checkpoint, disk full.");
		close(fd);
		unlink(backup);
		in_checkpoint = FALSE;
		return (0);
	}
	if (verbose)
		syslog(LOG_INFO, 
			"checkpoint_log: Backup log %s created.", backup);
	/*
 	 * Now set the state to RESYNC so if we have to recover and read
	 * this back in, and we get screwed while reading it, we won't
	 * get into major trouble. This still leaves open one window :
 	 * a) Start checkpoint
	 * b) Successfully backup to BACKUP
	 * c) Set log state to CHECKPOINT
	 * c) crash.
	 * d) Reboot and start reading in the backup log
	 * e) crash.
	 * f) reboot and now the log appears to be resync'ing without
 	 *    all of its data.
	 */
	__nis_log->lh_state = LOG_RESYNC;
	if (write(fd, __nis_log, logsize) != logsize) {
		syslog(LOG_ERR,
			"checkpoint_log: Unable to checkpoint, disk full.");
		close(fd);
		unlink(backup);
		__nis_log->lh_state = LOG_STABLE;
		sync_header();
		in_checkpoint = FALSE;	/* Unlock */
		return (0);
	} else
		if (verbose)
			syslog(LOG_INFO, 
			"checkpoint_log: Backup log %s written.", backup);
		close(fd);

	/* If we crash here we're ok since the log hasn't changed. */	
	__nis_log->lh_state = LOG_CHECKPOINT;
	sync_header();

	addr_p = (u_long)(__nis_log->lh_head);
	/* 
	 * If this transaction hasn't been fully replicated then
	 * leave it in the log.	Othersize don't bother moving it.
	 */
	if (verbose)
		syslog(LOG_INFO, "checkpoint_log: Checkpointing ...");
	for (cur = __nis_log->lh_head, num = 0; cur; cur = nxt) {
		nxt = cur->lu_next;
		xdrmem_create(&xdrs, (char *) cur->lu_data, cur->lu_size, 
								XDR_DECODE);
		memset((char *)&le, 0, sizeof (log_entry));
		xdr_log_entry(&xdrs, &le);
		first = add_stamp(cur->lu_dirname, cur->lu_time);
		if (! nis_isstable(&le, first)) {
			if (verbose)
				syslog(LOG_INFO, 
				"checkpoint_log: Transaction %d (%s) kept.", 
					cur->lu_xid, cur->lu_dirname);
			upd_size = XID_SIZE(cur);
#ifndef TDRPC
			memmove((char *)addr_p, (char *)cur, upd_size);
#else
			bcopy((char *)cur, (char *)addr_p, upd_size);
#endif
			addr_p += upd_size;
			num++;
		} else if (verbose)
			syslog(LOG_INFO, 
				"checkpoint_log: Transaction %d (%s) removed.", 
					cur->lu_xid, cur->lu_dirname);
		/* free up any malloc'd storage */
		xdr_free(xdr_log_entry, (char *) &le);
	}
	if (num == 0) {
		/* Deleted all of the entries. */
		if (verbose) 
			syslog(LOG_INFO, 
				"checkpoint_log: all entries removed.");
		__nis_log->lh_head = NULL;
		__nis_log->lh_tail = NULL;
		__nis_log->lh_num = 0;
		__nis_log->lh_state = LOG_STABLE;
		sync_header();
	} else {
		if (verbose) 
			syslog(LOG_INFO, 
				"checkpoint_log: some entries removed.");
		__nis_log->lh_num = num;
		__nis_log->lh_state = LOG_RESYNC;
		sync_header();
		error = __log_resync(__nis_log);
		if (error) {
			syslog(LOG_CRIT,
		"checkpoint_log: Checkpoint failed, unable to resync.");
			abort();
		}
	}

	if (verbose)
		syslog(LOG_INFO, "checkpoint_log: Checkpoint complete.");
	in_checkpoint = FALSE;

	/*
	 * Write back "last update" stamps for all of the directories
	 * we've processed.
	 */
	while (stamp_list.first) {
	
		si = (stamp_item *)(stamp_list.first);
		(void) nis_remove_item(si->item.name, &stamp_list);
		make_stamp(si->item.name, si->utime);
		XFREE(si->item.name);
		XFREE(si);
	}

	return (1);
}

/*
 * last_update()
 * 
 * This function scans the log backwards for the last timestamp of an update
 * that occurred on the named directory. If it cannot find an update for that
 * directory it returns 0L.
 */
u_long
last_update(name)
	nis_name	name;
{
	log_upd		*upd;

	upd = __nis_log->lh_tail;
	while (upd) {
		if (nis_dir_cmp(name, upd->lu_dirname) == SAME_NAME) {
			if (verbose)
				syslog(LOG_INFO,"last_update: returning %d.",
								    upd->lu_time);
			return (upd->lu_time);
		}
		upd = upd->lu_prev;
	}
	if (verbose)
		syslog(LOG_INFO,"last_update: returning 0.");
	return (0L);
}

/*
 * Entries_since()
 *
 * This function returns a malloc'd array of entries for the passed directory
 * since the given timestamp. This is used when dumping deltas to the replicas.
 * It returns NULL if it can't find any entries.
 */
void
entries_since(name, dtime, res)
	nis_name	name;
	u_long		dtime;
	log_result	*res;
{
	log_upd		*upd;
	log_upd		*first;
	u_char		**updates, **tmp;
	int		n_updates, total_updates, i;
	XDR		xdrs;

	if (verbose)
		syslog(LOG_INFO, "entries_since: dir '%s', time %d.", 
								name, dtime);

	first = __nis_log->lh_tail;
	while (first) {
		if ((nis_dir_cmp(name, first->lu_dirname) == SAME_NAME) &&
		    (first->lu_time == dtime))
			break;
		first = first->lu_prev;
	}

	if (! first) {
		syslog(LOG_INFO, "entries_since: Replica of %s is out of date.",
					name);
		res->lr_status = NIS_RESYNC;
		return;
	}

	total_updates = 128;
	updates = (u_char **)XMALLOC(total_updates * sizeof (char *));
	if (! updates) {
		if (verbose)
			syslog(LOG_INFO, "entries_since: out of memory");
		res->lr_status = NIS_NOMEMORY;
		return;
	}

	n_updates = 0;
	for (upd=first->lu_next; upd && (upd->lu_xid <= __nis_log->lh_xid); 
							   upd = upd->lu_next) {
		if ((nis_dir_cmp(name, upd->lu_dirname) == SAME_NAME) &&
		    (upd->lu_size > 4)) {
			if (verbose)
				syslog(LOG_INFO,"entries_since: xid %d", 
								upd->lu_xid);
			updates[n_updates++] = &(upd->lu_data[0]);
			if ((n_updates % 128) == 126) {
				tmp = updates;
				total_updates += 128;
				updates = (u_char **)
					 XMALLOC(total_updates*sizeof (u_char*));
				if (! updates) {
					syslog(LOG_INFO, 
						"entries_since: out of memory");
					res->lr_status = NIS_NOMEMORY;
					XFREE(tmp);
					return;
				}
				for (i=0; i<n_updates; i++)
					updates[i] = tmp[i];
				XFREE(tmp);
			}
		}
	}
	syslog(LOG_INFO, "entries_since: Found %d deltas for dir %s.",
				 n_updates, name);

	if (n_updates == 0) {
		res->lr_status = NIS_SUCCESS;
		return;
	}
	res->lr_entries.lr_entries_val = (log_entry *)
					XCALLOC(n_updates, sizeof(log_entry));
	if (! res->lr_entries.lr_entries_val) {
		res->lr_status = NIS_NOMEMORY;
		XFREE(updates);
		return;
	}
	for (i=0; i<n_updates; i++) {
		/* 
		 * NOTE : Since we're xdr decoding we don't really care
		 * what the "size" value is, we're only going to decode
		 * one log entry anyway.
		 */
		xdrmem_create(&xdrs, (char *) updates[i], 0x4000000, XDR_DECODE);
		xdr_log_entry(&xdrs, (res->lr_entries.lr_entries_val+i));
	}
	res->lr_entries.lr_entries_len = n_updates;
	XFREE(updates);
	return;
}

