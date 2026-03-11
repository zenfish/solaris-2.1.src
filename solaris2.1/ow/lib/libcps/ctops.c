/*
 * Copyright (c) 1987, 1991 by Sun Microsystems, Inc.
 */

/*
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#ident "@(#)ctops.c	23.33 92/09/28 Copyright 1987, 1991 Sun Microsystems"

/*
 * A client-side library for communicating with postscript.
 */

#include <config/generic.h>	/* Compile time definitions */
#include <portable/portable.h>
#include <stdlib.h>
#include <limits.h>

#define AUTHORIZATION
#include <sys/ioctl.h>

#ifdef SYSV
#include <fcntl.h>
#include <tiuser.h>
#include <stropts.h>
#ifdef INTERLANTCP
#include <interlan/il_types.h>
#include <interlan/socket.h>
#include <interlan/in.h>
#include <interlan/if.h>
#else	/* INTERLANTCP */
#include <sys/types.h>
#endif	/* INTERLANTCP */
#else	/* SYSV */
#include <sys/types.h>
#endif	/* SYSV */
#include <netdb.h>

#ifndef USETLI
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <net/if.h>
#endif /* USETLI */

#ifdef AUTHORIZATION
#include <X11/X.h>
#include <Xau/Xauth.h>

#ifdef SUN_SECURE_RPC
#include <rpc/rpc.h>
static char *authdes_ezencode();
#endif

#endif

#include <ctype.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <locale.h>
#include <NeWS/encoding.h>
#include <NeWS/psio.h>
#include "opensrvr.h"

#if !defined (PATH_MAX)
#   define PATH_MAX	_POSIX_PATH_MAX
#endif



/* ---------------------------------------------------------------------- */

#if ! defined (SVR4)
/*
 * For SVr4 these functions are provided by libintl, but for SunOS 4.x
 * they were in (OpenWindows) libI18N, which is static-only.  To maintain
 * binary compatability with programs linked against older versions of
 * libcps, we need to include a copy here.
 *
 * <This copy was taken from libxview, and modified to make it local
 * and to use ANSI headers.>
 */

#include "gettext.h"

/*
 char *strdup();
 char *_gettext();
 char *fgets(), *getenv();
 caddr_t mmap();
 */

static struct domain_binding *firstbind=0, *lastbind=0;

static int  first_free = 0;                 /* first free entry in list */
static struct message_so messages_so[MAX_MSG];
static struct message_so  cur_mess_so;      /* holds current message domain
*/


static void
initbindinglist(void)
{
    if (! firstbind) {
	firstbind =
	    (struct domain_binding *) malloc(sizeof(struct domain_binding));
	firstbind->domain_name = strdup("");
	firstbind->binding = strdup(DEFAULT_BINDING);
	firstbind->nextdomain = (struct domain_binding *) 0;
	lastbind = firstbind;
    }
}

static int
searchmmaplist(char *path)
{
    int msg_inc = 0;
    while (msg_inc < first_free) {
        if (!strcmp(path, messages_so[msg_inc].message_so_path)) {
            if (messages_so[msg_inc].fd != -1 &&
                messages_so[msg_inc].mess_file_info !=
                    (struct struct_mo_info *) -1) {
		return(msg_inc);
            } else {
                return(-1);
            }   
        }   
        msg_inc++;
    }
    return(MAX_MSG);
}

static char *
bindtextdomain(char *domain_name, char *binding)
{

    struct domain_binding *bind;
    char *lastpath;
    char pathtmp[MAXPATHLEN+1];
    int newlen;

    pathtmp[0] = '\0';

    /* Initialize list */
    if (! firstbind) {
	initbindinglist();
    }
    
    if (!domain_name) {
	return (NULL);
    }

    if (*domain_name == '\0') {
	if (!binding) {
	    /* query, add COOKIE to binding
	     * return new binding cookie
	    */
	    pathtmp[0] = (unsigned char) COOKIE;
	    pathtmp[1] = '\0';
	    strcat(pathtmp, firstbind->binding);
	    return (strdup(pathtmp));
	} else if (binding[0] == COOKIE) {
	    /* result of a previous query,
	     * restore old binding
	    */
	    firstbind->binding = strdup((char*)binding+1);
	    free((char *)binding);
	    return (NULL);
	} else {
	    /* add binding to default binding list
	    */
	    strcat(pathtmp, firstbind->binding);
	    free(firstbind->binding);
	    strcat(pathtmp, (char *)binding);
	    strcat(pathtmp, "\n");
	    firstbind->binding = strdup(pathtmp);
	    return (NULL);
	}
    }
    
    /* linear search for binding, rebind if found, add if not */
    bind = firstbind;
    while (bind) {
	if (!strcmp(domain_name, bind->domain_name)) {
	    if (!binding) {
		return(bind->domain_name);
	    }
	    if (bind->domain_name) {
		free(bind->domain_name);
	    }
	    if (bind->binding) {
		free(bind->binding);
	    }
	    
	    bind->domain_name = strdup(domain_name);
	    bind->binding = strdup((char *)binding);
	    return (bind->binding);
	}
	bind = bind->nextdomain;
    }
    
    /* Not found in list, add it to the end */

    if (!binding) {
	return (NULL);
    }
    lastbind = bind = lastbind->nextdomain =
	(struct domain_binding *) malloc(sizeof(struct domain_binding));
    bind->domain_name = strdup(domain_name);
    bind->binding = strdup((char*)binding);
    bind->nextdomain = NULL;
    return (bind->binding);
}

