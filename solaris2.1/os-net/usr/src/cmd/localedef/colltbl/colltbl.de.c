#include <stdio.h>
#include <widec.h>
#define Z1	0
#define Z2	0, 0
#define Z3	0, 0, 0

typedef struct s1tomnd {
	const unsigned char *prim;
	const unsigned char *sec;
	}	s1tomnd;

static const s1tomnd s1tomtab[]= {
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, /* char Æ */ (const unsigned char *) "\16\22", (const unsigned char *)"\4\3", 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, /* char ß */ (const unsigned char *) "\40\40", (const unsigned char *)"\2\2", 
	
	Z2, Z2, Z2, Z2, Z2, Z2, /* char æ */ (const unsigned char *) "\16\22", (const unsigned char *)"\2\2", 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, };

typedef struct c1to1nd {
	const unsigned char p;
	const unsigned char s;
	}	c1to1nd;

static const c1to1nd c1to1tab[] = {
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	2, 1, /*char ' ' */
	40, 1, /*char '!' */
	41, 1, /*char '"' */
	42, 1, /*char '#' */
	43, 1, /*char '$' */
	44, 1, /*char '%' */
	45, 1, /*char '&' */
	46, 1, /*char ''' */
	47, 1, /*char '(' */
	48, 1, /*char ')' */
	49, 1, /*char '*' */
	50, 1, /*char '+' */
	51, 1, /*char ',' */
	52, 1, /*char '-' */
	3, 1, /*char '.' */
	53, 1, /*char '/' */
	
	4, 1, /*char '0' */
	5, 1, /*char '1' */
	6, 1, /*char '2' */
	7, 1, /*char '3' */
	8, 1, /*char '4' */
	9, 1, /*char '5' */
	10, 1, /*char '6' */
	11, 1, /*char '7' */
	12, 1, /*char '8' */
	13, 1, /*char '9' */
	Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, 14, 4, /*char 'A' */
	15, 3, /*char 'B' */
	16, 3, /*char 'C' */
	17, 3, /*char 'D' */
	18, 3, /*char 'E' */
	19, 3, /*char 'F' */
	20, 3, /*char 'G' */
	21, 3, /*char 'H' */
	22, 3, /*char 'I' */
	23, 3, /*char 'J' */
	24, 3, /*char 'K' */
	25, 3, /*char 'L' */
	26, 3, /*char 'M' */
	27, 3, /*char 'N' */
	28, 4, /*char 'O' */
	
	29, 3, /*char 'P' */
	30, 3, /*char 'Q' */
	31, 3, /*char 'R' */
	32, 3, /*char 'S' */
	33, 3, /*char 'T' */
	34, 4, /*char 'U' */
	35, 3, /*char 'V' */
	36, 3, /*char 'W' */
	37, 3, /*char 'X' */
	38, 3, /*char 'Y' */
	39, 3, /*char 'Z' */
	Z2, Z2, Z2, Z2, Z2, 
	Z2, 14, 2, /*char 'a' */
	15, 2, /*char 'b' */
	16, 2, /*char 'c' */
	17, 2, /*char 'd' */
	18, 2, /*char 'e' */
	19, 2, /*char 'f' */
	20, 2, /*char 'g' */
	21, 2, /*char 'h' */
	22, 2, /*char 'i' */
	23, 2, /*char 'j' */
	24, 2, /*char 'k' */
	25, 2, /*char 'l' */
	26, 2, /*char 'm' */
	27, 2, /*char 'n' */
	28, 2, /*char 'o' */
	
	29, 2, /*char 'p' */
	30, 2, /*char 'q' */
	31, 2, /*char 'r' */
	32, 2, /*char 's' */
	33, 2, /*char 't' */
	34, 2, /*char 'u' */
	35, 2, /*char 'v' */
	36, 2, /*char 'w' */
	37, 2, /*char 'x' */
	38, 2, /*char 'y' */
	39, 2, /*char 'z' */
	Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, 14, 5, /*char 'Ä' */
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, 28, 5, /*char 'Ö' */
	Z2, Z2, Z2, Z2, Z2, 34, 5, /*char 'Ü' */
	Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, 14, 3, /*char 'ä' */
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	Z2, Z2, Z2, Z2, Z2, Z2, 28, 3, /*char 'ö' */
	Z2, Z2, Z2, Z2, Z2, 34, 3, /*char 'ü' */
	Z2, Z2, Z2, };

