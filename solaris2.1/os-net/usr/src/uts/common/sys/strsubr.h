/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_STRSUBR_H
#define	_SYS_STRSUBR_H

#pragma ident	"@(#)strsubr.h	1.23	92/08/31 SMI"	/* SVr4.0 1.17	*/

/*
 * WARNING:
 * Everything in this file is private, belonging to the
 * STREAMS subsystem.  The only guarantee made about the
 * contents of this file is that if you include it, your
 * code will not port to the next release.
 */
#include <sys/stream.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * In general, the STREAMS locks are disjoint; they are only held
 * locally, and not simulataneously by a thread.  However, module
 * code, including at the stream head, requires some locks to be
 * acquired in order for its safety.
 *	1. Stream level claim.  This prevents the value of q_next
 *		from changing while module code is executing.
 *	2. Queue level claim.  This prevents the value of q_ptr
 *		from changing while put or service code is executing.
 *		In addition, it provides for queue single-threading
 *		for QPAIR and PERQ MT-safe modules.
 *	3. Stream head lock.  May be held by the stream head module
 *		to implement a read/write/open/close monitor.
 *	4. Queue lock.  May be acquired by utility routines on
 *		behalf of a module.
 */

/*
 * In general, sd_lock protects the consistency of the stdata
 * structure.  Additionally, it is used with sd_monitor
 * to implement an open/close monitor.  In particular, it protects
 * the following fields:
 *	sd_iocblk
 *	sd_flag
 *	sd_iocid
 *	sd_iocwait
 *	sd_sidp
 *	sd_pgidp
 *	sd_wroff
 *	sd_rerror
 *	sd_werror
 *	sd_pushcnt
 *	sd_sigflags
 *	sd_siglist
 *	sd_eventflags
 *	sd_eventlist
 *	sd_pollist
 *	sd_mark
 *	sd_closetime
 *	sd_rtime
 *
 * The following fields are modified only by the allocator, which
 * has exclusive access to them at that time:
 *	sd_wrq
 *	sd_strtab
 *
 * The following field is protected by the overlying filesystem
 * code, guaranteeing single-threading of opens:
 *	sd_vnode
 *
 * If unsafe_driver is needed, it should be acquired before
 *	Stream-level locks such as sd_lock are acquired.  Stream-
 *	level locks should be acquired before any queue-level locks
 *	are acquired.
 *
 * The stream head write queue lock(sd_wrq) is used to protect the
 * fields qn_maxpsz and qn_minpsz because freezestr() which is
 * necessary for strqset() only gets the queue lock.
 */

/*
 * Header for a stream: interface to rest of system.
 */
typedef struct stdata {
	struct queue *sd_wrq;		/* write queue */
	struct msgb *sd_iocblk;		/* return block for ioctl */
	struct vnode *sd_vnode;		/* pointer to associated vnode */
	struct streamtab *sd_strtab;	/* pointer to streamtab for stream */
	long sd_flag;			/* state/flags */
	long sd_iocid;			/* ioctl id */
	struct pid *sd_sidp;		/* controlling session info */
	struct pid *sd_pgidp;		/* controlling process group info */
	ushort sd_iocwait;		/* count of procs waiting to do ioctl */
	ushort sd_wroff;		/* write offset */
	int sd_rerror;			/* read error to set u.u_error */
	int sd_werror;			/* write error to set u.u_error */
	int sd_pushcnt;			/* number of pushes done on stream */
	int sd_sigflags;		/* logical OR of all siglist events */
	struct strevent *sd_siglist;	/* pid linked list to rcv SIGPOLL sig */
	int sd_eventflags;		/* logical OR of all eventlist events */
	struct strevent *sd_eventlist;	/* linked list to rcv general events */
	struct pollhead sd_pollist;	/* list of all pollers to wake up */
	struct msgb *sd_mark;		/* "marked" message on read queue */
	int sd_closetime;		/* time to wait to drain q in close */
	clock_t sd_rtime;		/* time to release held message */
	kmutex_t sd_lock;		/* protect head consistency */
	kcondvar_t sd_monitor;		/* open/close/push/pop monitor */
	kcondvar_t sd_iocmonitor;	/* ioctl single-threading */
	long	sd_qn_minpsz;		/* These two fields are a performance */
	long	sd_qn_maxpsz;		/* enhancements, cache the values in */
					/* the stream head so we don't have */
					/* to ask the module below the stream */
					/* head to get this information. */
} stdata_t;