static char *
lookupdefbind(char *domain_name)
{
    static char	*binding = NULL; /* psuedo static ptr for return value */
    static int	 bindinglen = 0;
    char	*bindptr = firstbind->binding;
    char	*current_locale = (char *)NULL;
    char	 chartmp;
    char	*bindtmptr, pathtmp[MAXPATHLEN];
    char	 bindtmp[MAXPATHLEN];
    int		 newlen, ret;

    struct stat	 statbuf;
    

    bindtmptr = bindtmp;

#ifdef OS_HAS_LOCALE
    current_locale = setlocale(LC_MESSAGES, NULL);
#endif OS_HAS_LOCALE
    if (!current_locale)  {
	current_locale = "C";
    }

    while (chartmp = *bindptr++)  {
	switch (chartmp) {

	    case BINDINGLISTDELIM:
		*bindtmptr = '\0';
		strcpy(pathtmp, bindtmp);
		strcat(pathtmp, "/");
		strcat(pathtmp, current_locale);
		strcat(pathtmp, "/LC_MESSAGES/");
		strcat(pathtmp, domain_name);
		strcat(pathtmp, ".mo");
		
		if ((ret = searchmmaplist(pathtmp)) == MAX_MSG) {
		    if(first_free == MAX_MSG) 
			return (NULL);
		    if (stat(pathtmp, &statbuf)) {
			bindtmptr = bindtmp;
			messages_so[first_free].fd = -1;
			messages_so[first_free].message_so_path =
				strdup(pathtmp);
			first_free++;
			break;
		    } else {
			bindtextdomain(domain_name, bindtmp);
		    }
		} else if (ret == -1) {
		    bindtmptr = bindtmp;
		    break;
		}

		if ((newlen = strlen(bindtmp)) > bindinglen) {
		    bindinglen = newlen;
		    if (binding) {
			free (binding);
		    }
		    binding = malloc(newlen+1);
		    strcpy(binding, bindtmp);
		}
		return(binding);

	    default:
		*bindtmptr++ = chartmp;
		break;
	}
    }
    /*
     * NOT FOUND, return NULL
    */
    
    return (NULL);
}

static char *
_gettext( struct message_so messages, char *key_string )
{
    register int check;
    register int val;
    check = messages.mess_file_info->message_mid;
    for (;;) {
	if ((val=strcmp(key_string,
	    messages.msg_ids+messages.message_list[check].msgid_offset)) < 0) {
	    if (messages.message_list[check].less == -99) {
		return (key_string);
	    } else {
		check = messages.message_list[check].less;
	    }
	} else if (val > 0) {
	    if (messages.message_list[check].more == -99) {
                return (key_string);
	    } else {
		check = messages.message_list[check].more;
            }
	} else {
	    return (messages.msgs+messages.message_list[check].msg_offset);
        } /* if ((val= ... */
    } /* for (;;) */
}

static char *
findtextdomain(domain_name)
    char *domain_name;
{
    struct domain_binding *bind;
    char *tmptr;

    bind = firstbind;

    if (!bind) {
        initbindinglist();
        return (lookupdefbind(domain_name));
    }

    while (bind) {
	if (!strcmp(domain_name, bind->domain_name)) { 
		return (bind->binding);
	}
	bind = bind->nextdomain;
    }

    /* not found, look for binding in default binding list */
    return (lookupdefbind(domain_name));
}
 
    

static char *
textdomain(domain_name)
    char    *domain_name;
{
	
    static int entered = 0;

    static char	current_domain[MAX_DOMAIN_LENGTH + 1];

    if (! entered) {
	strcpy(current_domain, DEFAULT_DOMAIN);
 	entered = 1;
    }

    if (domain_name == NULL) {
	return(current_domain);
    }

    if ((int)strlen(domain_name) > MAX_DOMAIN_LENGTH) {
	return(NULL);
    }

    if (*domain_name == '\0') {
	strcpy(current_domain, DEFAULT_DOMAIN);
    } else {
	strcpy(current_domain, domain_name);
    }

    return(current_domain);
}


static char *
dgettext(char *domain_name, char *msg_id)
{
    char msgfile[MAXPATHLEN+1];

    char *current_locale = (char *)NULL;
    char *current_domain;
    char *current_binding;
    char *msgptr, *openwinhome = NULL;
    static int gotenv = 0;
    static int shunt = 0;

    struct stat statbuf;
    int	fd = -1;
    caddr_t addr;

    int   msg_inc;

    if (!gotenv) {
	shunt = (int)getenv("SHUNT_GETTEXT");
	gotenv = 1;
    }
    if (shunt)
	return (msg_id);

#ifdef OS_HAS_LOCALE
    current_locale = setlocale(LC_MESSAGES, NULL);
#endif OS_HAS_LOCALE
    if (!current_locale)  {
	current_locale = "C";
    }

    if (domain_name == NULL) {
        current_domain = textdomain(NULL);
    } else if ((int)strlen(domain_name) > MAX_DOMAIN_LENGTH) {
        return(msg_id);
    } else if (*domain_name == '\0') {
        current_domain = DEFAULT_DOMAIN;
    } else {
        current_domain = domain_name;
    }

    /* check to see if textdomain has changed	*/


    XV_BZERO(msgfile, sizeof(msgfile));
    if (current_binding = findtextdomain(current_domain)) {
	strcpy(msgfile, current_binding);
	strcat(msgfile, "/");
	strcat(msgfile, current_locale);
	strcat(msgfile, "/LC_MESSAGES/");
	strcat(msgfile, current_domain);
	strcat(msgfile, ".mo");
    } else {
	return(msg_id);
    }

    msg_inc = 0;
    while (msg_inc < first_free) {
	if (!strcmp(msgfile, messages_so[msg_inc].message_so_path)) {
	    if (messages_so[msg_inc].fd != -1 &&
		messages_so[msg_inc].mess_file_info !=
		    (struct struct_mo_info *) -1) {
		cur_mess_so = messages_so[msg_inc];
		return (_gettext(cur_mess_so, msg_id));
	    } else {
		return(msg_id);
	    }
	}
	msg_inc++;
    }

    /*
       been though entire queue and not found 
       open new entry if there is space.
    */

    if (msg_inc == MAX_MSG) {
	return (msg_id);		/* not found and no more space */
    }
    if (first_free == MAX_MSG) {
	return (msg_id);		/* no more space		*/
    }

    /*
     * There is an available entry in the queue, so make a
     * message_so for it and put it on the queue, 
     * return msg_id if message file isn't opened -or-
     * mmap'd correctly
    */

/*
    if ((fd = open(msgfile, O_RDONLY)) == -1) {
	return (msg_id);
    } else if (fstat(fd, &statbuf) == -1) {
	close(fd);
	return (msg_id);
    } else if ((addr =
	mmap(0, statbuf.st_size, PROT_READ, MAP_SHARED, fd, 0))
	    == (caddr_t) -1 ) {
	close(fd);
	return (msg_id);
    }
    close(fd);
*/

    fd = open(msgfile, O_RDONLY);

    messages_so[first_free].fd = fd;
    messages_so[first_free].message_so_path = strdup(msgfile);

    if (fd == -1) {
	first_free++;
	close(fd);
	return (msg_id);
    }

    fstat(fd, &statbuf);

#ifdef OS_HAS_MMAP
    /*
     * use mmap if on SunOS4.1 or later
     */
    addr = mmap(0, statbuf.st_size, PROT_READ, MAP_SHARED, fd, 0);
#else
    /*
     * use malloc if mmap is not available
     */
    addr = malloc(statbuf.st_size);

    if (!addr)  {
        close(fd);
	return(msg_id);
    }

    if (read(fd, addr, statbuf.st_size) != statbuf.st_size)  {
        close(fd);
	free(addr);
	return(msg_id);
    }
#endif OS_HAS_MMAP

    close(fd);
    messages_so[first_free].mess_file_info = (struct struct_mo_info *) addr;

    if (addr == (caddr_t) -1) {
	first_free++;
	return (msg_id);
    }

    messages_so[first_free].message_list =
	(struct message_struct *) &messages_so[first_free].mess_file_info[1];
    messages_so[first_free].msg_ids =
	(char *) &messages_so[first_free].message_list[messages_so[first_free].mess_file_info->message_count];
    messages_so[first_free].msgs =
	(char *) messages_so[first_free].msg_ids + messages_so[first_free].mess_file_info->string_count_msgid;
    cur_mess_so = messages_so[first_free];
    first_free++;


    /* return pointer to message */

    return (_gettext(cur_mess_so,msg_id));
}