int	_strcoll_(const char *s1, const char *s2)

{
int	prim1 = 0;
int	prim2 = 0;
unsigned int	ui;
int		i;
char c;
static const unsigned char *nullstr = (unsigned char *) "";
const char *c2;
const unsigned char *svs1 = nullstr;
const unsigned char *svs2 = nullstr;
const unsigned char *ss1;
const unsigned char *ss2;
int	sec1	= 0;
int	sec2	= 0;
int	secdiff = 0;

L0:   	if (*s1 == 0) {
		prim1 = 0;
		goto s2lab;
		}

	/* check for substitution strings */
L1:   	ui = (unsigned char ) *s1;
	if (s1tomtab[ui].prim) { /* try 1-to-m substitution */
		s1 = s1 + 1;
		svs1 = s1tomtab[ui].prim;
		if (*svs1) {
			prim1 = 0;
			ss1 = s1tomtab[ui].sec;
			goto s2lab;
			}
		else {
			goto L0;
			}
		}
	if (c1to1tab[ui].p) { 	/*finally, 1-to-1 collation element */
		s1++;
		prim1 = c1to1tab[ui].p;
		sec1 = c1to1tab[ui].s;
		goto s2lab;
		}
	s1++;
	goto L0;

/*	When we reach this point, there must be some primary weight
 *		stored in prim1 or svs1, 
 *	or s1 is exhausted.
 *	
 *	The following block is to find the primary weight from s2
 */
	
s2lab:
	if (*svs2)	/* svs2 holds some non-zero primary weights */
		goto compare1;
L3:   	if (*s2 == 0) {		/* s2 is exausted */
		if (prim1 || *svs1) 
			return 1;
	 	else /* prims of s1 and s2 are exausted */
			return secdiff;
		}


	/* check for substitution strings */
   	ui = (unsigned char ) *s2;
	if (s1tomtab[ui].prim) { /* try 1-to-m substitution */
		s2 = s2 + 1;
		svs2 = s1tomtab[ui].prim;
		if (*svs2) {
			ss2 = s1tomtab[ui].sec;
			goto compare1;
			}
		else {
			goto L3;
			}
		}
	if (c1to1tab[ui].p) { 	/*finally, 1-to-1 collation element */
		prim2 = c1to1tab[ui].p;
		sec2 = c1to1tab[ui].s;
		s2++;
		goto compare2;
		}
	s2++;
	goto L3;
compare1:	/* s2 is the secondary weights of a subst string */
   if (prim1) {
	if (prim1 != *svs2)
		return (prim1 - *svs2);	/* game over */
	if (!secdiff)
		secdiff = (sec1 - *ss2++);
	
	svs2++;
	goto L0;
	}
   else {
	if (*svs1) {
	   	for (; *svs1 && *svs2; svs1++, svs2++) 
		   if (*svs1 != *svs2)
			return (*svs1 - *svs2);
	   	if (!secdiff)
		   for (; *ss1 && *ss2; ss1++, ss2++)
			if (*ss1 != *ss2) {
				secdiff = *ss1 - *ss2;
				break;
				}
	  	if (*svs1) 		/* svs2 is exausted */
		   goto L3;
		/* else (!*svs1) */	/* svs1 is exausted */
		goto L0;		
	 	}
	else	/* prim1==0 && *svs1== 0 */
		return (-1);
	}
	

compare2:
   if (prim1) {
	if (prim1 != prim2)
		return (prim1 - prim2);
	if (!secdiff)
		secdiff = sec1 - sec2;
	goto L0;
	}
   else {
	if (*svs1 != prim2)
		return (*svs1 - prim2);
	if (!secdiff)
		secdiff = *ss1++ - sec2; 
	svs1++;
	if (*svs1)	
		goto L3;  
	goto L0; /* get primary weights from s1 */
	}
}

