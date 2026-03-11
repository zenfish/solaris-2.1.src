#ident	"@(#)asynchlwp.c	1.11	92/08/12 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/asm_linkage.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/procset.h>
#include <sys/signal.h>
#include <sys/siginfo.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/ucontext.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>
#include <limits.h>
#include <sys/asynch.h>
#include <lwp.h>

#define	DEBUG 1

#undef	ASSERT
extern int assfail(char *, char *, int);
#define	ASSERT(EX) ((void)((EX) || assfail(#EX, __FILE__, __LINE__)))

#define	AIO_DONE 2	/* AIO_INPROGRESS = -2 */
#define	AIO_CANCELLED 3

struct aio_args {
	int 		fd;
	caddr_t		buf;
	int		bufsz;
	int		offset;
};

struct aio_state {
	struct aio_state	*aios_link;	/* hash chain link */
	struct aio_state	*aios_forw;	/* in/done link */
	struct aio_state	*aios_back;	/* in/done link */
	struct aio_lwp		*aios_alp;	/* associate req. with lwp */
	int			aios_op;	/* read or write */
	int			aios_state;	/* inprogress, cancelled */
	aio_result_t		*aios_resultp;
	struct aio_args 	aios_args;	/* arglist */
};

struct aio_lwp{
	struct aio_lwp *al_next;
	struct aio_state *al_state;
	lwpid_t al_lid;
	caddr_t al_stk;
};

void aiocancel_all(int);
void exit_auxlwps();
static int aiorw(int, caddr_t, int, off_t, int, aio_result_t *, int);
static void do_request(struct aio_lwp *);
static void do_request_internal(struct aio_state *);
static void libaiohandler();
static int setup_auxlwp();
static struct aio_state *aio_dequeue();
static void aio_enqueue(struct aio_state **, struct aio_state *);
static aio_hash_insert(aio_result_t *, struct aio_state *);
static struct aio_state *aio_hash_del(aio_result_t *);
static int alloc_aio(struct aio_state **);
static void free_aio(struct aio_state *);

#define	AIOREAD 0
#define	AIOWRITE 1
#define	AIOHASH(resultp)  (((unsigned)(resultp) >> 3) % hashsz);
#define	ALWAYS 1

extern void (*_siguhandler[])();

static int __aiostksz = 0;
static lwp_mutex_t aio_mutex;
static int __pid;
static int hashsz = 0;
static struct aio_state **aio_hash;
static struct aio_state *aio_freelist;
static int aio_freelist_cnt;

static sigset_t aio_fullset = {-1, -1, -1, -1};

/*
 * Need to insure SIGLWP is unmasked for lwps
 */
static sigset_t aio_auxset = {-1, -1, -1, -1};	/* sig. msk for aux. lwps */
static struct sigaction cancelact = {0, 0, 0, 0, 0, 0};
static struct aio_lwp *aio_lwplist = NULL; 	/* the list of aio lwps */

static struct aio_state *aio_done;
static cond_t aio_done_cv = {0};
static int aio_done_cnt = 0;

/*
 * Input queue of requests which is serviced by the aux. lwps.
 */
static lwp_cond_t aio_in_cv = {0};
static struct aio_state *aio_in;

static int max_lwps_cached = 0;		/* max. number of lwps for library */
static int aio_outstand_cnt = 0;	/* # of active outstanding */
static int naio_lwps = 0;		/* current # of lwps */
static int naio_lwps_idle = 0;
static int exiting_auxlwps = 0;

int aio_inuse;