static char *
gettext(char *msg_id)
{
    return (dgettext(NULL, msg_id));
}



#endif		/* ! SVr4 */
/* ---------------------------------------------------------------------- */

/*
 * Keep in sync with psio.c
 */
#define LIBCPS_TEXTDOMAIN	"tnt.libcps"



/*
 *  There is a bug in acc that prevents va_arg(arglist, float) from working
 *  properly (as of SC1.0).  To get around it, we will define FLOAT to be
 *  double until such time as the compiler is fixed.
 */
#if defined (VA_FLOAT_WORKS)
# define	FLOAT	float
#else
# define	FLOAT	double
#endif

/*
 * Define the maximum legal number of bytes in a string,  or elements
 * in an array.  We don't need to worry about MAX_NAME_LENGTH directly.
 */
#if	!defined(MAX_STRING_LENGTH)
# define	MAX_STRING_LENGTH	65535
#endif
#if	!defined(MAX_ARRAY_LENGTH)
# define	MAX_ARRAY_LENGTH	65535
#endif

struct	ieee_double {
#if defined(mc68000) || defined(sparc)
	unsigned int   sign:1;
	unsigned int   exp:11;
	unsigned int   mant1:20;
	unsigned int   mant2;
#endif
#ifdef i386
	unsigned int   mant2;
	unsigned int   mant1:20;
	unsigned int   exp:11;
	unsigned int   sign:1;
#endif
#if defined(vax)
	unsigned int	mant1:20;
	unsigned int	exp:11;
	unsigned int	sign:1;
	unsigned int	mant2;
#endif
};

#if defined(vax)
struct	ieee_single {
	unsigned int	mant:23;
	unsigned int	exp:8;
	unsigned int	sign:1;
};
#endif

#define NeWS_UNIX_PATH "/tmp/.NeWS-unix/N"

#ifdef SYSV
#define rindex strrchr
#endif

PSFILE     *PostScript,
           *PostScriptInput;

/*
 * Stuff for X-style authorization.
 */
static int xauth_namelen = 0;
static char *xauth_name = NULL;
static int xauth_datalen = 0;
static char *xauth_data = NULL;


PSFILE *
ps_open_PostScript()
{
    extern PSFILE *ps_open_server();
    extern char *getenv();
    char	*server;

    if (PostScriptInput == 0) {
	server = getenv("NEWSSERVER");
	if (server == 0) {
	    server = getenv("DISPLAY");
	}
	PostScriptInput = ps_open_server(server);

	if (PostScriptInput != 0)
	    PostScript = psio_getassoc(PostScriptInput);
    }

    return (PostScriptInput);
}