/*
 * stdata flag field defines
 */
#define	IOCWAIT		0x00000001	/* Someone wants to do ioctl */
#define	RSLEEP		0x00000002	/* Someone wants to read/recv msg */
#define	WSLEEP		0x00000004	/* Someone wants to write */
#define	STRPRI		0x00000008	/* An M_PCPROTO is at stream head */
#define	STRHUP		0x00000010	/* Device has vanished */
#define	STWOPEN		0x00000020	/* waiting for 1st open */
#define	STPLEX		0x00000040	/* stream is being multiplexed */
#define	STRISTTY	0x00000080	/* stream is a terminal */
#define	RMSGDIS		0x00000100	/* read msg discard */
#define	RMSGNODIS	0x00000200	/* read msg no discard */
#define	STRDERR		0x00000400	/* fatal read error from M_ERROR */
#define	STRTIME		0x00000800	/* used with timeout strtime */
#define	STR2TIME	0x00001000	/* used with timeout str2time */
#define	STR3TIME	0x00002000	/* used with timeout str3time */
#define	STRCLOSE	0x00004000	/* wait for a close to complete */
#define	SNDMREAD	0x00008000	/* used for read notification */
#define	OLDNDELAY	0x00010000	/* use old TTY semantics for */
					/* NDELAY reads and writes */
#define	RDBUFWAIT	0x00020000	/* used with bufcall in strqbuf() */
#define	STRSNDZERO	0x00040000	/* send 0-length msg. down pipe/FIFO */
#define	STRTOSTOP	0x00080000	/* block background writes */
#define	RDPROTDAT	0x00100000	/* read M_[PC]PROTO contents as data */
#define	RDPROTDIS	0x00200000	/* discard M_[PC]PROTO blocks and */
					/* retain data blocks */
#define	STRMOUNT	0x00400000	/* stream is mounted */
#define	STRSIGPIPE	0x00800000	/* send SIGPIPE on write errors */
#define	STRDELIM	0x01000000	/* generate delimited messages */
#define	STWRERR		0x02000000	/* fatal write error from M_ERROR */
#define	STRHOLD		0x04000000	/* enable strwrite message coalescing */
#define	STRPLUMB	0x08000000	/* push/pop pending */
#define	STR4TIME	0x10000000	/* used with timeout kstr_msg_poll */
#define	STREOPENFAIL	0x20000000	/* indicates if re-open has failed */

/*
 * async become_writer() callbacks pending on an outer perimeter sync queue
 */
struct callback {
	void 		(*cb_fcn)();
	queue_t		*cb_queue;
	struct msgb	*cb_mp;
	struct callback	*cb_next;
};

/*
 * Each queue points to a sync queue (the inner perimeter) which keeps
 * track of the number of threads that are inside a given queue (sq_count)
 * and also is used to implement the asynchronous putnext
 * (by queueing messages if the queue can not be entered.)
 *
 * In addition a module writer can declare that the module has an outer
 * perimeter (by setting D_MTOUTPERIM) in which case all inner perimeter
 * syncq's for the module point (through sq_outer) to an outer perimeter
 * syncq. The outer perimeter consists of the doubly linked list (sq_onext and
 * sq_oprev) linking all the inner perimeter syncq's with out outer perimeter
 * syncq. This is used to implement become_writer (an asynchronous way of
 * getting exclusive access at the outer perimeter) and outer_enter/exit
 * which are used by the framework to acquire exclusive access to the outer
 * perimeter during open and close of modules that have set D_MTOUTPERIM.
 *
 *
 * In the inner perimeter case these fields are used in the unions:
 * 	sq_save		(available for use by machine dependent code)
 *	squ_head
 *	squ_tail
 * In the outer perimeter case these fields are used in the unions:
 *	squ_cbhead
 *	squ_cbtail
 *
 * Note: machine dependent optmized versions of putnext may depend
 * on the order of sq_flags and sq_count (so that they can e.g.
 * read these two fields in a single load instruction.)
 *
 */