int
__aio_init()
{
	struct sigaction oldact;
	sigset_t oset;
	int err = 0;

	sigprocmask(SIG_SETMASK, &aio_fullset, &oset);
	aio_lwp_mutex_lock(&aio_mutex, &err);

	max_lwps_cached = MAXASYNCHIO;

	sigdelset(&aio_auxset, SIGLWP);

	__pid = getpid();

	__aiostksz = 2 * PAGESIZE;
	__init_stacks(__aiostksz, max_lwps_cached);

	hashsz = MAXASYNCHIO;
	if ((aio_hash = (struct aio_state **)calloc(1,
	    hashsz * sizeof (struct aio_state *))) == NULL) {
		aio_lwp_mutex_unlock(&aio_mutex, &err);
		sigprocmask(SIG_SETMASK, &oset, NULL);
		return (-1);
	}

	cancelact.sa_handler = libaiohandler;
	if (sigaction(SIGLWP, &cancelact, &oldact) == -1) {
		aio_lwp_mutex_unlock(&aio_mutex, &err);
		sigprocmask(SIG_SETMASK, &oset, NULL);
		return (-1);
	}
	if (oldact.sa_handler != SIG_DFL){
		printf("__aio)init: libaio use of SIGLWP collides with user");
		_panic();
	}

	sigprocmask(SIG_SETMASK, &aio_auxset, NULL);
	if (setup_auxlwp()) {
		aio_lwp_mutex_unlock(&aio_mutex, &err);
		sigprocmask(SIG_SETMASK, &oset, NULL);
		return (-1);
	}
	naio_lwps = 1;
	aio_inuse = 1;
	aio_lwp_mutex_unlock(&aio_mutex, &err);
	sigprocmask(SIG_SETMASK, &oset, NULL);
	return (0);
}

int
aioread(fd, buf, bufsz, offset, whence, resultp)
	int fd;
	caddr_t buf;
	int bufsz;
	off_t offset;
	int whence;
	aio_result_t *resultp;
{
	if (!aio_inuse) {
		if (__aio_init() == -1)
			return (-1);
	}
	return (aiorw(fd, buf, bufsz, offset, whence, resultp, AIOREAD));
}

int
aiowrite(fd, buf, bufsz, offset, whence, resultp)
	int fd;
	caddr_t buf;
	int bufsz;
	off_t offset;
	int whence;
	aio_result_t *resultp;
{
	if (!aio_inuse) {
		if (__aio_init() == -1)
			return (-1);
	}
	return (aiorw(fd, buf, bufsz, offset, whence, resultp, AIOWRITE));
}

static int
aiorw(fd, buf, bufsz, offset, whence, resultp, mode)
	int fd;
	caddr_t buf;
	int bufsz;
	off_t offset;
	int whence;
	aio_result_t *resultp;
	int mode;
{
	static int nlwp_request = 0;
	struct aio_state *aiop = NULL;
	struct aio_args *ap = NULL;
	off_t foffset;
	struct stat stat;
	sigset_t oset;
	int err = 0;

	sigprocmask(SIG_SETMASK, &aio_auxset, &oset);
	aio_lwp_mutex_lock(&aio_mutex, &err);
	if ((naio_lwps < max_lwps_cached) && naio_lwps_idle == 0) {
		if ((++nlwp_request % 128) == 0) {
			if (setup_auxlwp()) {
				aio_lwp_mutex_unlock(&aio_mutex, &err);
				sigprocmask(SIG_SETMASK, &oset, NULL);
				return (-1);
			}
			nlwp_request = 0;
		}
	}
	if (alloc_aio(&aiop)) {
		aio_lwp_mutex_unlock(&aio_mutex, &err);
		sigprocmask(SIG_SETMASK, &oset, NULL);
		return (-1);
	};

	if (mode == AIOWRITE)
		aiop->aios_op = AIOWRITE;
	else
		aiop->aios_op = AIOREAD;

	aiop->aios_state = AIO_INPROGRESS;

	aiop->aios_resultp = resultp;
	ap = &(aiop->aios_args);
	ap->fd = fd;
	ap->buf = buf;
	ap->bufsz = bufsz;

	switch (whence) {

	case SEEK_SET:
		foffset = offset;
		break;
	case SEEK_CUR:
		if ((foffset = lseek(fd, 0, SEEK_CUR)) == -1)
			err = -1;
		else
			foffset += offset;
		break;
	case SEEK_END:
		if (fstat(fd, &stat) == -1)
			err = -1;
		else
			foffset = offset + stat.st_size;
		break;
	default:
		errno = EINVAL;
		err = -1;
	}

	if (err) {
		free_aio(aiop);
	} else {
		ap->offset = foffset;
		if (aio_hash_insert(resultp, aiop))
			free_aio(aiop);
		else {
			aio_enqueue(&aio_in, aiop);
			aio_outstand_cnt++;
			if (naio_lwps_idle)
				aio_lwp_cond_signal(&aio_in_cv, &err);
		}
	}
	aio_lwp_mutex_unlock(&aio_mutex, &err);
	sigprocmask(SIG_SETMASK, &oset, NULL);
	return (0);
}