size_t _strxfrm_(char *sout, const char *sin, size_t n)


{
int	i,  len = 0;
unsigned int ui;
char	c;
const char	*c2;
char	*sptr, *secstr;
	if (sout== NULL)  /* return length only */
		n = 0;
   secstr=sptr = sout + n - 1;
L0:   for (; *sin; ) {
	ui=(unsigned char) *sin;
	if (s1tomtab[ui].prim)	{ /* try 1-to-m substitution */
		sin++;
		for (c2=(char *) s1tomtab[ui].prim; *c2; ) 
				if (len++ < n)
					*sout++ = *c2++;
				else 
					for (c2++; *c2; c2++, len++);
		for (c2=(char *) s1tomtab[ui].sec; *c2; ) {
			if (*c2 == 1) { /* 1 is a magic number */
					c2++;
					continue;
					}
				if (len++ < n)
					*secstr-- = *c2++;
				else
					for (c2++; *c2; c2++)
						if (*c2 != 1)
							len++;
				}
		goto L0;
		}
   	if (c1to1tab[ui].p) {	/*finally, 1-to-1 collation element */
		if (len++ < n)
			*sout++ = c1to1tab[ui].p;
		if (c = c1to1tab[ui].s) {
			if (c != 1) {
			   if (len++ < n)
				*secstr-- = c;
			   }
			}
			
		}
  	 sin++;
   	}
	
	if (sout) {	/* reverse secondary string */
		*secstr = 0;
		for (i = sptr - secstr; i >= 0; i--) 
			if (sout < secstr)
				*sout++ = *sptr--;
			else {
				c = *sout;
				*sout++ = *sptr;
				*sptr-- = c;
				i--;
				}
		}
	return len;
} 

int	_wscoll_(const wchar_t *s1, const wchar_t *s2)

{
int	prim1 = 0;
int	prim2 = 0;
unsigned int	ui;
int		i, j;
char c;
static const unsigned char	*nullstr = (unsigned char *) "";
const wchar_t *c2;
const unsigned char *svs1 = nullstr;
const unsigned char *svs2 = nullstr;
const unsigned char *ss1;
const unsigned char *ss2;
int	sec1	= 0;
int	sec2	= 0;
int	secdiff = 0;

L0:   	if (*s1 == 0) {
		prim1 = 0;
		goto s2lab;
		}

	/* check for substitution strings */
L1:   	ui = *s1;
	if (ui & WCHAR_CS1) {
		if ((ui & WCHAR_CSMASK) != WCHAR_CS1) {
			s1++;
			goto L0;
			}
		ui = (ui & 0x7f) | 0x80;  /* convert to EUC char */
		}
	if (s1tomtab[ui].prim) { /* try 1-to-m substitution */
		s1 = s1 + 1;
		svs1 = s1tomtab[ui].prim;
		if (*svs1) {
			prim1 = 0;
			ss1 = s1tomtab[ui].sec;
			goto s2lab;
			}
		else {
			goto L0;
			}
		}
	if (c1to1tab[ui].p) { 	/*finally, 1-to-1 collation element */
		s1++;
		prim1 = c1to1tab[ui].p;
		sec1 = c1to1tab[ui].s;
		goto s2lab;
		}
	s1++;
	goto L0;

/*	When we reach this point, there must be some primary weight
 *		stored in prim1 or svs1, 
 *	or s1 is exhausted.
 *	
 *	The following block is to find the primary weight from s2
 */
	
s2lab:
	if (*svs2)	/* svs2 holds some non-zero primary weights */
		goto compare1;
L3:   	if (*s2 == 0) {		/* s2 is exausted */
		if (prim1 || *svs1) 
			return 1;
	 	else /* prims of s1 and s2 are exausted */
			return secdiff;
		}
   	ui = *s2;
	if (ui & WCHAR_CS1) {
		if ((ui & WCHAR_CSMASK) != WCHAR_CS1) {
			s2++;
			goto L3;
			}
		ui = (ui & 0x7f) | 0x80;  /* convert to EUC char */
		}
	if (s1tomtab[ui].prim) { /* try 1-to-m substitution */
		s2 = s2 + 1;
		svs2 = s1tomtab[ui].prim;
		if (*svs2) {
			ss2 = s1tomtab[ui].sec;
			goto compare1;
			}
		else {
			goto L3;
			}
		}
	if (c1to1tab[ui].p) { 	/*finally, 1-to-1 collation element */
		prim2 = c1to1tab[ui].p;
		sec2 = c1to1tab[ui].s;
		s2++;
		goto compare2;
		}
	s2++;
	goto L3;
compare1:	/* s2 is the secondary weights of a subst string */
   if (prim1) {
	if (prim1 != *svs2)
		return (prim1 - *svs2);	/* game over */
	if (!secdiff)
		secdiff = (sec1 - *ss2++);
	
	svs2++;
	goto L0;
	}
   else {
	if (*svs1) {
	   	for (; *svs1 && *svs2; svs1++, svs2++) 
		   if (*svs1 != *svs2)
			return (*svs1 - *svs2);
	   	if (!secdiff)
		   for (; *ss1 && *ss2; ss1++, ss2++)
			if (*ss1 != *ss2) {
				secdiff = *ss1 - *ss2;
				break;
				}
	  	if (*svs1) 		/* svs2 is exausted */
		   goto L3;
		/* else (!*svs1) */	/* svs1 is exausted */
		goto L0;		
	 	}
	else	/* prim1==0 && *svs1== 0 */
		return (-1);
	}
	

compare2:
   if (prim1) {
	if (prim1 != prim2)
		return (prim1 - prim2);
	if (!secdiff)
		secdiff = sec1 - sec2;
	goto L0;
	}
   else {
	if (*svs1 != prim2)
		return (*svs1 - prim2);
	if (!secdiff)
		secdiff = *ss1++ - sec2; 
	svs1++;
	if (*svs1)	
		goto L3;  
	goto L0; /* get primary weights from s1 */
	}
}