struct syncq {
	kmutex_t	sq_lock;	/* atomic access to syncq */
	double		sq_save;	/* used by machine dependent, */
					/* optimized putnext */
	u_short		sq_count;	/* # threads inside */
	u_short		sq_flags;	/* type and flags */
	union {
		mblk_t		*squ_head;   /* queue of deferred messages */
		struct callback *squ_cbhead; /* for outer perimeter */
	} head;
	union {
		mblk_t		*squ_tail;   /* queue of deferred messages */
		struct callback	*squ_cbtail; /* for outer perimeter */
	} tail;
	kcondvar_t 	sq_wait;	/* block on this sync queue */

	u_long		sq_ref;		/* queue instances using it */

	/*
	 * Links forming an outer perimeter from one outer syncq and
	 * a set of inner sync queues.
	 */
	struct syncq	*sq_outer;	/* Pointer to outer perimeter */
	struct syncq	*sq_onext;	/* Linked list of syncq's making */
	struct syncq	*sq_oprev;	/* up the outer perimeter. */
};
#define	sq_head		head.squ_head
#define	sq_cbhead	head.squ_cbhead
#define	sq_tail		tail.squ_tail
#define	sq_cbtail	tail.squ_cbtail

typedef struct syncq syncq_t;

/*
 * sync queue state flags (SQ_UNSAFE and SQ_HOT are actually syncq types)
 */
#define	SQ_EXCL		0x0001		/* exclusive access to inner */
					/*	perimeter */
#define	SQ_BLOCKED	0x0002		/* qprocsoff */
#define	SQ_FROZEN	0x0004		/* freezestr */
#define	SQ_WRITER	0x0008		/* become_writer pending or running */
#define	SQ_QUEUED	0x0010		/* messages on syncq */
#define	SQ_WANTWAKEUP	0x0020		/* do cv_broadcast */

#define	SQ_HOT		0x0040		/* Multiple threads inside syncq */
#define	SQ_UNSAFE	0x0080		/* The unsafe syncq */

#define	SQ_TYPEMASK	(SQ_HOT|SQ_UNSAFE)
/*
 * If any of these flags are set it is not possible for a thread to
 * enter a put or service procedure. Instead it must either block
 * or put the message on the syncq.
 */
#define	SQ_GOAWAY	(SQ_EXCL|SQ_BLOCKED|SQ_FROZEN|SQ_WRITER|SQ_QUEUED)
/*
 * If any of these flags are set it not possible to drain the syncq
 */
#define	SQ_STAYAWAY	(SQ_BLOCKED|SQ_FROZEN|SQ_WRITER)



/*
 * Structure of list of processes to be sent SIGSEL signal
 * on request, or for processes sleeping on select().  The valid
 * SIGSEL events are defined in stropts.h, and the valid select()
 * events are defined in select.h.
 */
struct strevent {
	union {
		struct {
			struct proc	*procp;
			long		events;
		} e;	/* stream event */
		struct {
			void (*func)();
			long arg;
			int size;
			char unsafe;
		} b;	/* bufcall event */
	} x;
	struct strevent *se_next;
};

#define	se_procp	x.e.procp
#define	se_events	x.e.events
#define	se_func		x.b.func
#define	se_arg		x.b.arg
#define	se_size		x.b.size
#define	se_unsafe	x.b.unsafe

#define	SE_SLEEP	0	/* ok to sleep in allocation */
#define	SE_NOSLP	1	/* don't sleep in allocation */

/*
 * bufcall list
 */
struct bclist {
	struct strevent	*bc_head;
	struct strevent	*bc_tail;
};

/*
 * Structure used to track mux links and unlinks.
 */
struct mux_node {
	long		 mn_imaj;	/* internal major device number */
	ushort		 mn_indegree;	/* number of incoming edges */
	struct mux_node *mn_originp;	/* where we came from during search */
	struct mux_edge *mn_startp;	/* where search left off in mn_outp */
	struct mux_edge *mn_outp;	/* list of outgoing edges */
	uint		 mn_flags;	/* see below */
};

