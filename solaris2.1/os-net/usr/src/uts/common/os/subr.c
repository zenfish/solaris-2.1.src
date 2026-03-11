/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)subr.c	1.24	92/07/14 SMI"	/* SVr4.0 1.44	*/

#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/param.h>
#include <sys/vmparam.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/conf.h>
#include <sys/tuneable.h>
#include <sys/errno.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>

/*
 * Routine which sets a user error; placed in
 * illegal entries in the bdevsw and cdevsw tables.
 */

int
nodev()
{
	return (curthread->t_lwp ?
	    ttolwp(curthread)->lwp_error = ENXIO : ENXIO);
}

/*
 * Null routine; placed in insignificant entries
 * in the bdevsw and cdevsw tables.
 */

int
nulldev()
{
	return (0);
}

/*
 * Generate an unused major device number.
 */
int
getudev()
{
	static int next = 0;
	int ret;
	extern kmutex_t udevlock;

	/*
	 * As above, ensure that we start allocating major numbers
	 * above the 'devcnt' count.  The only limit we
	 * place on the number is that it should be a legal
	 * SVR4 major number (and not L_MAXMAJ which happens
	 * to be equal to devcnt in the current system)
	 */
	mutex_enter(&udevlock);
	if (next == 0)
		next = devcnt;
	if (next < (1 << L_BITSMAJOR) && next >= devcnt)
		ret = next++;
	else
		ret = -1;
	mutex_exit(&udevlock);
	return (ret);
}

/*
 * C-library string functions.  Assembler versions of others are in
 * ml/string.s.
 */

/*
 * Copy s2 to s1, truncating or null-padding to always copy n bytes.
 * Return s1.
 */

char *
strncpy(s1, s2, n)
	register char *s1, *s2;
	register size_t n;
{
	register char *os1 = s1;

	n++;
	while (--n != 0 && (*s1++ = *s2++) != '\0')
		;
	if (n != 0)
		while (--n != 0)
			*s1++ = '\0';
	return (os1);
}

/*
 * Return the ptr in sp at which the character c last
 * appears; NULL if not found
 */

#ifndef	NULL
#define	NULL 0
#endif	NULL

char *
strrchr(sp, c)
register char *sp, c;
{
	register char *r;

	r = NULL;
	do {
		if (*sp == c)
			r = sp;
	} while (*sp++);
	return (r);
}

/*
 * Compare two byte streams.  Returns 0 if they're identical, 1
 * if they're not.
 */
int
bcmp(s1, s2, len)
	register char *s1, *s2;
	register size_t len;
{
	while (len--)
		if (*s1++ != *s2++)
			return (1);
	return (0);
}

int
memlow()
{
	return (freemem <= tune.t_gpgslo);
}

/* takes a numeric char, yields an int */
#define	CTOI(c)		((c) & 0xf)
/* takes an int, yields an int */
#define	TEN_TIMES(n)	(((n) << 3) + ((n) << 1))

/*
 * Returns the integer value of the string of decimal numeric
 * chars beginning at **str.
 * Does no overflow checking.
 * Note: updates *str to point at the last character examined.
 */
int
stoi(str)
	register char	**str;
{
	register char	*p = *str;
	register int	n;
	register int	c;

	for (n = 0; (c = *p) >= '0' && c <= '9'; p++) {
		n = TEN_TIMES(n) + CTOI(c);
	}
	*str = p;
	return (n);
}

/*
 * Simple-minded conversion of a long into a null-terminated character
 * string.  Caller must ensure there's enough space to hold the result.
 */
void
numtos(num, s)
	u_long num;
	char *s;
{
	register int i = 0;
	register u_long mm = 1000000000;
	int t;

	if (num < 10) {
		*s++ = num + '0';
		*s = '\0';
	} else while (mm) {
		t = num / mm;
		if (i || t) {
			i++;
			*s++ = t + '0';
			num -= t * mm;
		}
		mm = mm / 10;
	}
	*s = '\0';
}

