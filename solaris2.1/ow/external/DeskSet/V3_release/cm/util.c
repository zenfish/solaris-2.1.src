#ifndef lint
static  char sccsid[] = "@(#)util.c 2.14 92/05/11 Copyr 1991 Sun Microsystems, Inc.";
#endif

/* util.c */

#include <stdio.h>
#include <pwd.h>
#include <time.h>
#include <ctype.h>
#include <sys/types.h>
#include <limits.h>
#ifdef SVR4
#include <netdb.h>
#include <sys/utsname.h> /* SYS_NMLN */
#include <sys/systeminfo.h>
#else
#include <sys/dir.h>
#endif "SVR4"
#include <sys/param.h>
#include <sys/stat.h>
#include "util.h"
#include "token.h"

#ifdef SVR4
extern int sprintf(char *, const char *, ...); 
#else 
extern char *sprintf();         /* LINT */
#endif SVR4

/*--------------------------------------------------------------------------
 * THE FOLLOWING STRING FUNCTION redefinitions are a HACK !
 * 
 * The cm code should be changed so that
 *   a) the redefined functions use the same headers as in <string.h>
 *   b) no redefinition of these library function is necessary
 *
 * The cm definitions use different function headers than in <string.h>
 * Prefixing the functions will get rid of the resulting compiler error.
 * Now cm functions will use the cm_ string functions, but library functions, 
 * e.g. fprintf, will use strlen etc. which leads to core dumps. 
 * As part of the bootstrapping process, I am including the below redefinitions
 * of the system functions. This should be fixed later.
 * [vmh - 5/31/90]
 *--------------------------------------------------------------------------*/
extern char *
strcpy(s1, s2)
	char * s1;
#ifdef SVR4
        const char * s2;
#else
	char * s2;
#endif "SVR4"
{
	return(cm_strcpy(s1,s2));
}

extern size_t
strlen(s)
#ifdef SVR4 
	const char * s;
#else
	char *s;
#endif "SVR4"
{
        return((size_t)cm_strlen(s));
}


extern char *
strdup(s)
#ifdef SVR4  
	const char *s;
#else 
        char *s;
#endif "SVR4" 
{
	return(cm_strdup(s));
}

extern char *
strcat(s1,s2)
	char *s1;
#ifdef SVR4  
	const char *s2;
#else 
	char *s2;
#endif "SVR4"
{
	return(cm_strcat(s1,s2));
}
/*--------------------------------------------------------------------------*/

extern char *
cm_strcpy(s1, s2)
        register char *s1, *s2;
{
        register char *os1;

	if (s1==NULL || s2==NULL) return(NULL);
        os1 = s1;
        while (*s1++ = *s2++);
        return (os1);
}

extern int 
cm_strlen(s)
        register char *s;
{
        register int n;
 
	if (s==NULL) return(0);
        n = 0;
        while (*s++)
                n++;
        return (n);
}

extern char *
cm_strdup (s1)
        char *s1;
{
	char *s2;
	if (s1==NULL) return(NULL);
        s2 = (char *) ckalloc ((unsigned)cm_strlen(s1)+1);
	return ((s2==NULL)? NULL: (char *)cm_strcpy(s2, s1));
}

extern char *
cm_strcat(s1, s2)
        char *s1, *s2;
{
        char *os1;

	if (s1==NULL || s2==NULL) return(s1);
        os1 = s1;
        while (*s1++)
                ;    
        --s1;
        while (*s1++ = *s2++);
        return (os1);

}

extern char *
substr(str, m, n)
        char *str; int m, n;
{
        int l, i;
        char *substring;
 
        if (str==NULL) return((char *)NULL);
        l = cm_strlen(str);
        if (m > l) return((char *)NULL);/* m out of range */
        if ((n+m > l) || (n == 0)) {    /* n too big, or omitted */
                substring = (char *) cm_strdup(str);
        }
        else {
                substring = (char *) ckalloc((unsigned)n+1);
                for (i=0; i <= n; i++) {
                        substring[i]=str[m];
                        m++;
                }
                substring[i]=NULL;
        }
        return(substring);
}

/*      transform string patterns of \\ into \
        \n into carriage returns and
	\" into "	*/

extern char *
str_to_cr(s)
        char *s;
{
        int i, j, k;
        char *newstr;

        if (s==NULL) return(NULL);
        i = cm_strlen(s);

        newstr= (char *) ckalloc((unsigned)i + 1);
        k = 0;
        for (j=0; j<i; j++) {
                if (s[j]=='\\') {
                        if (s[j+1]=='n') {
                                newstr[k] = '\n';
                                j++;
                        }
                        else if (s[j+1]=='\\') {
                                newstr[k] = '\\';
                                j++;
                        }
			else if (s[j+1]=='\"') {
				newstr[k] = '\"';
				j++;
			}
                        else {
                                newstr[k] = s[j];
                        }
                }
                else {
                        newstr[k] = s[j];
                }
                k++;
        }
        newstr[k] = NULL;
        return(newstr);
}