/*
 * Flags for mux_nodes.
 */
#define	VISITED	1

/*
 * Edge structure - a list of these is hung off the
 * mux_node to represent the outgoing edges.
 */
struct mux_edge {
	struct mux_node	*me_nodep;	/* edge leads to this node */
	struct mux_edge	*me_nextp;	/* next edge */
	int		 me_muxid;	/* id of link */
};

/*
 * Structure to keep track of resources that have been allocated
 * for streams - an array of these are kept, one entry per
 * resource.  This is used by crash to dump the data structures.
 */

struct strinfo {
	void	*sd_head;	/* head of in-use list */
	int	sd_cnt;		/* total # allocated */
};

#define	DYN_STREAM	0	/* for stream heads */
#define	DYN_QUEUE	1	/* for queues */
#define	DYN_MSGBLOCK	2	/* for message blocks */
#define	DYN_MDBBLOCK	3	/* for mesg/data/buffer triplets */
#define	DYN_LINKBLK	4	/* for mux links */
#define	DYN_STREVENT	5	/* for stream event cells */
#define	DYN_QBAND	6	/* for qband structures */

#define	NDYNAMIC	7	/* number of different data types that are */
				/* dynamically allocated */

/*
 * The following structures are mainly used to keep track of
 * the resources that have been allocated so crash can find
 * them (they are stored in a doubly-linked list with the head
 * of it stored in the Strinfo array.  Other data may be stored
 * away here too since this is private to streams.  Pointers
 * to these objects are returned by the allocating procedures,
 * which are later passed to the freeing routine.  The data
 * structure itself must appear first because the pointer is
 * overloaded to refer to both the structure itself or its
 * envelope, depending on context.
 */

/*
 * Stream head info
 */
struct shinfo {
	stdata_t	sh_stdata;	/* must be first */
	struct shinfo	*sh_next;	/* next in list */
	struct shinfo	*sh_prev;	/* previous in list */
};

/*
 * Stream event info
 */
struct seinfo {
	struct strevent	s_strevent;	/* must be first */
	struct seinfo	*s_next;	/* next in list */
	struct seinfo	*s_prev;	/* previous in list */
};

/*
 * Queue info
 * XXX Thye syncq is included here to reduce memory fragmentation
 * for kernel memory allocators that only allocate in sizes that are
 * powers of two. If the kernel memory allocator changes this should
 * be revisitd.
 */

struct queinfo {
	struct queue	qu_rqueue;	/* read queue - must be first */
	struct queue	qu_wqueue;	/* write queue - must be second */
	struct syncq	qu_syncq;	/* syncq - must be third */
	struct queinfo	*qu_next;	/* next in list */
	struct queinfo	*qu_prev;	/* previous in list */
};



/*
 * Multiplexed streams info
 */
struct linkinfo {
	struct linkblk	li_lblk;	/* must be first */
	struct file	*li_fpdown;	/* file pointer for lower stream */
	struct linkinfo	*li_next;	/* next in list */
	struct linkinfo *li_prev;	/* previous in list */
};

/*
 * Qband info
 */
struct qbinfo {
	struct qband	qbi_qband;	/* must be first */
	struct qbinfo	*qbi_next;	/* next in list */
	struct qbinfo	*qbi_prev;	/* previous in list */
};

/*
 * List of syncq's used by freeezestr/unfreezestr
 */
struct syncql {
	struct syncql	*sql_next;
	union {
		syncq_t	*sql_u_sq;
		u_long	sql_u_key;	/* for sorting */
	} sql_u;
#define	sql_sq	sql_u.sql_u_sq
#define	sql_key	sql_u.sql_u_key
};

typedef struct syncql syncql_t;

#define	SQLIST_ALLOC()	\
	(syncql_t *)kmem_zalloc(sizeof (syncql_t), KM_SLEEP)
#define	SQLIST_FREE(sql)	kmem_free((caddr_t)sql, sizeof (syncql_t))


