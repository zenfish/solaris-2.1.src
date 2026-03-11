
/*
 * EVERYTHING IN HERE SHOULD JUST..., GO AWAY!
 */

#ifdef SYSV
#include <memory.h>

bcmp(s1, s2, n)		
void *s1, *s2;
{
	return(memcmp(s1, s2, n));
}

bcopy(s1, s2, len) 
{ 
    register char *s__s = (char *)(s1); 
    register char *s__d = (char *)(s2);
    register int n__n;
    if ((n__n = len) > 0 && s__s != s__d) {
        if (s__d < s__s || (s__s + n__n) <= s__d) { 
	    memcpy(s__d, s__s, n__n); 
        } else { 
            register char *s__se = s__s + n__n - 1; 
	    register char *s__de = s__d + n__n - 1;
            do
                *s__de-- = *s__se--;
            while (--n__n);
    }}
}

void
bzero(s, n)
void *s;
{
	memset(s, '\0', n);
}


char *
index(s, c)		
{
	return((char *)strchr(s, c));
}

char *
rindex(s, c)		
{
	return((char *)strrchr(s, c));
}

#endif /* SYSV */