PSFILE *
ps_open_server(server)
char	*server;
{
    PSFILE	*in = (PSFILE *)NULL, *out;
    int         fd;
    struct sockaddr_in sin;
    struct sockaddr_un unsock;
    unsigned long inet_addr();
    extern char *strchr(), *strrchr();
    int portindex = 0;
    int screennum = -1;
    int securerpc = 0;
    int hostaddr = 0;
    int localhost = 0;
    int unixcon = 0;


    /*
     *	First, make sure that our error messages can be found.  Wires
     *	aren't opened very often (in fact most programs only open one),
     *	so it's probably not worth the trouble to ensure that we only
     *	do it once.
     */
    {
	char	*base = getenv ("OPENWINHOME") ;

	if  (base != NULL) {
	    char	path[PATH_MAX] ;

	    strcpy (path, base) ;
	    strcat (path, "/lib/locale") ;
	    bindtextdomain (LIBCPS_TEXTDOMAIN, path) ;
	}
    }
    
    if (server) {
	char *colon;
	char *dot;
	char *semi;
	char *dash;
	char *hostname = NULL;
	int validhostaddr = 0;

	if (colon = strchr(server, ':')) {
	    /* DISPLAY format: 'hostname:portindex.screennum' */
	    semi = 0;
	    dash = 0;

	    hostname = server;
	    *colon = 0;

	    dot = strchr(colon+1, '.');
	    if (dot) {
		*dot = 0;
		screennum = atoi(dot+1);
	    }

	    portindex = atoi(colon+1);
	} else {
	    /* NEWSSERVER format: 'hostaddr.portindex-screennum;hostname' */

	    semi = strrchr(server, ';'); 
	    if (semi) {
		*semi = 0;
		hostname = semi + 1;
	    }

	    dash = strrchr(server, '-');
	    if (dash) {
		*dash = 0;
		screennum = atoi(dash+1);
	    }

	    dot = strrchr(server, '.');
	    if (dot) {
		*dot = 0;
		portindex = atoi(dot+1);
		if (portindex >= 2000) {
		    portindex -= 2000;
		}
	    }

	    if (*server) {
		hostaddr = inet_addr(server);
		validhostaddr = ((long) hostaddr != -1);
	    }
	}

	if (!validhostaddr) {
	    if (!hostname
		    || *hostname == 0
		    || strcoll(hostname, "unix") == 0) {
		unixcon = 1;
		validhostaddr = 1;
	    } else if (strcoll(hostname, "localhost") == 0) {
		localhost = 1;
		validhostaddr = 1;
	    } else {
		struct hostent	*hp;
		if (hp = gethostbyname(hostname)) {
		    hostaddr = (*(u_long *)hp->h_addr);
		    validhostaddr = 1;
		}
	    }
	}

	/* Repair the specification string for later use. */
	if (colon)
	    *colon = ':';
	if (dot)
	    *dot = '.';
	if (semi)
	    *semi = ';';
	if (dash)
	    *dash = '-';

	if (!validhostaddr) {
	    return ((PSFILE *)NULL) ;
	}
    } else
	unixcon = 1;

    if (unixcon) {
      /*
       * server specification string is undefined or refers to
       * the hostname "unix".  Use a unix domain socket.
       */

      unsock.sun_family = AF_UNIX;
      if (server && *server == '/') {
	int pathnamelen = strlen(server) - sizeof(";unix") + 1;

	/* NEWSSERVER format: '/full/path/name;unix' */
	if (pathnamelen > sizeof(unsock.sun_path) || pathnamelen <= 0)
	  return ((PSFILE *)NULL) ;
	strncpy(unsock.sun_path, server, pathnamelen);
	if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0 )
	  return ((PSFILE *)NULL) ;
	if (connect(fd, (struct sockaddr *) &unsock, pathnamelen +
	    sizeof(unsock.sun_family)) < 0) {
	  close(fd);
	  return ((PSFILE *)NULL) ;
	}
      }
      else {
        sprintf(unsock.sun_path, "%s%d", NeWS_UNIX_PATH, portindex);
        if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0 )
	  return ((PSFILE *)NULL) ;
	errno=0;
        if (connect(fd, (struct sockaddr *) &unsock, strlen(NeWS_UNIX_PATH)+3) 
	    < 0) {
          if (errno == ENOENT) {
             fprintf (stderr,
		      dgettext (LIBCPS_TEXTDOMAIN,
				"Socket: %s\tdoes not exist\n"),
		      unsock.sun_path) ;
	     
             fprintf (stderr,
		      dgettext (LIBCPS_TEXTDOMAIN,
				"You may want to set your DISPLAY to \"hostname\":0 and try again\n"));
          }
	  close(fd);
	  return ((PSFILE *)NULL) ;
	}
      }
    }
    else {
      /*
       * First set up a socket in fd to connect with.
       */
#ifndef USETLI
      int mi = 1;

      fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
      if (fd < 0)
	return ((PSFILE *)NULL) ;

#ifdef TCPNODELAY
      if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (char*)&mi, sizeof(int)))
	perror("setsockopt: NO-DELAY");
#endif /* TCPNODELAY */

#else	/* USETLI */
      struct t_call *sndcall;

      if ((fd = t_open("/dev/it", O_RDWR, NULL)) < 0) {
	return ((PSFILE *)NULL) ;
      }

      if (t_bind(fd, NULL, NULL) < 0) {
	t_close(fd);
	return ((PSFILE *)NULL) ;
      }

      if ((sndcall = (struct t_call *)t_alloc(fd, T_CALL, T_ADDR)) == NULL) { 
	t_close(fd);
	return ((PSFILE *)NULL) ;
      }
#endif	/* USETLI */

      /*
       * Next, calculate or set up the address to connect to.
       */
      if (localhost) {
#ifdef USEIFCONFIG
	struct ifreq ifr[10];
	struct ifconf ifc;
	ifc.ifc_len = sizeof(ifr);
	ifc.ifc_req = ifr;
	if (ioctl(fd, SIOCGIFCONF, &ifc) < 0
		|| ifc.ifc_len < sizeof(struct ifreq)
		|| ioctl(fd, SIOCGIFADDR, ifr) < 0)
	    return ((PSFILE *)NULL) ;
	sin = *((struct sockaddr_in *) (&ifr[0].ifr_addr));
#else /* USEIFCONFIG */

#ifdef IN_SET_LOOPBACK_ADDR
	IN_SET_LOOPBACK_ADDR(&sin);
#else /* IN_SET_LOOPBACK_ADDR */

#ifdef INADDR_LOOPBACK
	sin.sin_addr.s_addr = INADDR_LOOPBACK;
#else /* INADDR_LOOPBACK */
	sin.sin_addr.s_addr = htonl((127 << 24) + 1);
#endif /* INADDR_LOOPBACK */

#endif /* IN_SET_LOOPBACK_ADDR */

#endif /* USEIFCONFIG */
      }
      else {
	sin.sin_addr.s_addr = hostaddr;
      }
      sin.sin_port = portindex + 2000;

#ifndef USETLI
      sin.sin_family = AF_INET;
      if (connect(fd, (struct sockaddr *)&sin, sizeof sin) < 0) {
	close(fd);
	return ((PSFILE *)NULL) ;
      }
#else /* USETLI */
      sin.sin_family = htons(AF_INET);

      sndcall->addr.len = 8;
      *(short *)sndcall->addr.buf = sin.sin_family;
      *(short *)(sndcall->addr.buf + sizeof(short)) = sin.sin_port;
      *(int *)(sndcall->addr.buf + sizeof(int)) = sin.sin_addr.s_addr;
      
      if (t_connect(fd, sndcall, NULL) < 0) {
	t_close(fd);
	return ((PSFILE *)NULL) ;
      }
      
      if (ioctl(fd, I_PUSH, "tirdwr") < 0) {
	t_close(fd);
	return ((PSFILE *)NULL) ;
      }
#endif	/* USETLI */
    }

    /*
     * REMINDFLAR
     * We should close the file descriptor on these errors.
     * Need to figure out the right way to close them (TLI, etc).
     */
    if (fcntl(fd, F_SETFD, 1) < 0) {
	return ((PSFILE *)NULL) ;
    }
    if ((out = psio_fdopen(fd, "w")) == (PSFILE *)NULL) {
	return ((PSFILE *)NULL) ;
    }
    if ((in = psio_fdopen(fd, "r")) == (PSFILE *)NULL) {
	psio_close(out);
	return ((PSFILE *)NULL) ;
    }
    psio_assoc(in, out);

