#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)xv_util.c 1.3 92/01/27";
#endif
#endif

/*
 *	(c) Copyright 1990 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL_NOTICE 
 *	file for terms of the license.
 */

#include <stdio.h>
#include <xview/xview.h>

#ifdef hpux
#define USE_NAME
#endif
#ifdef SVR4
#define USE_NAME
#endif

#ifdef XV_USE_ALLOC_FUNCS

#ifndef NULL
#define NULL 0
#endif

#ifdef ultrix
static void *save;
extern void *valloc(), *malloc(), *calloc(), *realloc();
#else
static char *save;
extern char *valloc(), *malloc(), *calloc(), *realloc();
#endif /* ultrix */

#endif /* XV_USE_ALLOC_FUNCS */



#ifdef USE_UNAME
#include <sys/utsname.h>
#endif

/*
 * xv_get_hostname - emulates gethostname() on non-bsd systems.
 */

Xv_private int
xv_get_hostname (buf, maxlen)
    char *buf;
    int maxlen;
{
    int len;

#ifdef USE_UNAME
    struct utsname name;
 
    uname (&name);
    len = strlen (name.nodename);
    if (len >= maxlen) len = maxlen - 1;
    (void) strncpy (buf, name.nodename, len);
    buf[len] = '\0';
#else
    buf[0] = '\0';
    (void) gethostname (buf, maxlen);
    buf [maxlen - 1] = '\0';
    len = strlen(buf);
#endif
    return len;
}

#ifdef XV_USE_ALLOC_FUNCS
/*
 * These functions are added here because the Ultrix C compiler does not 
 * like these macros in base.h:
 *	xv_alloc()
 *	xv_alloc_n()
 *	xv_malloc()
 *	xv_realloc()
 *	xv_valloc()
 *
 */

Xv_private void 
*xv_alloc_func(s)
     unsigned int s;
{
  if(!(save = calloc(1, s)))
    xv_alloc_error();

  return(save);
}

Xv_private void 
*xv_alloc_n_func(s, n)
     unsigned int s, n;
{
  if(!(save = calloc(n, s)))
    xv_alloc_error();

  return(save);
}

Xv_private void 
*xv_malloc_func(s)
     unsigned int s;
{
  if(!(save = malloc(s)))
    xv_alloc_error();

  return(save);
}

Xv_private void 
*xv_realloc_func(p, s)
     unsigned int s;
     void *p;
{
  if(!(save = realloc(p, s)))
    xv_alloc_error();

  return(save);
}

Xv_private void 
*xv_valloc_func(s)
     unsigned int s;
{
  if(!(save = valloc(s)))
    xv_alloc_error();

  return(save);
}

#endif /* XV_USE_ALLOC_FUNCS */

#ifdef XV_NO_STRDUP
/*
 * For systems that do not have strdup()
 */
char *strdup(s)
     char *s;
{
  char *tmp;

  tmp = (char *)malloc(strlen(s) + 1);

  if(tmp == NULL)
    return(NULL);

  strcpy(tmp, s);

  return(tmp);
}
#endif /* XV_NO_STRDUP */