aiocancel(resultp)
	aio_result_t *resultp;
{
	struct aio_state *cur;
	sigset_t oset;
	int err = 0;

	sigprocmask(SIG_SETMASK, &aio_fullset, &oset);
	aio_lwp_mutex_lock(&aio_mutex, &err);

	if (!aio_inuse || aio_outstand_cnt == 0) {
		errno = EACCES;
		sigprocmask(SIG_SETMASK, &oset, NULL);
		aio_lwp_mutex_unlock(&aio_mutex, &err);
		errno = EINVAL;
		return (-1);
	}

	if ((cur = aio_hash_del(resultp)) == NULL) {
		errno = EACCES;
		err = -1;
	} else {
		if (cur->aios_state == AIO_INPROGRESS) {
			cur->aios_state = AIO_CANCELLED;
			if (cur->aios_alp)
				if (lwp_kill(
				    cur->aios_alp->al_lid, SIGLWP) == -1)
					err = -1;
		} else {
			errno = EACCES;
			err = -1;
		}
	}
	aio_lwp_mutex_unlock(&aio_mutex, &err);
	sigprocmask(SIG_SETMASK, &oset, NULL);
	return (err);
}

/*
 * This must be asynch safe
 */
aio_result_t *
aiowait(uwait)
struct timeval *uwait;
{
	static int in_aiowait = 0;
	struct aio_state *done = NULL;
	aio_result_t *resultp = NULL;
	sigset_t oset;
	int err = 0;
	timestruc_t *wait, twait;


	sigprocmask(SIG_SETMASK, &aio_fullset, &oset);

	/*
	 * Fail if lock is held. It is possible for in_aiowait
	 * to be set and the lock not set if the lock was released
	 * via the lwp_cond_wait.
	 */
	if (!aio_lwp_trymutex_lock(&aio_mutex)) {
		if (in_aiowait) {
			errno = EINTR;
			sigprocmask(SIG_SETMASK, &oset, NULL);
			return ((aio_result_t *)-1);
		} else
			aio_lwp_mutex_lock(&aio_mutex, &err);
	}

	in_aiowait++;
	if (!aio_inuse || (aio_outstand_cnt == 0 && aio_done_cnt == 0)) {
		errno = EINVAL;
		in_aiowait--;
		aio_lwp_mutex_unlock(&aio_mutex, &err);
		sigprocmask(SIG_SETMASK, &oset, NULL);
		return ((aio_result_t *)-1);
	}

	while (aio_done == NULL) {
		if ((aio_outstand_cnt == 0) ||
		    (uwait && uwait->tv_usec == 0 && uwait->tv_sec == 0)) {
			errno = EINVAL;
			in_aiowait--;
			aio_lwp_mutex_unlock(&aio_mutex, &err);
			sigprocmask(SIG_SETMASK, &oset, NULL);
			return ((aio_result_t *)-1);
		} else {
			if (uwait) {
				twait.tv_sec = uwait->tv_sec;
				twait.tv_nsec = uwait->tv_usec * 1000;
				wait = &twait;
			} else
				wait = NULL;

			sigprocmask(SIG_SETMASK, &oset, NULL);
			if (aio_lwp_cond_wait(&aio_done_cv,
			    &aio_mutex, wait, &err)) {
				switch (err) {
				case ETIME :
					errno = EINTR;
					in_aiowait--;
					return (0);
				default:
					errno = err;
					in_aiowait--;
					return ((aio_result_t *) -1);
				}
			}
			sigprocmask(SIG_SETMASK, &aio_fullset, NULL);
			aio_lwp_mutex_lock(&aio_mutex, &err);
		}
	}
	done = aio_dequeue(&aio_done);
	aio_done_cnt--;
	resultp = done->aios_resultp;
	free_aio(done);
	in_aiowait--;
	aio_lwp_mutex_unlock(&aio_mutex, &err);
	sigprocmask(SIG_SETMASK, &oset, NULL);
	return (resultp);
}