size_t _wsxfrm_(wchar_t *sout, const wchar_t *sin, size_t n)


{ int	i,  len = 0;
unsigned int ui;
char	c;
const wchar_t	*c2; wchar_t j;
const unsigned char	*uc;
const char	*c3;
wchar_t	*sptr, *secstr;
	if (sout== NULL)  /* return length only */
		n = 0;
   secstr=sptr = sout + n - 1;
L0:   for (; *sin; ) {
	ui = *sin;
	if (ui & WCHAR_CS1) {
		if ((ui & WCHAR_CSMASK) != WCHAR_CS1) {
			sin++;
			continue;
			}
		ui = (ui & 0x7f) | 0x80;  /* convert to EUC char */
		}
	if (s1tomtab[ui].prim)	{ /* try 1-to-m substitution */
		sin++;
		for (uc=s1tomtab[ui].prim; *uc; ) 
				if (len++ < n) {
					*sout++ = *uc++; }
				else 
					for (uc++; *uc; uc++, len++);
		for (uc=s1tomtab[ui].sec; *uc; ) {
			if (*uc == 1) { /* 1 is a magic number */
					uc++;
					continue;
					}
				if (len++ < n) {
					   *secstr-- = *uc++; }
				else
					for (uc++; *uc; uc++)
						if (*uc != 1)
							len++;
				}
		goto L0;
		}
   	if (c = c1to1tab[ui].p) { 
		if (len++ < n) {
				*sout++ = c; }
		if (c = c1to1tab[ui].s) {
			if (c != 1) {
			   if (len++ < n) {
					*secstr-- = c; }
			   }
			}
			
		}
  	 sin++;
   	}
	
	if (sout) {	/* reverse secondary string */
		*secstr = 0;
		for (i = sptr - secstr; i >= 0; i--) 
			if (sout < secstr)
				*sout++ = *sptr--;
			else {
				c = *sout;
				*sout++ = *sptr;
				*sptr-- = c;
				i--;
				}
		}
	return len;
} 