/*      transform string patterns of \ into \\
        carriage returns into \n, and
	" into \"	*/

extern char *
cr_to_str(s)
	char *s;
{
	int i, j, k;
	char *newstr;

        if (s==NULL) return(NULL);
	i = cm_strlen(s);

	newstr = (char *) ckalloc((unsigned)((2 * i) + 1));
	k = 0;
	for (j=0; j<i; j++) {
		if (s[j]=='\n') {
			newstr[k] = '\\';
			newstr[k+1] = 'n';
			k+=2;
		}
		else if (s[j]=='\\') {
			newstr[k] = '\\';
			newstr[k+1] = '\\';
			k+=2;
		}
		else if (s[j]=='\"') {
			newstr[k] = '\\';
			newstr[k+1] = '\"';
			k+=2;
		}
		else {
			newstr[k] = s[j];
			k++;
		}
	}
	newstr[k] = NULL;
	return(newstr);
}

extern void
blank_buffer(b)
	char *b;
{
	int i, l;

	if (b==NULL) return;
	l = cm_strlen(b);
	for (i=0; i<=l; i++) {
		b[i] = ' ';
	}
	b[0]=NULL;
}	

extern int
check_automounter()
{
	char hostname[MAXHOSTNAMELEN];
	char testpath[MAXPATHLEN];

	struct stat sbuf1, sbuf2;

#ifdef SVR4
	(void) sysinfo(SI_HOSTNAME, hostname, MAXHOSTNAMELEN);
#else
	(void) gethostname(hostname, MAXHOSTNAMELEN);
#endif "SVR4"
	if (!hostname[0]) return (0);
	(void) sprintf(testpath, "/net/%s/tmp", hostname);

	/* test for existence of /tmp.  stat the testpath,
	   if the automounter is running, it will mount it.
	   then, test for inode equivalence; if they're
	   equivalent, the files are the same and the last
	   was successfully mounted.				*/

	if ((stat("/tmp", &sbuf1)==-1) || (stat(testpath, &sbuf2)==-1))
		return(0);
	return(sbuf1.st_ino == sbuf2.st_ino);
}

#if 0
#ifndef SVR4
int sys_nerr;
char *sys_errlist[];
#endif "SVR4"
#endif

/* ARGSUSED */
void
sys_err_func(error)
	int error;
{}

/* VARARGS1 */
extern void
syserr(msg, a1, a2, a3)
	char *msg;
{
	/* Taken from Unix World, July 1989, p. 66 */
	int saveerr;
#if 0
	extern char *progname;
#endif
	extern int errno;
	extern int sys_nerr;
	extern char *sys_errlist[];

	/* save the error number so fprintf doesn't step on it */
	saveerr = errno;

#if 0
	/* print the name of the program giving the message */
	if (progname != NULL)
		(void) fprintf(stderr, "%s: ", progname);
#endif

	/* print the actual message itself */
	(void) fprintf(stderr, msg, a1, a2, a3);

	/* print the error, if any */
	if (saveerr != 0) {
		if (saveerr < 0 || saveerr > sys_nerr) 
			(void) fprintf(stderr, ":Unknown error %d", saveerr);
		else 
			(void) fprintf(stderr, ":%s", sys_errlist[saveerr]);
	}

	/* thow a newline on the end */
	(void) fprintf(stderr, "\n");

	/* if the user has a recovery routine, call it */
	if (sys_err_func != (void(*)())NULL)
		(*sys_err_func)(saveerr);

	/* exit with an error */
	if (saveerr==0)
		saveerr = -1;
	exit(saveerr);
}


/* ARGSUSED */
void 
out_of_memory(size)
	unsigned int size;
{}

/*	Wrapper around standard storage allocation, to localize errors.
	Taken from Unix World, July 1989, p. 66				*/
extern char *
ckalloc(size)
	unsigned int size;
{
	extern char *calloc();
	register char *p;

	/* try to get the memory */
	p = (char *)calloc(1, size);

	/* if it worked, return the memory directly */
	if (p != NULL) return(p);

	/* call a user function, if present */
	if (out_of_memory != (void (*)())NULL) {

		(*out_of_memory)(size);

		/* if it returns, try allocation again */
		p = (char *)calloc(1, size);

		/* see if it worked the second time */
		if (p != NULL) return(p);
	}

	/* no recovery available */
	syserr("ckalloc: cannot allocate %d bytes", size);
	return((char *)NULL);
}

	
extern void
print_tick(t)
        long t;
{
        char *a;
 
        a = ctime(&t);
        (void) fprintf (stderr, "%d %s\n", t, a);
}