/*
 * Miscellaneous parameters and flags.
 */

/*
 * amount of time to hold small messages in strwrite hoping to to
 * able to append more data from a subsequent write.  one tick min.
 */
#define	STRSCANP	((10*HZ+999)/1000)	/* 10 ms in ticks */

/*
 * Finding related queues
 */
#define	STREAM(q)	((q)->q_stream)
#define	SQ(rq)		((syncq_t *)((rq) + 2))

/*
 * Locking macros
 */
#define	QLOCK(q)	(&(q)->q_lock)
#define	SQLOCK(sq)	(&(sq)->sq_lock)

#define	CLAIM_QNEXT_LOCK(stp)	mutex_enter(&(stp)->sd_lock)
#define	RELEASE_QNEXT_LOCK(stp)	mutex_exit(&(stp)->sd_lock)

/*
 * Default timeout in seconds for ioctls and close
 */
#define	STRTIMOUT 15

/*
 * Flag values for stream io waiting procedure (strwaitq)
 */
#define	WRITEWAIT	0x1	/* waiting for write event */
#define	READWAIT	0x2	/* waiting for read event */
#define	NOINTR		0x4	/* error is not to be set for signal */
#define	GETWAIT		0x8	/* waiting for getmsg event */

/*
 * Copy modes for tty and I_STR ioctls
 */
#define	U_TO_K 	01			/* User to Kernel */
#define	K_TO_K  02			/* Kernel to Kernel */

/*
 * canonical structure definitions
 */

#define	STRLINK		"lli"
#define	STRIOCTL	"iiil"
#define	STRPEEK		"iiliill"
#define	STRFDINSERT	"iiliillii"
#define	O_STRRECVFD	"lssc8"
#define	STRRECVFD	"lllc8"
#define	STRNAME		"c0"
#define	STRINT		"i"
#define	STRTERMIO	"ssssc12"
#define	STRTERMCB	"c6"
#define	STRSGTTYB	"c4i"
#define	STRTERMIOS	"llllc20"
#define	STRLIST		"il"
#define	STRSEV		"issllc1"
#define	STRGEV		"ili"
#define	STREVENT	"lssllliil"
#define	STRLONG		"l"
#define	STRBANDINFO	"ci"

#define	STRPIDT		"l"

/*
 * Tables we reference during open(2) processing.
 */
#define	CDEVSW	0
#define	FMODSW	1

/*
 * Mux defines.
 */
#define	LINKNORMAL	0x01		/* normal mux link */
#define	LINKPERSIST	0x02		/* persistent mux link */
#define	LINKTYPEMASK	0x03		/* bitmask of all link types */
#define	LINKCLOSE	0x04		/* unlink from strclose */
#define	LINKIOCTL	0x08		/* unlink from strioctl */
#define	LINKNOEDGE	0x10		/* no edge to remove from graph */

/*
 * Definitions of Streams macros and function interfaces.
 */

/*
 *  Queue scheduling macros
 */
#define	setqsched()	qrunflag = 1	/* set up queue scheduler */
#define	qready()	qrunflag	/* test if queues are ready to run */

/*
 * Macros dealing with mux_nodes.
 */
#define	MUX_VISIT(X)	((X)->mn_flags |= VISITED)
#define	MUX_CLEAR(X)	((X)->mn_flags &= (~VISITED)); \
			((X)->mn_originp = NULL)
#define	MUX_DIDVISIT(X)	((X)->mn_flags & VISITED)

/*
 * Declarations of private routines.
 */
#if defined(__STDC__)

