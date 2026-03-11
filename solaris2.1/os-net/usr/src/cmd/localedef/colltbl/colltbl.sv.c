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
	Z2, Z2, Z2, Z2, Z2, Z2, /* char Æ */ (const unsigned char *) "\16\22", (const unsigned char *)"\2\2", 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	/* char Ð */ (const unsigned char *) "\21", (const unsigned char *)"\2", 
	Z2, Z2, Z2, Z2, /* char Õ */ (const unsigned char *) "\45\21\12", (const unsigned char *)"\3\2\1", 
	Z2, Z2, /* char Ø */ (const unsigned char *) "\45\21\12", (const unsigned char *)"\3\2\1", 
	Z2, Z2, Z2, /* char Ü */ (const unsigned char *) "\46", (const unsigned char *)"\2", 
	Z2, /* char Þ */ (const unsigned char *) "\41\25", (const unsigned char *)"\2\2", 
	/* char ß */ (const unsigned char *) "\40\40", (const unsigned char *)"\3\3", 
	
	Z2, Z2, Z2, Z2, Z2, Z2, /* char æ */ (const unsigned char *) "\16\22", (const unsigned char *)"\3\3", 
	Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, Z2, 
	/* char ð */ (const unsigned char *) "\21", (const unsigned char *)"\3", 
	Z2, Z2, Z2, Z2, /* char õ */ (const unsigned char *) "\45\23\12", (const unsigned char *)"\3\2\1", 
	Z2, Z2, /* char ø */ (const unsigned char *) "\45\23\12", (const unsigned char *)"\3\2\1", 
	Z2, Z2, Z2, /* char ü */ (const unsigned char *) "\46", (const unsigned char *)"\3", 
	Z2, /* char þ */ (const unsigned char *) "\41\25", (const unsigned char *)"\3\3", 
	Z2, };

typedef struct c2to1nd {
	const char c;
	const unsigned char p;
	const unsigned char s;
	}	c2to1nd;

static const c2to1nd c2to1tab[] = {
	Z3,	/* dummy */
	'	', 56, 1,
	Z3,	/* dummy */
	};

typedef struct c1to1nd {
	const int index;
	const unsigned char p;
	const unsigned char s;
	}	c1to1nd;