#ifdef AUTHORIZATION
    /*
     * REMINDJDN
     * We should add a moral equivalent to XSetAuthorization().
     * Need to add System V code.
     *
     * Ok, we have a connection. Now get the authorization data
     * and send it across.
     */
    {
	char dpynumbuf[40];         /* big enough to hold 2^64 and more */
	Xauth *authptr = NULL;
	char *server_addr = NULL;
	int server_addrlen = 0;
	char hostnamebuf[256];
	char *conn_auth_name, *conn_auth_data;
	int conn_auth_namelen, conn_auth_datalen;
	int conn_family;
	
	
	(void) sprintf (dpynumbuf, "%d", portindex);
	
	if (unixcon || localhost) {
	    conn_family = FamilyLocal;
	    gethostname(hostnamebuf, sizeof hostnamebuf);
	    server_addrlen = strlen(hostnamebuf);
	    server_addr = hostnamebuf;
	} else {
	    conn_family =  FamilyInternet;
	    server_addrlen = sizeof(sin.sin_addr.s_addr);
	    server_addr = (char *)&sin.sin_addr.s_addr;
	}
	
	authptr = XauGetAuthByAddr (conn_family, server_addrlen,
				    server_addr, strlen (dpynumbuf),
				    dpynumbuf, xauth_namelen, xauth_name);
	if (authptr) {
	    conn_auth_namelen = authptr->name_length;
	    conn_auth_name = (char *)authptr->name;
	    conn_auth_datalen = authptr->data_length;
	    conn_auth_data = (char *)authptr->data;
	} else {
	    conn_auth_namelen = 0;
	    conn_auth_name = NULL;
	    conn_auth_datalen = 0;
	    conn_auth_data = NULL;
	}
	
#ifdef SUN_SECURE_RPC
	/*
	 * The SUN-SECURE-RPC authorization protocol uses the
	 * "secure RPC" mechanism in SunOS 4.0+.
	 */
	if ((conn_auth_namelen == 9)	&&
	    !strncmp(conn_auth_name, "SUN-DES-1", 9))
	{
	    static char servernetname[MAXNETNAMELEN + 1];
	    
	    securerpc = 1;
	    
	    /*
	     * Copy over the server's netname from the authorization
	     * data field filled in by XauGetAuthByAddr().
	     */
	    if (conn_auth_datalen > MAXNETNAMELEN) {
		/*
		 * REMINDJDN
		 * Should close the connection PSFILEs.
		 */
		return ((PSFILE *)NULL) ;
	    }
	    bcopy(conn_auth_data, servernetname, conn_auth_datalen);
	    servernetname[conn_auth_datalen] = '\0';
	    
	    conn_auth_data =
		authdes_ezencode (servernetname, 100, &conn_auth_datalen) ;
	}
#endif

        {
	    boolean_t	ok = B_FALSE;
	    
	    
	    /*
	     * Take the authorization name and data and send them
	     * on the wire as PostScript strings. Finally, send
	     * "clear" to make sure the operand stack is nice and tidy.
	     * This also gives up backward compatibility on older servers
	     * or when authorization checking isn't done.
	     *
	     * The `ok' parameter is strictly to ensure that we wait until
	     * the authorization test is complete.  If the authorization
	     * fails, the connection will be closed before returning any
	     * value (which will cause an error return from ps_checkauthorization)
	     */
	    ps_checkauthorization(in,
				  conn_auth_name, conn_auth_namelen,
				  conn_auth_data, conn_auth_datalen,
				  &ok);
	    
	    if (authptr)
		XauDisposeAuth(authptr);
	    
#ifdef SUN_SECURE_RPC
	    if (securerpc && conn_auth_data)
		free(conn_auth_data);
#endif
	    
	    if  ((!ok)  ||  psio_error(in)  ||  psio_eof(in)) {
		psio_close (out) ;
		return ((PSFILE *)NULL) ;
	    }
	}
    }
#endif /* AUTHORIZATION */

    if (screennum >= 0) {
	ps_setframebuffer (in, screennum) ;
    }

    return(in);
}	/* ps_open_server() */


#ifdef SUN_SECURE_RPC
/*
 * Create an encrypted credential that we can send to the
 * NeWS server.
 */
static char *
authdes_ezencode(servername, window, len)
        char           *servername;
        int             window;
        int            *len;
{
    char           *cred_out;
    AUTH           *a;
    XDR             xdr;
    
    cred_out = (char *) malloc(MAX_AUTH_BYTES);
    if (cred_out == NULL)
	return (NULL);
#if defined (SYSV)
    a = authdes_seccreate(servername, window, NULL, NULL);
    if (a == (AUTH *)NULL) {
	perror("authdes_seccreate");
	return (NULL);
    }
#else
    a = authdes_create(servername, window, NULL, NULL);
    if (a == (AUTH *)NULL) {
	perror("authdes_create");
	return (NULL);
    }
#endif
    xdrmem_create(&xdr, cred_out, MAX_AUTH_BYTES, XDR_ENCODE);
    if (AUTH_MARSHALL(a, &xdr) == FALSE) {
	perror("authdes_marshal");
	AUTH_DESTROY(a);
	return (NULL);
    }
    *len = xdr_getpos(&xdr);
    AUTH_DESTROY(a);
    return (cred_out);
}
#endif


/*
 * REMIND: These should be documented and become public.
 */
static void
    psio_putfract (PSFILE *f, int n)
{
    /* Assumes fract with two bytes after binary point */
    int    	fractbytes = 2 << 2;
    int		sign = n < 0 ;
    int		an = abs(n) ;

    
    if  ((an & 0377) == 0) {
	an >>= 8 ;
	fractbytes -= (1 << 2) ;
    }
    
    if  ((an & 0377) == 0) {
	an >>= 8 ;
	fractbytes -= (1 << 2) ;
    }

    if  (sign)	an = -an ;
    
    /*
     * The funky stuff with the shifts is to handle
     * sign extention without worrying about making a
     * special case for 0x80000000
     */
    if  (an == ((an << 24) >> 24)) {
	psio_putc (fractbytes + enc_int, f) ;
    } else {
	if  (an == ((an << 16) >> 16)) {
	    psio_putc (fractbytes + enc_int + 1, f) ;
	} else {
	    if  (an == ((an << 8) >> 8)) {
		psio_putc (fractbytes + enc_int + 2, f) ;
	    } else {
		psio_putc (fractbytes + enc_int + 3, f) ;
		psio_putc ((an >> 24) & 0xff, f) ;
	    }
	    psio_putc ((an >> 16) & 0xff, f) ;
	}
	psio_putc ((an >> 8) & 0xff, f) ;
    }
    psio_putc (an & 0xff, f) ;
}	/* psio_putfract() */