extern struct strevent;
extern void strsendsig(struct strevent *, int, long);
extern void strevpost(struct stdata *, int, long);
extern void strdrpost(mblk_t *);
extern int qattach(queue_t *, dev_t *, int, int, int, cred_t *);
extern int qreopen(queue_t *, dev_t *, int, cred_t *);
extern void qdetach(queue_t *, int, int, cred_t *);
extern void strtime(struct stdata *);
extern void enterq(queue_t *);
extern void leaveq(queue_t *);
extern void str2time(struct stdata *);
extern void str3time(struct stdata *);
extern int putiocd(mblk_t *, mblk_t *, caddr_t, int, int, char *);
extern int getiocd(mblk_t *, caddr_t, int, char *);
extern struct linkinfo *alloclink(queue_t *, queue_t*, struct file *);
extern void lbfree(struct linkinfo *);
extern int linkcycle(stdata_t *, stdata_t *);
extern struct linkinfo *findlinks(stdata_t *, int, int);
extern queue_t *getendq(queue_t *);
extern int munlink(struct stdata *, struct linkinfo *, int, cred_t *, int *);
extern int munlinkall(struct stdata *, int, cred_t *, int *);
extern int mux_addedge(stdata_t *, stdata_t *, int);
extern void mux_rmvedge(stdata_t *, int);
extern void setq(queue_t *, struct qinit *, struct qinit *);
extern struct strbuf;
extern struct uio;
extern int strmakemsg(struct strbuf *, int, struct uio *, struct stdata *,
	long, mblk_t **);
extern int strwaitbuf(int, int);
extern struct thread;
extern void strunbcall(int, kthread_id_t);
extern int strwaitq(struct stdata *, int, off_t, int, int *);
extern void strqbuf(struct stdata *);
extern struct proc;
extern int strctty(struct proc *, struct stdata *);
extern struct stdata *shalloc(queue_t *);
extern void shfree(struct stdata *s);
extern queue_t *allocq(void);
extern void freeq(queue_t *);
extern qband_t *allocband(void);
extern void freeband(qband_t *);
extern struct strevent *sealloc(int);
extern void sefree(struct strevent *);
extern void queuerun(void);
extern void runqueues(void);
extern int findmod(char *);
extern void adjfmtp(char **, mblk_t *, int);
extern int str2num(char **);
extern void setqback(queue_t *, unsigned char);
extern int strcopyin(caddr_t, caddr_t, unsigned int, char *, int);
extern int strcopyout(caddr_t, caddr_t, unsigned int, char *, int);
extern void strsignal(struct stdata *, int, long);
extern void strscan(void);
extern void enterq(queue_t *);
extern void leaveq(queue_t *);
extern void strexclusive(queue_t *);
extern void strshare(queue_t *);
extern void runbuffcalls(void);
extern void rmv_qp(queue_t **, queue_t **qtail, queue_t *qp);
extern void disable_svc(queue_t *);
extern void remove_runlist(queue_t *);
extern void wait_svc(queue_t *);
extern void freemsg_flush(mblk_t *);
extern void backenable(queue_t *, int);

extern void claimq(queue_t *);
extern void releaseq(queue_t *);
extern void removeq(queue_t *);
extern void insertq(struct stdata *, queue_t *);
extern void blockq(queue_t *);
extern void unblockq(queue_t *);
extern void fill_syncq(syncq_t *, queue_t *, mblk_t *);
extern void drain_syncq(syncq_t *);
extern void flush_syncq(syncq_t *, queue_t *);

extern void outer_enter(syncq_t *outer, syncq_t *sq, u_long flags);
extern void outer_exit(syncq_t *outer, syncq_t *sq);

extern void become_writer(queue_t *q, mblk_t *mp, void (*func)());

extern mblk_t *esballoca(unsigned char *, int, int, frtn_t *);

#else

extern struct strevent;
extern void strsendsig(/* struct strevent *, int, long */);
extern void strevpost(/* struct stdata *, int, long */);
extern void strdrpost(/* mblk_t * */);
extern int qattach(/* queue_t *, dev_t *, int, int, int, cred_t * */);
extern int qreopen(/* queue_t *, dev_t *, int, cred_t * */);
extern void qdetach(/* queue_t *, int, int, cred_t * */);
extern void strtime(/* struct stdata * */);
extern void enterq(/* queue_t * */);
extern void leaveq(/* queue_t * */);
extern void str2time(/* struct stdata * */);
extern void str3time(/* struct stdata * */);
extern int putiocd(/* mblk_t *, mblk_t *, caddr_t, int, int, char * */);
extern int getiocd(/* mblk_t *, caddr_t, int, char * */);
extern struct linkinfo *alloclink(/* queue_t *, queue_t*, struct file * */);
extern void lbfree(/* struct linkinfo * */);
extern int linkcycle(/* stdata_t *, stdata_t * */);
extern struct linkinfo *findlinks(/* stdata_t *, int, int */);
extern queue_t *getendq(/* queue_t * */);
extern int munlink(/* struct stdata *, struct linkinfo *, int, cred_t *,
		int * */);
