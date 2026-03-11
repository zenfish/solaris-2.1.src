/*
 *	nis_log_common.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nis_log_common.c	1.7	92/07/14 SMI"


/*
 *	nis_log_common.c
 * 
 * This module contains logging functions that are common to the service and
 * the log diagnostic utilities.
 */

#include <syslog.h>
#include <sys/fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <rpc/types.h>
#include <rpc/rpc.h>
#include <rpc/xdr.h>
#include <rpcsvc/nis.h>
#include "nis_proc.h"
#include "log.h"

/* string guard, it is always safe to print nilptr(char_pointer) */
#define nilptr(s)	((s) ? (s) : "(nil)")

extern int verbose;
int	__nis_logfd 	= -1;
log_hdr	*__nis_log 	= NULL;

/*
 * __make_name()
 *
 * This function prints out a nice name for a search entry.
 */
char *
__make_name(le)
	log_entry	*le;
{
	static char	namestr[2048];
	int		i;

	if (le->le_attrs.le_attrs_len) 
		strcpy(namestr,"[ ");
	else
		namestr[0] = NUL;
	
	for (i=0; i<le->le_attrs.le_attrs_len; i++) {
		strcat(namestr, le->le_attrs.le_attrs_val[i].zattr_ndx);
		strcat(namestr, " = ");
		if (le->le_attrs.le_attrs_val[i].zattr_val.zattr_val_len)
			strcat(namestr, 
			    le->le_attrs.le_attrs_val[i].zattr_val.zattr_val_val);
		else
			strcat(namestr, "(nil)");
		strcat(namestr, ", ");
	}
	
	if (le->le_attrs.le_attrs_len) {
		namestr[strlen(namestr) - 2] = '\0';
		strcat(namestr," ],");
	}
	strcat(namestr, le->le_name);
	return namestr;
}

/*
 * __log_resync()
 * 
 * This function will relocate the log to its current position in 
 * memory. Errors returned :
 * 	 0	success
 *	-1 	Illegal Update
 *	-2 	Missing Data
 * 	-3 	Not enough updates
 */
int
__log_resync(log)
	log_hdr	*log;
{
	log_upd		*prev, *cur;
	int		i;
	u_long		addr_p, logsize;

	/* 
	 * Resync the hard way. In this section of code we 
	 * reconstruct the log pointers by calculating where
	 * the pieces would be placed. Our calcuation is
	 * verified by the presence of the appropriate MAGIC
	 * number at the address we've calculated. If any
	 * magic number isn't present, we note that the log
	 * is corrupt and exit the service. The user will
	 * have to either patch the log, or resync the slaves
	 * by hand. (Forced resync) 
	 * 
	 */

	if (verbose)
		syslog(LOG_INFO, "Resynchronizing transaction log.");

	addr_p = NISRNDUP((u_long)log + sizeof(log_hdr));
	prev = NULL;
	
	/*
	 * if there are any transactions, this is the first one.
	 */
	if (log->lh_num)
		log->lh_head = (log_upd *)(addr_p);
	if (verbose) {
		syslog(LOG_INFO, "Log has %d transactions in it.", log->lh_num);
		syslog(LOG_INFO, "Last valid transaction is %d.", log->lh_xid);
	}

	for (i=0; i< log->lh_num; i++) {
		cur = (log_upd *)(addr_p);
		if (cur->lu_magic != LOG_UPD_MAGIC) {
			if (verbose)
				syslog(LOG_INFO, 
			"__resync_log: Transaction #%d has a bad magic number.",
									i+1);
			break; /* major corruption */
		}

		/* Fix up the link lists */
		log->lh_tail = cur; /* Track the current update */
		if (prev)
			prev->lu_next = cur;
		cur->lu_prev = prev;
		cur->lu_next = NULL; 
		cur->lu_dirname = (char *)(NISRNDUP((((u_long) cur ) + 
							sizeof (log_upd) +
							cur->lu_size)));
		prev = cur;

		/* move to next update in the list */
		if (verbose) {
			syslog(LOG_INFO,"Resync'd transaction #%d.", i+1);
			syslog(LOG_INFO,"Directory was '%s'.", 
						nilptr(cur->lu_dirname));
		}
		addr_p += XID_SIZE(cur);
	}
	if (i < log->lh_num) {
		if (verbose)
			syslog(LOG_INFO, "%d valid transactions.", i);
		if (prev) {
			if (prev->lu_xid > log->lh_xid) {
				syslog(LOG_INFO,
		"__resync_log: Incomplete last update transaction, removing.");
				while (log->lh_tail->lu_xid > log->lh_xid) {
					log->lh_tail = log->lh_tail->lu_prev;
					i--;
					if (! log->lh_tail)
						break;
				}
			} else
				log->lh_tail = prev;
			log->lh_num = i;
		} else {
			log->lh_tail = NULL;
			log->lh_num = 0;
		}
	} 
	logsize = (log->lh_tail) ? LOG_SIZE(log) : sizeof(log_hdr);
	if (verbose)
		syslog(LOG_INFO, "Log size is %d bytes", logsize);
	msync((caddr_t)log, logsize, 0); /* Could take a while */
	/* This is to save us from crashing during the msync */
	log->lh_addr = log;
	log->lh_state = LOG_STABLE;
	msync((caddr_t)log, sizeof(log_hdr), 0);
	return 0;
}