int
pprintf(PSFILE *f, const unsigned char *fmt, int fmtlen, ...)
{
    va_list arglist;
    const unsigned char *limit = fmt + fmtlen;

    va_start(arglist, fmtlen);

    if (!f) {
	fprintf(stderr,
		dgettext (LIBCPS_TEXTDOMAIN,
			  "Error: CPS has not been initialized or server connection failed\n"));
	exit(1);
    }

    while (fmt < limit) {
	if (*fmt != '%') {
	    psio_putc(*fmt++, f);
	}
	else {
	    int width = -1;
    continue_parse:		/* I really hate labels, but C doesnt have a
				 * multi-level break or continue */
	    switch (*++fmt) {
	    case '*':
		width = va_arg(arglist, int);
		goto continue_parse;
	    case '0':
	    case '1':
	    case '2':
	    case '3':
	    case '4':
	    case '5':
	    case '6':
	    case '7':
	    case '8':
	    case '9':
		if (width < 0)
		    width = *fmt - '0';
		else
		    width = (width * 10) + (*fmt - '0');
		
		goto continue_parse;

	    case 'a':				/* literal array */
	    case 'A':				/* executable array */
		if  (width < 0) {
		    fprintf (stderr,
			     dgettext (LIBCPS_TEXTDOMAIN,
				       "pprintf: %%%c format requires length\n"),
			     *fmt) ;
		    psio_putc (enc_nonobject, f) ;
		} else {
		    /*
		     * pprintf(f, "%*a?",  length, &data)
		     * pprintf(f, "%10a?", length, &data)
		     * 	Where '?' is the format character of the array
		     * 	elements.
		     */
		    unsigned char	*newfmt = (unsigned char *)" ";
		    int			 code;


		    if  (width > MAX_ARRAY_LENGTH)	{
			fprintf (stderr,
				 dgettext (LIBCPS_TEXTDOMAIN,
					   "Array too long - truncating to % elements\n"),
				 MAX_ARRAY_LENGTH) ;
			width = MAX_ARRAY_LENGTH ;
		    }
		    code = (*fmt == 'a') ? enc_larray : enc_earray ;
		    newfmt[0] = *++fmt ;

		    if  (strchr("cfFdbetuipsw", newfmt[0]) == (char *)NULL) {
			fprintf (stderr,
				 dgettext (LIBCPS_TEXTDOMAIN,
					   "pprintf: %%%c is an invalid array type\n"),
				 newfmt[0]) ;
			psio_putc (enc_nonobject, f) ;
			break ;
		    }

		    psio_printf (code,		      f) ;
		    psio_printf ((width >> 8) & 0xff, f) ;
		    psio_printf (width & 0xff,	      f) ;

		    switch (newfmt[0]) {
		    case 'b':	/* boolean => char */
		    	{
			    boolean_t	*data   = va_arg (arglist, boolean_t *);
			
			    for  ( ; width ; width--) 
				pprintf (f, newfmt, 1, (*(data++) ? 1 : 0)) ;
			}
			break ;

		    case 'c':	/* char */
		    	{
			    char	*data   = va_arg (arglist, char *);
			
			    for  ( ; width ; width--) 
				pprintf (f, newfmt, 1, data++) ;
			}
			break ;

		    case 'f':	/* float */
		    	{
			    float	*data   = va_arg (arglist, float *);
			
			    for  ( ; width ; width--) 
				pprintf (f, newfmt, 1, data++) ;
			}
			break ;

		    case 'F':	/* double */
		    	{
			    double	*data   = va_arg (arglist, double *);
			
			    for  ( ; width ; width--) 
				pprintf (f, newfmt, 1, data++) ;
			}
			break ;

		    case 'd':	/* int */
		    case 'e':	/* fixed => int */
		    case 't':	/* tag => int */
		    case 'u':	/* usertoken => int */
		    	{
			    int		*data   = va_arg (arglist, int *);
			
			    for  ( ; width ; width--) 
				pprintf (f, newfmt, 1, data++) ;
			}
			break ;
			
		    case 'i':	/* image => pointer */
		    case 'p':	/* PostScript => pointer */
		    case 's':	/* string => pointer */
		    case 'w':	/* wide string => pointer */
		    case 'n':	/* non-object => SNARK => pointer */
		    default:	/* SNARK => pointer */
		    	{
			    void	**data   = va_arg (arglist, void **);
			
			    for  ( ; width ; width--) 
				pprintf (f, newfmt, 1, data++) ;
			}
			break ;
		    }
		}
		break ;

	    case 'b':				/* boolean */
	    	{
		    boolean_t	val = va_arg(arglist, boolean_t);

		    psio_putc ((u_char) enc_boolean,	f) ;
		    psio_putc ((u_char) (val ? 1 : 0),	f) ;
		}
		break;

	    case 'c':				/* character */
		psio_putc (enc_string+1,	  f);
		psio_putc (va_arg(arglist, char), f);
		break;
		
	    case 'd':				/* integer */
		{
		    int		an;

		    an = va_arg(arglist, int);

		    /*
		     * The funky stuff with the shifts is to handle
		     * sign extention without worrying about making a
		     * special case for 0x80000000
		     */
		    if  (an == ((an << 24) >> 24)) {
			psio_putc (enc_int, f) ;
		    } else {
			if  (an == ((an << 16) >> 16)) {
			    psio_putc (enc_int + 1, f) ;
			} else {
			    if  (an == ((an << 8) >> 8)) {
				psio_putc (enc_int + 2, f) ;
			    } else {
				psio_putc (enc_int + 3, f) ;
				psio_putc ((an >> 24) & 0xff, f) ;
			    }
			    psio_putc ((an >> 16) & 0xff, f) ;
			}
			psio_putc ((an >> 8) & 0xff, f) ;
		    }
		    psio_putc (an & 0xff, f) ;
		}
		break;
	    case 'e':				/* fixed */
		psio_putfract (f, va_arg(arglist, int)) ;
		break;

	    case 'f':			/* float */
#if defined(vax) || defined(i386)
	    case 'F':			/* double */
#endif
		{
		    union double_t {
			struct ieee_double	ieee;
			double	 		d;
		    }		dp;
		    int    	cnt, exp;
#if defined(vax)
		    double	save_d;
#endif

#if defined(vax) || defined(i386)
		    if  (*fmt == 'F')
			dp.d = va_arg(arglist, double) ;
		    else
#endif
		    dp.d = va_arg(arglist, FLOAT);

#if defined(vax)
		    /* save the double for the else clause so we can let the
		     * native compiler do the conversion to float
		     */
		    save_d = dp.d;
		    /* the first dp is used as a double,
		     * the second as a struct ieee_double return value.
		     * Note This function is not very safe...
		     */
		    vax_ieee_double(&dp.d, &dp.ieee);
#endif
		    exp = dp.ieee.exp;
		    if (((1022 - 4) <= exp) && (exp <= (1022 + 15))) {
			int	n = (0x80000000
				     | (dp.ieee.mant1 << 11)
				     | (dp.ieee.mant2 >> 21))
			    >> (1022 + 16 - dp.ieee.exp) ;
		    
			psio_putfract (f, dp.ieee.sign ? -n : n) ;
		    } else {
			union {
			    float		flt;
			    unsigned char	b[4];
#if defined(vax)
			    struct ieee_single	ieee_f;
#endif
			}           u;
			psio_putc(enc_IEEEfloat, f);
			
#if defined(mc68000) || defined(sparc) || defined(i386)
			u.flt = dp.d;
#endif
#if defined(vax)
			/* We want the native compiler to do the
			 * conversion from double to float.
			 */
			u.flt = save_d;

			/* the first u is used as a float,
			 * the second as a struct ieee_single return value.
			 * Note This function is not very safe...
			 */
			vax_ieee_float(&u.flt, &u.ieee_f);
#endif
			
#if defined(mc68000) || defined(sparc)
			psio_putc(u.b[0], f);
			psio_putc(u.b[1], f);
			psio_putc(u.b[2], f);
			psio_putc(u.b[3], f);
#endif
#if defined(vax) || defined(i386)
			psio_putc(u.b[3], f);
			psio_putc(u.b[2], f);
			psio_putc(u.b[1], f);
			psio_putc(u.b[0], f);
#endif
		    }
		}
		break;

#if (!defined(vax)) && (!defined(i386))
    	    /*
	     * REMIND: The code below doesn't deal with byte swapping
	     * 	   or machines that don't use IEEE format internally.
	     */
	    case 'F':			/* double */
		{
		    union {
			double		d;
			unsigned char	b[8];
		    }		    	    dtob;
			
		    dtob.d = va_arg(arglist, double) ;
			
		    psio_putc (enc_IEEEdouble, f) ;
		    psio_putc (dtob.b[0], f) ;
		    psio_putc (dtob.b[1], f) ;
		    psio_putc (dtob.b[2], f) ;
		    psio_putc (dtob.b[3], f) ;
		    psio_putc (dtob.b[4], f) ;
		    psio_putc (dtob.b[5], f) ;
		    psio_putc (dtob.b[6], f) ;
		    psio_putc (dtob.b[7], f) ;
		}
		break;
#endif

	    case 'i':				/* image */
	    {
		/* pprintf(f, "%i", type, length, dataptr) */
		unsigned	 type = va_arg (arglist, int);
		unsigned	 len  = va_arg (arglist, int);
		char		*data = va_arg (arglist, char *);
		unsigned	 ll = 0, tl = 0, tmp;

		tmp = len >> 8 ;
		while (tmp)	{
		    tmp = tmp >> 8 ;
		    ll++ ;
		}

		tmp = type >> 8 ;
		while (tmp)	{
		    tmp = tmp >> 8 ;
		    tl++ ;
		}
		       
		psio_putc (enc_image,	   f) ;
		psio_putc ((tl << 2) | ll, f) ;

		if  (tl > 0) {
		    if  (tl > 1) {
			if  (tl > 2)	psio_putc ((type >> 24) & 0xff, f) ;
			psio_putc ((type >> 16) && 0xff, f) ;
		    }
		    psio_putc ((type >> 8) & 0xff, f) ;
		}
		psio_putc (type && 0xff, f) ;

		if  (ll > 0) {
		    if  (ll > 1) {
			if  (ll > 2)	psio_putc ((len >> 24) & 0xff, f) ;
			psio_putc ((len >> 16) && 0xff, f) ;
		    }
		    psio_putc ((len >> 8) & 0xff, f) ;
		}
		psio_putc (len && 0xff, f) ;

		for  ( ; len >= 0 ; len--)
		    psio_putc (*data++, f) ;
	    }
		break ;

	    case 'n':				/* non-object */
		psio_putc (enc_nonobject, f);
		break;
		
	    case 'p':				/* PostScript */
		{
		    char *string = va_arg(arglist, char *);
		    if (width < 0)
			width = strlen(string);
		    while (--width >= 0)
			psio_putc(*string++, f);
		}
		break;

	    case 's':				/* string */
	    case 'w':				/* wide string */
		{
		    char *string;

		    if  (*fmt == 'w') {
			wchar_t *wstring = va_arg(arglist, wchar_t *);

		    
			if (width < 0) {
			    /*
			     * As near as I can tell, there isn't any standard
			     * library routine to return the length of a wide
			     * string (unless strlen() is expected to check
			     * locale, which may be wrong for us anyway...)
			     * So we grovel through the string and count...
			     */
			    for (width = 0; wstring[width]; width++) ;
			}

			/*
			 * Convert length in characters to bytes.
			 */
			width = width * sizeof(wchar_t) ;
		    } else {
			string = va_arg(arglist, char *) ;
			
			if (width < 0)
			    width = strlen(string) ;
		    }

		    /*
		     * If the string data is too long to fit in a single NeWS
		     * string, truncate it and emit a message.
		     */
		    if  (width > MAX_STRING_LENGTH) {
			width = MAX_STRING_LENGTH ;
			if  (*fmt == 'w') {
			    width = (width / sizeof(wchar_t))
				* sizeof(wchar_t) ;
			}
				
			fprintf (stderr,
				 dgettext (LIBCPS_TEXTDOMAIN,
					   "String too long - truncated to %d bytes\n"),
				 width) ;
		    }
		    
		    if  (width < 16) {
			psio_putc(width + enc_short_string, f);
		    } else {
			if  (width < 256) {
			    psio_putc(enc_string, f);
			} else {
			    if  (width < (1 << 16)) {
				psio_putc(enc_string + 1, f);
			    } else {
				if  (width < (1 << 24)) {
				    psio_putc(enc_string + 2, f);
				} else {
				    psio_putc (enc_string + 3, f) ;
				    psio_putc(width >> 24, f);
				}
				psio_putc(width >> 16, f);
			    }
			    psio_putc(width >> 8, f);
			}
			psio_putc(width, f);
		    }
		    
		    while  (--width >= 0)
			psio_putc (*string++, f);
		}
		break;

	    case 't':				/* tag */
	    {
		unsigned int tag = va_arg(arglist, unsigned);
		
		psio_putc (enc_tag,		f);
		psio_putc ((tag >> 8) && 0xff,	f);
		psio_putc (tag && 0xff,		f);
	    }
		break;
		
	    case 'u':{				/* user token */
		    unsigned int userindex = va_arg(arglist, unsigned);
		    if (userindex < 32)
			userindex += enc_usercommon;
		    else {
			userindex -= 32;
			if (userindex < 1024)
			    userindex += (enc_lusercommon << 8);
			else {
			    if (userindex > 32767 - 32)
				fprintf(stderr,
					dgettext (LIBCPS_TEXTDOMAIN,
						  "Warning: CPS token out of range: %u\n"),
					userindex + 32);
			    userindex -= 1024;
			    psio_putc(enc_eusercommon, f);
			}
			psio_putc(userindex >> 8, f);
		    }
		    psio_putc(userindex, f);
		}
		break;

	    case '%':				/* literal percent sign */
		psio_putc('%', f);
		break;
		
	    default:
		fprintf(stderr,
			dgettext (LIBCPS_TEXTDOMAIN,
				  "Warning: CPS currently does not implement this format: %%%c\n"),
			*fmt);
		break;
	    }
	    fmt++;
	}
    }
    va_end(arglist) ;
}			/* pprintf() */