extern int munlinkall(/* struct stdata *, int, cred_t *, int * */);
extern int mux_addedge(/* stdata_t *, stdata_t *, int */);
extern void mux_rmvedge(/* stdata_t *, int */);
extern void setq(/* queue_t *, struct qinit *, struct qinit * */);
extern struct strbuf;
extern struct uio;
extern int strmakemsg(/* struct strbuf *, int, struct uio *, struct stdata *,
	long, mblk_t ** */);
extern int strwaitbuf(/* int, int */);
extern struct thread;
extern void strunbcall(/* int, kthread_id_t */);
extern int strwaitq(/* struct stdata *, int, off_t, int, int * */);
extern void strqbuf(/* struct stdata * */);
extern struct proc;
extern int strctty(/* struct proc *, struct stdata * */);
extern struct stdata *shalloc(/* queue_t * */);
extern void shfree(/* struct stdata *s */);
extern queue_t *allocq(/* void */);
extern void freeq(/* queue_t * */);
extern qband_t *allocband(/* void */);
extern void freeband(/* qband_t * */);
extern struct strevent *sealloc(/* int */);
extern void sefree(/* struct strevent * */);
extern void queuerun(/* void */);
extern void runqueues(/* void */);
extern int findmod(/* char * */);
extern void adjfmtp(/* char **, mblk_t *, int */);
extern int str2num(/* char ** */);
extern void setqback(/* queue_t *, unsigned char */);
extern int strcopyin(/* caddr_t, caddr_t, unsigned int, char *, int */);
extern int strcopyout(/* caddr_t, caddr_t, unsigned int, char *, int */);
extern void strsignal(/* struct stdata *, int, long */);
extern void strscan(/* void */);
extern void enterq(/* queue_t * */);
extern void leaveq(/* queue_t * */);
extern void strexclusive(/* queue_t * */);
extern void strshare(/* queue_t * */);
extern void runbuffcalls(/* void */);
extern void rmv_qp(/* queue_t **, queue_t **qtail, queue_t *qp */);
extern void disable_svc(/* queue_t * */);
extern void remove_runlist(/* queue_t * */);
extern void wait_svc(/* queue_t * */);
extern void freemsg_flush(/* mblk_t * */);
extern void backenable(/* queue_t *, int */);

extern void claimq(/* queue_t * */);
extern void releaseq(/* queue_t * */);
extern void removeq(/* queue_t * */);
extern void insertq(/* struct stdata *, queue_t * */);
extern void blockq(/* queue_t * */);
extern void unblockq(/* queue_t * */);
extern void fill_syncq(/* syncq_t *, queue_t *, mblk_t * */);
extern void drain_syncq(/* syncq_t * */);
extern void flush_syncq(/* syncq_t *, queue_t * */);

extern void outer_enter(/* syncq_t *outer, syncq_t *sq, u_long flags */);
extern void outer_exit(/* syncq_t *outer, syncq_t *sq */);

extern void become_writer(/* queue_t *q, mblk_t *mp, void (*func)() */);

extern mblk_t *esballoca(/* unsigned char *, int, int, frtn_t * */);

#endif /* __STDC__ */

/*
 * shared or externally configured data structures
 */
extern int strmsgsz;			/* maximum stream message size */
extern int strctlsz;			/* maximum size of ctl message */
extern int nstrpush;			/* maximum number of pushes allowed */
extern struct strstat strst;		/* STREAMS statistics structure */

extern queue_t	*qhead;		/* head of runnable services list */
extern queue_t	*qtail;		/* tail of runnable services list */
extern kmutex_t	service_queue;	/* protects qhead and qtail */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_STRSUBR_H */
