#ident	"@(#)subr_xxx.c	1.3	92/07/14 SMI" /* from SunOS 4.1 */ 

#include <sys/types.h>

char *
strcat(s1, s2)
register char *s1;
register const char *s2;
{
        char *os1 = s1;

        while(*s1++)
                ;   
        --s1;
        while(*s1++ = *s2++)
                ;
        return(os1);
}

char *
strcpy(s1, s2)
        register char *s1, *s2;
{
        register char *os1;

        os1 = s1;
        while (*s1++ = *s2++)
                ;
        return (os1);
}

strncmp(s1, s2, n)
        register char *s1, *s2;
        register int n;
{

        while (--n >= 0 && *s1 == *s2++)
                if (*s1++ == '\0')
                        return (0);
        return (n<0 ? 0 : *s1 - *--s2);
}

/*
 * Copy s2 to s1, truncating or null-padding to always 
 * copy n bytes.  Return s1.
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
        return os1;
}

bcmp(s1, s2, len)
	register char *s1, *s2;
	register int len;
{

	while (len--)
		if (*s1++ != *s2++)
			return (1);
	return (0);
}


/*
 * Return the ptr in sp at which the character c last
 * appears; NULL if not found
 */
 
char *
strrchr(sp, c)
register char *sp, c;
{
        register char *r;
 
        r = '\0';
        do {
                if (*sp == c)
                        r = sp;
        } while (*sp++);
        return (r);
}

/*
 * Return the ptr in sp at which the character c first appears;
 * NULL if not found
 */
char *
strchr(sp, c)
register const char *sp;
register int c;
{
        do {
                if (*sp == (char) c)
                        return ((char *)sp);
        } while (*sp++);
        return (0);
}



/*
 * Parses:
 *
 *      <string> -> {[a-z][A-Z][0-9][._-,:+%]}*
 *
 * Terminates the output string with a zero byte.
 * Returns: pointer to the next character after the end of
 * the string, or -1 if there is no valid character in the
 * string.
 */
char    *
string(str, dest)
        char    *str;
        char    *dest;
{
        char    *p, *p1;


        for (p = str; *p == ' '; p++);

        for (p1 = dest; *p; p++, p1++)  {
                if ((*p >= 'a') && (*p <= 'z'))
                        *p1 = *p;
                else if ((*p >= 'A') && (*p <= 'Z'))
                        *p1 = *p;
                else if ((*p >= '0') && (*p <= '9'))
                        *p1 = *p;
                else if ((*p == '.') || (*p == '_') || (*p == '-') ||
                         (*p == ',') || (*p == ':') || (*p == '+') ||
                         (*p == '%') || (*p == '*') || (*p == '/'))
                                *p1 = *p;
                else
                        break;
        }

        if (p1 == dest)         {        /* No valid characters. */
#ifdef DEBUG
                printf("string: no valid characters p 0x%x p1 0x%x\n", p, p1);
#endif /* DEBUG */
                *p1 = '\0';
                return((char *)-1);
        }

        *p1 = '\0';

        return(p);      /* Next character after string */
}