/*
 * If closing by file descriptor; we will simply cancel all the outstanding
 * aio`s and return. Those aio's in question will have either noticed the
 * cancellation notice before, during, or after initiating io.
 */
void
aiocancel_all(fd)
	int fd;
{
	struct aio_state *aiop;
	sigset_t oset;
	int i;
	int err = 0;

	sigprocmask(SIG_SETMASK, &aio_fullset, &oset);
	aio_lwp_mutex_lock(&aio_mutex, &err);

	if (aio_outstand_cnt == 0) {
		aio_lwp_mutex_unlock(&aio_mutex, &err);
		sigprocmask(SIG_SETMASK, &aio_fullset, &oset);
		return;
	}
	for (i = 0, aiop = aio_hash[0]; i < hashsz; i++, aiop = aio_hash[i]) {
		while (aiop != NULL) {
			if ((aiop->aios_state == AIO_INPROGRESS) &&
			    (fd < 0 || aiop->aios_args.fd == fd)) {
				aiop->aios_state = AIO_CANCELLED;
				if (aiop->aios_alp)
					lwp_kill(aiop->aios_alp->al_lid,
					    SIGLWP);
			}
			aiop = aiop->aios_link;
		}
	}

	/*
	 * Only wait if cancelling everything
	 */
	if (fd < 0) {
		while (aio_outstand_cnt > 0) {
			aio_lwp_cond_wait(&aio_done_cv, &aio_mutex, NULL, &err);
			aio_lwp_mutex_lock(&aio_mutex, &err);
		}
	}
	aio_lwp_mutex_unlock(&aio_mutex, &err);
	sigprocmask(SIG_SETMASK, &oset, NULL);
	return;
}

void
exit_auxlwps()
{
	int i;
	int err;
	caddr_t stk;
	struct aio_lwp *alp, *next;
	sigset_t oset;

	sigprocmask(SIG_SETMASK, &aio_fullset, &oset);
	aio_lwp_mutex_lock(&aio_mutex, &err);
	exiting_auxlwps = 1;
	lwp_cond_broadcast(&aio_in_cv);
	aio_lwp_mutex_unlock(&aio_mutex, &err);

	while (naio_lwps > 0) {
		lwp_wait(NULL);
	};
	aio_lwp_mutex_lock(&aio_mutex, &err);
	for (alp = aio_lwplist; alp != NULL;) {
		aio_lwplist = alp->al_next;
		_free_stack(__aiostksz, alp->al_stk);
		alp = aio_lwplist;
	}
	_destroy_defaultstk();
	exiting_auxlwps = 0;
	aio_lwp_mutex_unlock(&aio_mutex, &err);
	sigprocmask(SIG_SETMASK, &oset, NULL);
}

