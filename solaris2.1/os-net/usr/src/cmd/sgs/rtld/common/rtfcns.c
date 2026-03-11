/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)rtfcns.c	1.11	92/07/14 SMI"


/*
 * Utility routines for run-time linker.  some are duplicated here from libc
 * (with different names) to avoid name space collissions.
 */

#include	<sys/mman.h>
#include	<stdarg.h>
#include	<signal.h>
#include	<fcntl.h>
#include	<string.h>
#include	<ctype.h>
#include	<dlfcn.h>
#include	<unistd.h>
#include	"sgs.h"
#include	"rtld.h"
#include	"externs.h"
#include	"profile.h"
#include	"machdep.h"

#define	ERRSIZE 512	/* size of buffer for error messages */

typedef struct Space	Space;
struct	Space
{
	Space	*s_next;
	size_t	s_size;
	char	*s_ptr;
};

static Space	*space = 0;

/*
 * Null function used as place where a debugger can set a breakpoint.
 */
void
_r_debug_state()
{
	return;
}

/*
 * Function called by atexit(3C).  Calls all .fini sections in the order in
 * which the shared libraries have been loaded.  Skip any fini defined in the
 * main executable, as this will be called by crt0.
 */
void
_rt_atexit()
{
	Rt_pmap *	lm;

	for (lm = _lm_head; lm; lm = (Rt_pmap *)NEXT(lm))
		if (NAME(lm))
			if (FINI(lm))
				(*(FINI(lm)))();
}

/*
 * Add space to free list.
 */
void
_rtmkspace(char *p, size_t sz)
{
	register Space		*sp;
	register unsigned long	n = (unsigned long)p;
	register size_t		j;

	DPRINTF(DBG_MEMORY, (2, "rtld:   addr=0x%x, 0x%x bytes; space created "
		"(_rtmkspace)\n", p, sz));

	if (sz < 2 * sizeof (Space) + 64)
		return;
	j = sizeof (double) - n % sizeof (double);
	/* LINTED */
	sp = (Space *)(p + j);
	sp->s_size = sz - (j + sizeof (Space));
	sp->s_next = space;
	sp->s_ptr = (char *)(sp + 1);
	space = sp;
	return;
}

/*
 * Local heap allocator.  Very simple, does not support storage freeing.
 */
void *
_rtmalloc(register unsigned nb)
{
	Space *	sp = space, * back = 0;
	char *	tp;
	int	dz_fd;

	/*
	 * we always round to double-word boundary
	 */
	nb = DROUND(nb);
	while (sp) {
		if (sp->s_size >= nb) {
			tp = sp->s_ptr;
			if ((sp->s_size -= nb) >= 64) {
				sp->s_ptr += nb;
			} else {
				if (back == 0)
					space = sp->s_next;
				else
					back->s_next = sp->s_next;
			}
			DPRINTF(DBG_MEMORY, (2, "rtld:   addr=0x%x, 0x%x "
				"bytes; space allocated (_rtmalloc)\n",
				tp, nb));
			return (tp);
		}
		back = sp;
		sp = sp->s_next;
	}

	/*
	 * Map in at least a page of anonymous memory.  Open /dev/zero if not
	 * open, for reading anonymous memory.
	 */
	if ((dz_fd = _dz_open()) == DZ_UNAVAIL)
		return (0);
	if ((tp = (char *)mmap(0, PROUND(nb + sizeof (*sp)),
	    (PROT_READ|PROT_WRITE), MAP_PRIVATE, dz_fd, 0)) == (caddr_t)-1) {
		_rtlasterr(Lstmsg_cmdz, _rt_name, _proc_name, _proc_name,
			errno);
		return (0);
	}

	DPRINTF(DBG_MEMORY, (2, "rtld:   addr=0x%x, 0x%x bytes; space "
		"mapped from %s (_rtmalloc)\n", tp, PROUND(nb), _dz_name));

	/* LINTED */
	sp = (Space *)tp;
	tp += sizeof (*sp);
	sp->s_next = space;
	space = sp;
	sp->s_ptr = tp + nb;
	sp->s_size = PROUND(nb + sizeof (*sp)) - nb - sizeof (*sp);
	return (tp);
}

/*
 * Add an item to a linked list.
 */