static const c1to1nd c1to1tab[] = {
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,2, 1, /*char ' ' */
	0,43, 1, /*char '!' */
	0,44, 1, /*char '"' */
	0,45, 1, /*char '#' */
	0,46, 1, /*char '$' */
	0,47, 1, /*char '%' */
	0,48, 1, /*char '&' */
	0,49, 1, /*char ''' */
	0,50, 1, /*char '(' */
	0,51, 1, /*char ')' */
	0,52, 1, /*char '*' */
	0,53, 1, /*char '+' */
	0,54, 1, /*char ',' */
	0,55, 1, /*char '-' */
	0,3, 1, /*char '.' */
	1,Z2, 
	0,4, 1, /*char '0' */
	0,5, 1, /*char '1' */
	0,6, 1, /*char '2' */
	0,7, 1, /*char '3' */
	0,8, 1, /*char '4' */
	0,9, 1, /*char '5' */
	0,10, 1, /*char '6' */
	0,11, 1, /*char '7' */
	0,12, 1, /*char '8' */
	0,13, 1, /*char '9' */
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,14, 2, /*char 'A' */
	0,15, 2, /*char 'B' */
	0,16, 2, /*char 'C' */
	0,17, 2, /*char 'D' */
	0,18, 2, /*char 'E' */
	0,19, 2, /*char 'F' */
	0,20, 2, /*char 'G' */
	0,21, 2, /*char 'H' */
	0,22, 2, /*char 'I' */
	0,23, 2, /*char 'J' */
	0,24, 2, /*char 'K' */
	0,25, 2, /*char 'L' */
	0,26, 2, /*char 'M' */
	0,27, 2, /*char 'N' */
	0,28, 2, /*char 'O' */
	
	0,29, 2, /*char 'P' */
	0,30, 2, /*char 'Q' */
	0,31, 2, /*char 'R' */
	0,32, 2, /*char 'S' */
	0,33, 2, /*char 'T' */
	0,34, 2, /*char 'U' */
	0,35, 2, /*char 'V' */
	0,36, 2, /*char 'W' */
	0,37, 2, /*char 'X' */
	0,38, 2, /*char 'Y' */
	0,39, 2, /*char 'Z' */
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,14, 3, /*char 'a' */
	0,15, 3, /*char 'b' */
	0,16, 3, /*char 'c' */
	0,17, 3, /*char 'd' */
	0,18, 3, /*char 'e' */
	0,19, 3, /*char 'f' */
	0,20, 3, /*char 'g' */
	0,21, 3, /*char 'h' */
	0,22, 3, /*char 'i' */
	0,23, 3, /*char 'j' */
	0,24, 3, /*char 'k' */
	0,25, 3, /*char 'l' */
	0,26, 3, /*char 'm' */
	0,27, 3, /*char 'n' */
	0,28, 3, /*char 'o' */
	
	0,29, 3, /*char 'p' */
	0,30, 3, /*char 'q' */
	0,31, 3, /*char 'r' */
	0,32, 3, /*char 's' */
	0,33, 3, /*char 't' */
	0,34, 3, /*char 'u' */
	0,35, 3, /*char 'v' */
	0,36, 3, /*char 'w' */
	0,37, 3, /*char 'x' */
	0,38, 3, /*char 'y' */
	0,39, 3, /*char 'z' */
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,41, 2, /*char 'Ä' */
	0,40, 2, /*char 'Å' */
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,42, 2, /*char 'Ö' */
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,41, 3, /*char 'ä' */
	0,40, 3, /*char 'å' */
	0,Z2, 0,Z2, 0,Z2, 0,18, 4, /*char 'é' */
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,42, 3, /*char 'ö' */
	0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, 0,Z2, };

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
	if (c1to1tab[ui].index) { /* try 2-to-1 collation */
	for(i=c1to1tab[ui].index, c=*(s1+1); c2to1tab[i].c ; i++)
			if (c2to1tab[i].c == c)  { /*matched */
				s1 += 2;
				prim1 = c2to1tab[i].p;
				sec1 = c2to1tab[i].s;
				goto s2lab;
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
	if (c1to1tab[ui].index) { /* try 2-to-1 collation */
	for(i=c1to1tab[ui].index, c=*(s2+1); c2to1tab[i].c ; i++)
			if (c2to1tab[i].c == c)  { /*matched */
				s2 += 2;
				prim2 = c2to1tab[i].p;
				sec2 = c2to1tab[i].s;
				goto compare2;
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
   	if (c1to1tab[ui].index) { /* try 2-to-1 collation */
	 for (i=c1to1tab[ui].index, c=*(sin+1); c2to1tab[i].c ; i++) 
	  	if (c2to1tab[i].c == c) { /* matched */
			if (len++ < n)
				*sout++ = c2to1tab[i].p;
			if (c = c2to1tab[i].s)	{
				if (c!= 1) {
					if (len++ < n)
						*secstr-- = c;
					}
				}
			sin += 2;
			goto L0;
			}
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
	if (c1to1tab[ui].index) { /* try 2-to-1 collation */
	   	j=*(s1+1);
	   	if (j & WCHAR_CS1) {
			if ((j & WCHAR_CSMASK) != WCHAR_CS1)
					goto C11S1;
				else
					c = (j & 0x7f) | 0x80;
				}
	   	else 
			c= (char) j;
		for(i=c1to1tab[ui].index; c2to1tab[i].c ; i++)
			if (c2to1tab[i].c == c)  { /*matched */
				s1 += 2;
				prim1 = c2to1tab[i].p;
				sec1 = c2to1tab[i].s;
				goto s2lab;
				}
		}
C11S1:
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
	if (c1to1tab[ui].index) { /* try 2-to-1 collation */
	   	j=*(s2+1);
	   	if (j & WCHAR_CS1) {
			if ((j & WCHAR_CSMASK) != WCHAR_CS1)
					goto C11S2;
				else
					c = (j & 0x7f) | 0x80;
				}
	   	else 
			c= (char) j;
	for(i=c1to1tab[ui].index, c=*(s2+1); c2to1tab[i].c ; i++)
			if (c2to1tab[i].c == c)  { /*matched */
				s2 += 2;
				prim2 = c2to1tab[i].p;
				sec2 = c2to1tab[i].s;
				goto compare2;
				}
		}
C11S2:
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
   	if (c1to1tab[ui].index) { /* try 2-to-1 collation */
	   j=*(sin+1);
	   if (j & WCHAR_CS1) {
			if ((j & WCHAR_CSMASK) != WCHAR_CS1)
					goto L2;
				else
					c = (j & 0x7f) | 0x80;
				}
	   else 
		c= (char) j;
	   for (i=c1to1tab[ui].index; c2to1tab[i].c ; i++) 
	  	if (c2to1tab[i].c == c) { /* matched */
			if (len++ < n) {
				*sout++ = c2to1tab[i].p; }
			if (c = c2to1tab[i].s)	{
				if (c!= 1) {
					if (len++ < n) {
						*secstr-- = c; }
					}
				}
			sin += 2;
			goto L0;
			}
	   }
L2:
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