int
rlimit(resource, softlimit, hardlimit)
	int resource;
	rlim_t softlimit, hardlimit;
{
	struct proc *p = ttoproc(curthread);

	if (softlimit > hardlimit)
		return (EINVAL);

	if (hardlimit > u.u_rlimit[resource].rlim_max &&
	    !suser(CRED()))
		return (EPERM);

	switch (resource) {
	case RLIMIT_DATA:
		if (softlimit > DSIZE_LIMIT)
			softlimit = DSIZE_LIMIT;
		if (hardlimit > DSIZE_LIMIT)
			hardlimit = DSIZE_LIMIT;
		break;

	case RLIMIT_STACK:
		if (softlimit > SSIZE_LIMIT)
			softlimit = SSIZE_LIMIT;
		if (hardlimit > SSIZE_LIMIT)
			hardlimit = SSIZE_LIMIT;
		break;
	}

	/*
	 * Prevent multiple threads from updating the
	 * rlimit members in a random order.
	 */
	mutex_enter(&p->p_lock);
	u.u_rlimit[resource].rlim_cur = softlimit;
	u.u_rlimit[resource].rlim_max = hardlimit;
	mutex_exit(&p->p_lock);

	return (0);
}

int
min(a, b)
	int a, b;
{

	return (a < b ? a : b);
}

int
max(a, b)
	int a, b;
{

	return (a > b ? a : b);
}

u_int
umin(a, b)
	u_int a, b;
{

	return (a < b ? a : b);
}

u_int
umax(a, b)
	u_int a, b;
{

	return (a > b ? a : b);
}

/*
 * XXX - strictly speaking, the following routines should
 * go in common/ml/string.c or something.
 */

/*
 * Note:  strlen() is implemented in assembly language for performance.
 */

/*
 * Compare strings:  s1>s2: >0  s1==s2: 0  s1<s2: <0
 */
strcmp(s1, s2)
	register char *s1, *s2;
{

	while (*s1 == *s2++)
		if (*s1++ == '\0')
			return (0);
	return (*s1 - *--s2);
}

/*
 * Compare strings (at most n bytes): return *s1-*s2 for the last
 * characters in s1 and s2 which were compared.
 */
int
strncmp(s1, s2, n)
	register char *s1, *s2;
	register size_t n;
{
	if (s1 == s2)
		return (0);
	n++;
	while (--n != 0 && *s1 == *s2++)
		if (*s1++ == '\0')
			return (0);
	return ((n == 0) ? 0 : *s1 - *--s2);
}

/*
 * Return bit position of least significant bit set in mask,
 * starting numbering from 1.
 */
ffs(mask)
	register long mask;
{
	register int i;

	if (mask == 0)
		return (0);
	for (i = 1; i <= NBBY * sizeof (mask); i++) {
		if (mask & 1)
			return (i);
		mask >>= 1;
	}
	return (0);
}

/* Concatenate string s2 to string s1 */
char *
strcat(s1, s2)
	register char *s1;
	char *s2;
{
	char *s = s1;

	while (*s)
		s++;		/* find the end of string s1 */

	strcpy(s, s2);
	return (s1);
}
/*
 * Return the ptr in sp at which the character c first
 * appears; NULL if not found
 */

char *
strchr(sp, c)
register char *sp, c;
{

	while (*sp) {
		if (*sp++ == c)
			return (--sp);
	}
	return (NULL);
}

/*
 * Convert hex string to u_int. Assumes no leading "0x".
 */
u_int
atou(s)
	char *s;
{
	u_int val = 0;
	u_int digit;

	while (*s) {
		if (*s >= '0' && *s <= '9')
			digit = *s++ - '0';
		else if (*s >= 'a' && *s <= 'f')
			digit = *s++ - 'a' + 10;
		else if (*s >= 'A' && *s <= 'F')
			digit = *s++ - 'A' + 10;
		else
			break;
		val = (val * 16) + digit;
	}
	return (val);
}
