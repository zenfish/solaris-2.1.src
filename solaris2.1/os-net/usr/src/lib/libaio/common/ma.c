

#include <sys/mman.h>
#include <sys/param.h>
#include "lwp.h"
#include <fcntl.h>


int	_alloc_stack(int, caddr_t *);
void	_free_stack(int, caddr_t);
int	_alloc_chunk(caddr_t, int, caddr_t *);
void	_free_chunk(caddr_t, int);

int devzero = 0;

static int DEFAULTSTACKINCR = 0;
static int DEFAULTSTACK = 0;
static int MAXSTACKS = 0;
static int stack_init = 0;

struct stkcache {
	int size;
	char *next;
} _defaultstkcache;
static lwp_mutex_t _stkcachelock = {0, 0};

__init_stacks(stksz, ncached_stks)
	int stksz;
	int ncached_stks;
{
	int stkincr;

	DEFAULTSTACK = stksz;
	MAXSTACKS = ncached_stks;
	DEFAULTSTACKINCR = ((stkincr = ncached_stks/16)) ? stkincr : 2; 
}

/*
 * allocate a stack with redzone. stacks of default size are
 * cached and allocated in increments greater than 1.
 */
int
_alloc_stack(size, sp)
	int size;
	caddr_t *sp;
{
	register int i, j;
	int err;

	
	if (size == DEFAULTSTACK) {
		aio_lwp_mutex_lock(&_stkcachelock, &err);
		if (_defaultstkcache.next == NULL) {
			aio_lwp_mutex_unlock(&_stkcachelock, &err);
			/* add redzone */
			size += PAGESIZE;
			if (!_alloc_chunk(0, DEFAULTSTACKINCR*size, sp))
				return (0);
			for(i = 0; i < DEFAULTSTACKINCR; i++) {
				/*
			 	 * invalidate the top stack page.
			 	 */
				if (mprotect(*sp, PAGESIZE, PROT_NONE)) {
					perror("alloc_stack: mprotect 1"); 
					return (0);
				}
				_free_stack(DEFAULTSTACK, *sp + PAGESIZE);
				*sp += (DEFAULTSTACK + PAGESIZE);
			}		
			aio_lwp_mutex_lock(&_stkcachelock, &err);
		}
		*sp = _defaultstkcache.next;
		_defaultstkcache.next = (caddr_t)(**((long **)sp));
		_defaultstkcache.size -= 1;
		aio_lwp_mutex_unlock(&_stkcachelock, &err);
		return(1);
	} else {
		/* add redzone */
		size += PAGESIZE;
		if (!_alloc_chunk(0, size, sp))
			return (0);
		/*
		 * invalidate the top stack page.
		 */
		if (mprotect(*sp, PAGESIZE, PROT_NONE)) {
			perror("alloc_stack: mprotect 2");
			return (0);
		}
		*sp += PAGESIZE;
		return (1);
	}	
}

/*
 * free up stack space. stacks of default size are cached until some
 * high water mark and then they are also freed.
 */
void
_free_stack(size, addr)
	int size;
	caddr_t addr;
{
	int err;

	if (size == DEFAULTSTACK) {
		aio_lwp_mutex_lock(&_stkcachelock, &err);
		if (_defaultstkcache.size < MAXSTACKS) {
			*(long *)(addr) = (long)_defaultstkcache.next;
			_defaultstkcache.next = addr; 
			_defaultstkcache.size += 1;
			aio_lwp_mutex_unlock(&_stkcachelock, &err);
			return;
		}
		aio_lwp_mutex_unlock(&_stkcachelock, &err);
	}
	/* include one page for redzone */
	if (munmap(addr - PAGESIZE, size + PAGESIZE)) {
		perror("free_stack: munmap");
	}
}

void
_destroy_defaultstk()
{
	caddr_t sp;	

	while (_defaultstkcache.size > 0) {
		sp = _defaultstkcache.next;
		_defaultstkcache.next = (caddr_t)(*(long *)sp);
		_defaultstkcache.size -= 1;

		if (munmap(sp - PAGESIZE, DEFAULTSTACK + PAGESIZE)) {
			perror("free_stack: munmap");
			_panic("free_stack");
		}
	}
}

/*
 * allocate a chunk of /dev/zero memory.
 */
int
_alloc_chunk(at, size, cp)
	caddr_t at;
	int size;
	caddr_t *cp;
{
	caddr_t p;

	if (devzero == 0) {
		if ((devzero = open("/dev/zero", O_RDWR)) == -1) {
			perror("open(/dev/zero)");
			_panic("alloc_chunk");
		}
	}
	if ((*cp = mmap(at, size, PROT_READ|PROT_WRITE|PROT_EXEC, 
			MAP_PRIVATE, devzero, 0)) == (caddr_t) -1) {
		_panic("alloc_chunk: no mem");
		return (0);
	}
	return(1);
}

/*
 * free a chunk of allocated /dev/zero memory.
 */
void
_free_chunk(addr, size)
	caddr_t addr;
	int size;
{
	if (munmap(addr, size)) {
		perror("munmap");
		_panic("munmap");
	}
}