static int
setup_auxlwp()
{
	struct aio_lwp *alp;
	caddr_t stk = 0;
	ucontext_t uc;

	ASSERT(MUTEX_HELD(&aio_mutex));

	if (_alloc_stack(__aiostksz, &stk) == 0) {
		errno = ENOMEM;
		return (-1);
	}

#ifdef sparc
	alp = (struct aio_lwp *)(stk + __aiostksz - sizeof (struct aio_lwp));
	memset((caddr_t)&uc, 0, sizeof (ucontext_t));
	uc.uc_sigmask = aio_auxset;
	uc.uc_mcontext.gregs[REG_PC] = (int)do_request;
	uc.uc_mcontext.gregs[REG_nPC] = (int)do_request + sizeof (int);
	uc.uc_mcontext.gregs[REG_O0] = (int)alp;
	uc.uc_mcontext.gregs[REG_SP] = SA((int)stk +
	    (__aiostksz - sizeof (struct aio_lwp) - MINFRAME));
#endif sparc
	naio_lwps++;
	if ((alp->al_lid = __lwp_create(
	    &uc, LWP_SUSPENDED)) == (lwpid_t)-1) {
		_free_stack(__aiostksz, stk);
		naio_lwps--;
		return (-1);
	}
	if (lwp_continue(alp->al_lid) == -1) {
		_free_stack(__aiostksz, stk);
		naio_lwps--;
		printf("libaio: unable to continue library lwp\n");
		_panic();
	}
	alp->al_stk = stk;
	alp->al_next = aio_lwplist;
	aio_lwplist = alp;
	return (0);
}

static void
do_request(alp)
	struct aio_lwp *alp;
{
	int err = 0;
	struct aio_state *aiop;

	lwp_setprivate((void *)alp);
	while (ALWAYS) {
		aio_lwp_mutex_lock(&aio_mutex, &err);
		while (aio_in == NULL) {
			if (exiting_auxlwps)
				goto exit_lwps;
			naio_lwps_idle++;
			aio_lwp_cond_wait(&aio_in_cv, &aio_mutex,
			    NULL, &err);
			aio_lwp_mutex_lock(&aio_mutex, &err);
			naio_lwps_idle--;
		}
		if (exiting_auxlwps)
			break;
		else {
			aiop = aio_dequeue(&aio_in);
			alp->al_state = aiop;
			aiop->aios_alp = alp;
			do_request_internal(aiop);
			aio_lwp_mutex_unlock(&aio_mutex, &err);
		}
	}

exit_lwps:
	alp->al_lid = 0;
	naio_lwps--;
	aio_lwp_mutex_unlock(&aio_mutex, &err);
	aio_lwp_exit(&err);
}

static void
do_request_internal(aiop)
	struct aio_state *aiop;
{
	struct aio_args *arg;
	struct aio_result_t *resultp;
	int err = 0;

	ASSERT(MUTEX_HELD(&aio_mutex));
	arg = &aiop->aios_args;
	resultp = aiop->aios_resultp;
	if (aiop->aios_state != AIO_CANCELLED) {
		if (aiop->aios_op == AIOREAD) {
			aio_lwp_mutex_unlock(&aio_mutex, &err);
			resultp->aio_return = aio_pread(arg->fd, arg->buf,
			    arg->bufsz, arg->offset, &err);
		} else {
			aio_lwp_mutex_unlock(&aio_mutex, &err);
			resultp->aio_return = aio_pwrite(arg->fd, arg->buf,
			    arg->bufsz, arg->offset, &err);
		}
		resultp->aio_errno = err;
		aio_lwp_mutex_lock(&aio_mutex, &err);
	}
	ASSERT(MUTEX_HELD(&aio_mutex));
	(void) aio_hash_del(resultp);
	if (aiop->aios_state == AIO_CANCELLED) {
		free_aio(aiop);
	} else {
		aiop->aios_state = AIO_DONE;
		aio_enqueue(&aio_done, aiop);
		aio_done_cnt++;
		aiop->aios_alp->al_state = 0;
		aiop->aios_alp = 0;
		if (_siguhandler[SIGIO] != SIG_DFL &&
		    _siguhandler[SIGIO] != SIG_IGN) {
			aio_kill(__pid, SIGIO, &err);
		}
	}
	aio_outstand_cnt--;
	aio_lwp_cond_signal(&aio_done_cv, &err);
}