static void
list_append(
	List		*list,		/* The linked list */
	const	void	*item)		/* Data item to be added */
{
	if (list->head == NULL)
		list->head = list->tail = _rtmalloc(sizeof (Listnode));
	else {
		list->tail->next = _rtmalloc(sizeof (Listnode));
		list->tail = list->tail->next;
	}
	list->tail->data = (void *) item;
	list->tail->next = NULL;
}

/*
 * Internal getenv routine.  Only strings starting with `LD_' are reserved for
 * our use.  By convention, all strings should be of the form `LD_XXXXX=', if
 * the string is followed by a non-null value the appropriate functionality is
 * enabled.
 */
const char *
_readenv(const char ** envp, int * bmode)
{
	const char *	s1;
	char *		s2;
	int		i;

	if (envp == (const char **)0)
		return ((char *)0);
	while (*envp != (const char *)0) {
		s1 = *envp++;
		if (*s1++ != 'L' || *s1++ != 'D' || *s1++ != '_')
			continue;
#ifdef DEBUG
		if (strncmp(s1, "DEBUG=", 6) == 0) {
			i = 0;
			while (s1[6] != '\0') {
				i = (i * 10) + (int)(s1[6] - '0');
				s1++;
			}
			if (i > 0 && i <= DBG_MAX)
				_debugflag = i;
			else
				usage_debug();
			continue;
		}
#endif
		if (strncmp(s1, "LIBRARY_PATH=", 13) == 0) {
			s1 += 13;
			if (*s1 != '\0')
				_envdirs = s1;
		} else if (strncmp(s1, "PRELOAD=", 8) == 0) {
			s1 += 8;
			while (isspace(*s1))
				s1++;
			if ((i = strlen(s1)) == 0)
				continue;
			s2 = _rtmalloc(++i);
			(void) strcpy(s2, s1);
			s1 = s2;
			while (*s2 != '\0') {
				if (isspace(*s2)) {
					*s2++ = '\0';
					list_append(&_preload_list, s1);
					while (isspace(*s2))
						s2++;
					s1 = s2;
				} else
					s2++;
			}
			if (s1 != s2)
				list_append(&_preload_list, s1);
		} else if (strncmp(s1, "TRACE_LOADED_OBJECTS=", 21) == 0) {
			s1 += 21;
			if (*s1 != '\0')
				_rt_tracing = *s1 - '0';
		} else if (strncmp(s1, "WARN=", 5) == 0) {
			s1 += 5;
			if (*s1 != '\0')
				_rt_warn = 1;
		} else if (strncmp(s1, "BINDINGS=", 9) == 0) {
			s1 += 9;
			if (*s1 != '\0')
				_rt_print_bindings = 1;
		} else if (strncmp(s1, "BIND_NOW=", 9) == 0) {
			s1 += 9;
			if (*s1 != '\0')
				*bmode = RTLD_NOW;
		} else if (strncmp(s1, "SIGNAL=", 7) == 0) {
			i = 0;
			while (s1[7] != '\0') {
				i = (i * 10) + (int)(s1[7] - '0');
				s1++;
			}
			_sigkill = i;
#ifdef	PROF
		} else if (strncmp(s1, "PROFILE=", 8) == 0) {
			s1 += 8;
			while (isspace(*s1))
				s1++;
			if ((i = strlen(s1)) == 0)
				continue;
			_profile_name = _rtmalloc(++i);
			(void) strcpy(_profile_name, s1);
#endif
		}
	}

	/*
	 * LD_WARN is meaningful only if tracing.
	 */
	if (!_rt_tracing)
		_rt_warn = 0;

	return (_envdirs);
}


/*
 * Local "fprintf" facilities.
 */
static char *printn(int, unsigned long, int, char *, char *, char *);
static void doprf(int, const char *, va_list, char *);
static void _rtwrite(int fd, char *buf, int len);

/*VARARGS2*/
void
_rtfprintf(int fd, const char *fmt, ...)
{
	va_list adx;
	char linebuf[ERRSIZE];

	va_start(adx, fmt);
	doprf(fd, fmt, adx, linebuf);
	va_end(adx);
}

void
_rtsprintf(char *buf, const char *fmt, ...)
{
	va_list adx;

	va_start(adx, fmt);
	doprf(-1, fmt, adx, buf);
	va_end(adx);
}