#if defined(vax)

/* Vax double precision floating point */
struct  vax_double {
	unsigned int	mant1 : 7;
	unsigned int	exp   : 8;
	unsigned int	sign  : 1;
	unsigned int	mant2 : 16;
	unsigned int	mant3 : 16;
	unsigned int	mant4 : 16;
};

#define VAX_DBL_BIAS	0x81
#define IEEE_DBL_BIAS	0x3ff
#define MASK(nbits)	((1 << nbits) - 1)

static struct dbl_limits {
	struct	vax_double d;
	struct	ieee_double ieee;
} dbl_limits[2] = {
	{{ 0x7f, 0xff, 0x0, 0xffff, 0xffff, 0xffff },	/* Max Vax */
	{ 0x0, 0x7ff, 0x0, 0x0 }},			/* Max IEEE */
	{{ 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},		/* Min Vax */
	{ 0x0, 0x0, 0x0, 0x0 }}				/* Min IEEE */
};

/*
 *	The value rdp is a return value only. It will generally be
 * the same pointer as 'dp'. This is done since functions can not return
 * compound types (like struct ieee_double).
 */
static
vax_ieee_double(dp, rdp)
	double *dp;
	struct ieee_double *rdp;
{
	long *lp;
	struct	ieee_double id;
	struct	vax_double vd;
	struct dbl_limits *lim;
	int i;