/*
 * map_log()
 * 
 * This function maps in the logfile into the address space of thenis 
 * server process. After the log is successfully mapped it is "relocated"
 * so that the pointers in the file are valid for the log's position in
 * memory. Once relocated, the log is ready for use. This function returns
 * 0 if the log file is OK and !0 if it is corrupted. 
 *
 * 	Error numbers :
 *		-4	File not found.
 *		-5	Cannot MMAP file
 *		-6	Corrupt file, bad magic number in header.
 *		-7	Unknonwn (illegal) state value
 */

unsigned long __maxloglen = MAXLOGLEN;
unsigned long __loghiwater = (MAXLOGLEN * 3) / 4;

int
map_log(p)
	int	p;	/* Private flag */
{
	char		logname[80];
	int		error, fd;
	log_upd		*update;
	log_hdr		tmp_hdr;
	log_entry	*entry_1, *entry_2;
	struct stat	st;
	long		log_size;

	sprintf(logname,"%s.log", nis_data(NULL));
	__nis_logfd = open(logname, O_RDWR+O_CREAT, 0600);
	if (__nis_logfd == -1) {
		syslog(LOG_ERR,"Unable to open logfile '%s'", logname);
		return -4;
	}

	/* always open the log to the correct size. */
	fstat(__nis_logfd, &st);
	__maxloglen = (st.st_size > __maxloglen) ? st.st_size : __maxloglen;
	__loghiwater = (__maxloglen * 3) / 4;

	/* Make the file if it doesn't exist */
	if (! lseek(__nis_logfd, 0L, SEEK_CUR)) {
		lseek(__nis_logfd, __maxloglen, SEEK_SET);
		write(__nis_logfd, logname, 1);
	}

	if (p)
		__nis_log = (log_hdr *)mmap(0, __maxloglen, PROT_READ+PROT_WRITE,
				MAP_PRIVATE, __nis_logfd, 0);
	else
		__nis_log = (log_hdr *)mmap(0, __maxloglen, PROT_READ+PROT_WRITE,
				MAP_SHARED, __nis_logfd, 0);

	if ((int)(__nis_log) == -1) {
		syslog(LOG_ERR, "Unable to map logfile of length %ld into address space.", __maxloglen);
		close(__nis_logfd);
		return -5;
	}

	if (__nis_log->lh_magic != LOG_HDR_MAGIC) {
		/* If it's NULL then we just created the file */
		if (__nis_log->lh_magic == 0) {
			(void) memset(__nis_log, 0, sizeof (log_hdr));
			__nis_log->lh_state = LOG_STABLE;
			__nis_log->lh_magic = LOG_HDR_MAGIC;
			__nis_log->lh_addr  = __nis_log;
			msync((caddr_t)__nis_log, sizeof(log_hdr), 0);
		} else {
			syslog(LOG_ERR, "Illegal log file, remove and restart");
			return -6;
		}
	
	}
	switch (__nis_log->lh_state) {
		case LOG_STABLE : 
			if (verbose)
				syslog(LOG_INFO, "Log state is STABLE.");
			error = __log_resync(__nis_log);
			if (error)
				return error; /* resync failed */
			break;
		case LOG_RESYNC : 
			if (verbose)
				syslog(LOG_INFO, "Log state is RESYNC.");
			error = __log_resync(__nis_log);
			if (error)
				return error; /* resync failed */
			break;
		case LOG_UPDATE :
			if (verbose)
				syslog(LOG_INFO, "Log state is IN UPDATE.");
			error = __log_resync(__nis_log);
			if (error)
				return error; /* resync failed */
			update = __nis_log->lh_tail;
			/*
			 * Check to see if the update was written to the
			 * log.
			 */
			if (update->lu_xid == __nis_log->lh_xid) {
				/* never made it, so we're done. */
				__nis_log->lh_state = LOG_STABLE;
				msync((caddr_t)__nis_log, sizeof(log_hdr), 0);
			}
			/* Back out the change */
			return (abort_transaction(0));
			break;
		case LOG_CHECKPOINT :
			if (verbose)
				syslog(LOG_INFO, "Log state is IN CHECKPOINT.");
			strcpy(logname, nis_data(BACKUP_LOG));
			fd = open(logname, O_RDONLY);
			if (fd == -1) {
				syslog(LOG_ERR, "map_log: missing backup.");
				if (p) {
					__nis_log->lh_state = LOG_RESYNC;
					return (__log_resync(__nis_log));
				}
				return  -1;
			}
			error = read(fd, &log_size, sizeof(long));
			if (error == -1) {
				syslog(LOG_ERR, 
					"map_log: unable to read backup");
				close(fd);
				return (-1);
			}
			error = read(fd, __nis_log, log_size);
			close(fd);
			if ((error == -1) || (error != log_size)) {
				__nis_log->lh_state = LOG_CHECKPOINT;
				syslog(LOG_ERR,
				"map_log: Backup log truncated, fatal error.");
				return (-1);
			}
			/* Manually resync the log */
			error = __log_resync(__nis_log); 
			if (! error) {
				unlink(logname);
				break;
			}
			syslog(LOG_ERR, 
			"map_log: Unable to resync after checkpoint restore.");
			break;
		default : 
			syslog(LOG_ERR, 
				"Illegal log state, aborting.");
			return -7;
	}
	/* At this point everything should be cool. */
	return 0;
}