/*
 * Error recording function - we write the error string to
 * a static buffer and set a global pointer to point to the string.
 */

/*VARARGS1*/
void
_rtlasterr(const char * fmt, ...)
{
	va_list			adx;
	static char *		errptr = 0;
	static const char *	no_space = "ld.so.1: internal: "
					"can't mmap space";

	va_start(adx, fmt);
	if (!errptr)
		if ((errptr = _rtmalloc(ERRSIZE)) == 0) {
			_rt_error = (char *)no_space;
			return;
		}

	doprf(-1, fmt, adx, errptr);
	va_end(adx);
	_rt_error = errptr;
}

static void
doprf(int fd, const char *fmt, va_list adx, char *linebuf)
{
	register char c;
	register char *lbp, *s;
	int i, b, num;

#define	PUTCHAR(c)	{ \
			if (lbp >= &linebuf[ERRSIZE]) { \
				_rtwrite(fd, linebuf, lbp - linebuf); \
				lbp = linebuf; \
			} \
			*lbp++ = (c); \
			}

	lbp = linebuf;
	while ((c = *fmt++) != '\0') {
		if (c != '%') {
			PUTCHAR(c);
		} else {
			c = *fmt++;
			num = 0;
			switch (c) {

			case 'x':
			case 'X':
				b = 16;
				num = 1;
				break;
			case 'd':
			case 'D':
			case 'u':
				b = 10;
				num = 1;
				break;
			case 'o':
			case 'O':
				b = 8;
				num = 1;
				break;
			case 'c':
				b = va_arg(adx, int);
				for (i = 24; i >= 0; i -= 8)
					if ((c = ((b >> i) & 0x7f)) != 0) {
						PUTCHAR(c);
					}
				break;
			case 's':
				s = va_arg(adx, char*);
				while ((c = *s++) != 0) {
					PUTCHAR(c);
				}
				break;
			case '%':
				PUTCHAR('%');
				break;
			}
			if (num) {
				lbp = printn(fd, va_arg(adx, unsigned long), b,
					linebuf, lbp, &linebuf[ERRSIZE]);
			}
		}
	}
	_rtwrite(fd, linebuf, lbp - linebuf);
}

/*
 * Printn prints a number n in base b.
 */
static char
*printn(int fd, unsigned long n, int b, char *linebufp, register char *lbp,
    char *linebufend)
{
	char prbuf[11];			/* Local result accumulator */
	register char *cp;
	const char *nstring = "0123456789abcdef";

#undef PUTCHAR
#define	PUTCHAR(c)	{ \
			if (lbp >= linebufend) { \
				_rtwrite(fd, linebufp, lbp - linebufp); \
				lbp = linebufp; \
			} \
			*lbp++ = (char)(c); \
			}

	if (b == 10 && (int)n < 0) {
		PUTCHAR('-');
		n = (unsigned)(-(int)n);
	}
	cp = prbuf;
	do {
		*cp++ = nstring[n % b];
		n /= b;
	} while (n);
	do {
		PUTCHAR(*--cp);
	} while (cp > prbuf);
	return (lbp);
}

static void
_rtwrite(int fd, char *buf, int len)
{
	if (fd == -1) {
		*(buf + len) = '\0';
		return;
	}
	(void) write(fd, buf, len);
}

/*
 * Routines to co-ordinate the opening and closing of /dev/zero
 */

#ifdef	DEBUG
const char *		_dz_name = "/dev/zero";
#else
static const char *	_dz_name = "/dev/zero";
#endif
static int		_dz_fd = DZ_UNAVAIL;

void
_dz_init(int fd)
{
	_dz_fd = fd;
}

int
_dz_open()
{
	if (_dz_fd == DZ_UNAVAIL) {
		if ((_dz_fd = open(_dz_name, O_RDONLY)) == DZ_UNAVAIL)
			_rtlasterr(Lstmsg_cofl, _rt_name, _proc_name,
				_dz_name, errno);
	}
	return (_dz_fd);
}

void
_dz_close()
{
	if (_dz_fd != -1)
		(void) close(_dz_fd);
	_dz_fd = DZ_UNAVAIL;
}