	vd = *((struct vax_double *)dp);
	for (i = 0, lim = dbl_limits;
		i < sizeof(dbl_limits)/sizeof(struct dbl_limits);
		i++, lim++) {
		if ((vd.mant4 == lim->d.mant4) &&
			(vd.mant3 == lim->d.mant3) &&
			(vd.mant2 == lim->d.mant2) &&
			(vd.mant1 == lim->d.mant1) &&
			(vd.exp == lim->d.exp)) {
			id = lim->ieee;
			goto returnit;
		}
	}
	id.exp = vd.exp - VAX_DBL_BIAS + IEEE_DBL_BIAS;
	id.mant1 = (vd.mant1 << 13) | (vd.mant2 >> 3);
	id.mant2 = ((vd.mant2 & MASK(3)) << 29) |
			(vd.mant3 << 13) |
			((vd.mant4 >> 3) & MASK(13));
returnit:
	id.sign = vd.sign;
	rdp->mant1 = id.mant1;
	rdp->mant2 = id.mant2;
	rdp->exp = id.exp;
	rdp->sign = id.sign;
}


/* Vax single precision floating point */
struct	vax_single {
	unsigned int	mant1:7;
	unsigned int	exp:8;
	unsigned int	sign:1;
	unsigned int	mant2:16;
};

#define VAX_SNG_BIAS	0x81
#define IEEE_SNG_BIAS	0x7f

static struct sgl_limits {
	struct vax_single s;
	struct ieee_single ieee;
} sgl_limits[2] = {
	{{ 0x7f, 0xff, 0x0, 0xffff },	/* Max Vax */
	{ 0x0, 0xff, 0x0 }},		/* Max IEEE */
	{{ 0x0, 0x0, 0x0, 0x0 },	/* Min Vax */
	{ 0x0, 0x0, 0x0 }}		/* Min IEEE */
};

/*
 *	The value rfp is a return value only. It will generally be
 * the same pointer as 'fp'. This is done since functions can not return
 * compound types (like struct ieee_single).
 */
static
vax_ieee_float(fp, rfp)
	float			*fp;
	struct ieee_single	*rfp;
{
	struct ieee_single is;
	struct vax_single vs;
	struct sgl_limits *lim;
	int i;

	vs = *((struct vax_single *)fp);
	for (i = 0, lim = sgl_limits;
		i < sizeof(sgl_limits)/sizeof(struct sgl_limits);
		i++, lim++) {
		if ((vs.mant2 == lim->s.mant2) &&
			(vs.exp == lim->s.exp) &&
			(vs.mant1 == lim->s.mant1)) {
			is = lim->ieee;
			goto returnit;
		}
	}
	is.exp = vs.exp - VAX_SNG_BIAS + IEEE_SNG_BIAS;
	is.mant = (vs.mant1 << 16) | vs.mant2;
returnit:
	is.sign = vs.sign;
	rfp->mant = is.mant;
	rfp->exp = is.exp;
	rfp->sign = is.sign;
}
#endif /* vax */