char *
str_to_name(s)
        char *s;
{
        char *str;
        Token h;
        Standard_filter state[2];
 
        if (s==NULL) return(NULL);
        h = (Token) string_to_handle(s, 0);
        str = filtered(h, state, login_filter, white_space);
	destroy_handle(h);
	h=NULL;
        return(str);
}
 
char *
str_to_host(s)
        char *s;
{
        char *str;
        Token h;
        Standard_filter state[2];
 
        if (s==NULL) return(NULL);
        h = (Token) string_to_handle(s, 0);
        str = filtered(h, state, login_filter, white_space);
	if (str != NULL) {
		free(str);
		str=NULL;
	}
        str = filtered(h, state, line_filter, white_space);
	destroy_handle(h);
	h=NULL;
        return(str);
}

int
min(i1, i2)
	int i1, i2;
{
	if (i1 > i2) return(i2);
	if (i1 < i2) return(i1);
	return(i1);
}

int
max(i1, i2)
	int i1, i2;
{
	if (i1 > i2) return(i1);
	if (i1 < i2) return(i2);
	return(i1);
}
	
void
lowercase(s)
	char *s;
{
	int i, l;

	if (s==NULL) return;
	l = cm_strlen(s);
	for(i=0; i<=l; i++) {
		s[i] = isupper((unsigned char)s[i]) ? tolower((unsigned char)s[i]) : s[i];
	}
}
	
extern Lines *
text_to_lines(s, n)
        char *s; int n;
{
        int i=0;
        Token h=NULL;
        Standard_filter state[2];
        Lines *p=NULL, *q=NULL, **list=NULL;
        char *l=NULL;
 
        if (s==NULL || !s[0]) return(NULL);
        h = (Token) string_to_handle(s, 0);
        list = &q;
        l = filtered(h, state, line_filter, nothing);
        while (l != NULL && i < n) {
                p = *list = (Lines *) ckalloc(sizeof (Lines));
                p->s = l;
                p->next = NULL;
                list = &p->next;
                i++;
		if (i < n)
			l = filtered(h, state, line_filter, nothing);
        }
        if (list != NULL) *list=NULL;
        destroy_handle(h);
        h=NULL;
        return(q);
}
 
extern void
destroy_lines(l)
        Lines *l;
{
        Lines *p = l;
        while (l != NULL) {
                free(l->s); l->s=NULL;
                p = l;
                l = l->next;
                free((char *)p); p=NULL;
        }
}
extern Boolean
has_whitespace(str)
	char	*str;
{
	while (str != NULL &&  *str != '\0' && *str != ' ')
		str++;
	if (str != NULL && *str == ' ')
		return true;
	return false;
}

/* I18N related routine
 * Parameter:  A pointer to a multibyte string.
 * Return Value:  The number of characters in the multibyte string.
 */
extern int
cm_mbstrlen(s)
char *s;
{
	int num_byte, num_char;

	num_char = 0;
	while (*s) {
		if ( (num_byte = mblen(s, MB_LEN_MAX)) <= 0 )
			break;
		num_char++;
		s += num_byte;
	}
	return num_char;
}

/* I18N related routine
 * Parameter:  A pointer to a multibyte string or a pointer to NULL.
 * Return Value:  Returns a pointer to the next multibyte character.
 * Usage:  If the actual argument is non NULL then a pointer to the first multi-
 *         byte character is returned.  If the actual argument is NULL then
 *         a pointer to the next multibyte character is returned.  The parameter
 *         scheme is very much like strtok();
 * CAUTION:  If the calling function uses the return value then it should
 *           make a copy.  The return value is a static buffer that may
 *           be overwritten or freed on subsequent calls to this routine.
 */
extern char *
cm_mbchar(str)
char *str;
{
     static char *string;
     static char *string_head;
     static char *buf;
     int num_byte = 0;
 
     if ( str != NULL ) {
          if ( string != NULL ) {
               free(string_head);
               string_head = NULL;
               string = NULL;
          }
          string = strdup(str);
          string_head = string;
     }
     if ( buf != NULL ) {
          free(buf);
          buf = NULL;
     }
     if ( string == '\0' ) {
          free(string_head);
          string_head = NULL;
     } else {
          num_byte = mblen(string, MB_LEN_MAX);
          buf = (char *)malloc(num_byte+1);
          strncpy(buf, string, num_byte);
          buf[num_byte] = '\0';
          string += num_byte;
     }
 
     return buf;
}