void
libaiohandler(sig, code, uap)
	int sig;
	int code;
	ucontext_t *uap;
{
	int lwpid;
	struct aio_lwp *alp;

	if ((alp = (struct aio_lwp *)lwp_getprivate()) != NULL) {
		if (alp->al_state->aios_state != AIO_CANCELLED)
			alp->al_state->aios_resultp->aio_errno = EINTR;
	}
}

static void
aio_enqueue(head, aiop)
	struct aio_state **head;
	struct aio_state *aiop;
{
	struct aio_state *back;


	ASSERT(MUTEX_HELD(&aio_mutex));
	if (*head == NULL) {
		*head  = aiop;
		(*head)->aios_forw = aiop;
		(*head)->aios_back = aiop;
	} else {
		back = (*head)->aios_back;
		aiop->aios_back = (*head)->aios_back;
		(*head)->aios_back = aiop;
		back->aios_forw = aiop;
		aiop->aios_forw = (*head);
	}
}

static
struct aio_state *
aio_dequeue(head)
	struct aio_state **head;
{
	struct aio_state *tmp;
	struct aio_state *elem;

	ASSERT(MUTEX_HELD(&aio_mutex));
	if ((*head)->aios_forw == (*head) &&
	    (*head)->aios_back == (*head)) {
		elem = *head;
		 *head = NULL;
	} else {
		elem = *head;
		tmp = (*head)->aios_forw;
		(*head)->aios_back->aios_forw = tmp;
		tmp->aios_back = (*head)->aios_back;
		(*head) = tmp;
	}
	elem->aios_forw = NULL;
	elem->aios_back  = NULL;
	return (elem);
}

static struct aio_state *
aio_hash_del(resultp)
	aio_result_t *resultp;
{
	struct aio_state *cur;
	struct aio_state *prev;
	struct aio_state **headp;
	int i;

	i = AIOHASH(resultp);

	ASSERT(MUTEX_HELD(&aio_mutex));
	headp = &aio_hash[i];
	prev = cur = aio_hash[i];
	while (cur != NULL) {
		if (resultp == cur->aios_resultp)
			break;
		prev = cur;
		cur = cur->aios_link;
	}
	if (cur == NULL)
		return ((struct aio_state *)NULL);

	if (cur == prev) {
		*headp  = (*headp)->aios_link;
	} else
		prev->aios_link = cur->aios_link;
	return (cur);
}

static int
aio_hash_insert(resultp, aiop)
	aio_result_t *resultp;
	struct aio_state *aiop;
{
	int index;
	struct aio_state **headp;
	struct aio_state *cur;

	index = AIOHASH(resultp);
	ASSERT(MUTEX_HELD(&aio_mutex));

	headp = &aio_hash[index];
	if ((*headp = aio_hash[index]) == NULL) {
		*headp = aiop;
	} else {
		cur = *headp;
		while (cur != NULL) {
			if (resultp == cur->aios_resultp) {
				errno = EINVAL;
				return (-1);
			}
			cur = cur->aios_link;
		}
		aiop->aios_link = *headp;
		*headp = aiop;
	};
	return (0);
}

/*
 * Allocate and free aios. They are cached.
 */
static int
alloc_aio(aiopp)
	struct aio_state **aiopp;
{
	int err = 0;

	ASSERT(MUTEX_HELD(&aio_mutex));

	if (aio_freelist != NULL) {
		*aiopp = aio_freelist;
		aio_freelist = aio_freelist->aios_forw;
		aio_freelist_cnt--;
	} else
		*aiopp = (struct aio_state *)malloc(sizeof (struct aio_state));

	if (*aiopp) {
		memset((void *)*aiopp, 0, sizeof (struct aio_state));
	} else {
		errno = ENOMEM;
		err = -1;
	}
	return (err);
}

static void
free_aio(aiop)
	struct aio_state *aiop;
{
	ASSERT(MUTEX_HELD(&aio_mutex));

	if (aio_freelist_cnt >= MAXASYNCHIO)
		free(aiop);
	else {
		aiop->aios_forw = aio_freelist;
		aio_freelist = aiop;
		aio_freelist_cnt++;
	}
}
