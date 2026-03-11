#ifndef      lint
static char sccsid[] = "@(#) access.c 24.4 90/09/16";
#endif
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * Some contents of this file taken from clients/xhost/xhost.c
 */
/***********************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.  

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/

/*-
	Sun operating system interface routines

 */

/*

Copyright 1985, 1986, 1987 by the Massachusetts Institute of Technology

Permission to use, copy, modify, and distribute this
software and its documentation for any purpose and without
fee is hereby granted, provided that the above copyright
notice appear in all copies and that both that copyright
notice and this permission notice appear in supporting
documentation, and that the name of M.I.T. not be used in
advertising or publicity pertaining to distribution of the
software without specific, written prior permission.
M.I.T. makes no representations about the suitability of
this software for any purpose.  It is provided "as is"
without express or implied warranty.

*/

#include <server/server.h>
#include <portable/portable.h>

#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <sys/param.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#ifdef SYSV
#include <string.h>
#else
#include <strings.h>
extern char *strchr();
#endif

#ifdef SUN_SECURE_RPC
#include <rpc/rpc.h>
#endif SUN_SECURE_RPC

#undef NULL
#include <stdio.h>
#include <X11/X.h>
#include <Xau/Xauth.h>

#include <NeWS/PostScript.h>

extern unsigned long inet_addr();

typedef struct {
    int af, xf;
} FamilyMap;

static FamilyMap familyMap[] = {
#ifdef AF_DECnet
    {AF_DECnet, FamilyDECnet},
#endif
#ifdef AF_CHAOS
    {AF_CHAOS, FamilyChaos},
#endif
#ifdef AF_INET
    {AF_INET, FamilyInternet}
#endif
};

#define FAMILIES ((sizeof familyMap)/(sizeof familyMap[0]))
static int XFamily(af)
    int af;
{
    int i;
    for (i=0; i<FAMILIES; i++)
	if (familyMap[i].af == af)
	    return familyMap[i].xf;
    return -1;
}

/*
 * REMINDJDN
 * This DNETCONN stuff is bogus. It's left over from the MIT
 * sample server code. We need to change this to work with
 * Sun's dni DECNET stuff.
 */

/*
 * get_hostname - Given an internet address, return a name (CHARON.MIT.EDU)
 * or a string representing the address (18.58.0.13) if the name cannot
 * be found.
 */

char * get_hostname(family, length, pAddr)
    int                 family;
    int                 length;        /* of bytes in pAddr */
    unsigned char       *pAddr;
{


  struct hostent *hp = NULL;
  char *inet_ntoa();
#ifdef DNETCONN
  struct nodeent *np;
  static char nodeaddr[16];
#endif DNETCONN

  if (family == FamilyInternet) {
    if ((hp = gethostbyaddr ((char *) pAddr, length, AF_INET)))
      return (hp->h_name);
    else return (inet_ntoa(*((struct in_addr *)pAddr)));
  }
#ifdef DNETCONN
  if (family == FamilyDECnet) {
    if (np = getnodebyaddr(pAddr, length, AF_DECnet)) {
      sprintf(nodeaddr, "%s::", np->n_name);
    } else {
      sprintf(nodeaddr, "%s::", dnet_htoa(pAddr));
    }
    return(nodeaddr);
  }
#endif DNETCONN
#ifdef SUN_SECURE_RPC
  if (family == FamilySunSecureRPC) {
    static char netname[120]; /* < MAXNETNAMELEN + 1 */

    if (length >= sizeof(netname))
	return (NULL);
    memcpy(netname, pAddr, length);
    netname[length] = '\0';
    return (netname);
  }
#endif SUN_SECURE_RPC

  return (NULL);
}

/*
 * get_hostaddress - return an internet address given
 * either a name (CHARON.MIT.EDU) or a string with the raw
 * address (18.58.0.13)
 */
int
get_hostaddress(name, family, length, pAddr )
    char		*name;
    int                 *family;
    int                 *length;        /* of bytes in *pAddr */
    unsigned char       **pAddr;

{
  struct hostent *hp;
  static struct in_addr addr;	/* so we can point at it */
#ifdef DNETCONN
  struct dn_naddr *dnaddrp;
  struct nodeent *np;
  char *cp;
  static struct dn_naddr dnaddr;
#endif DNETCONN

#ifdef DNETCONN
  if ((cp = strchr (name, ':')) && (*(cp + 1) == ':')) {
    *cp = '\0';
    *family = FamilyDECnet;
    if (dnaddrp = dnet_addr(name)) {
      dnaddr = *dnaddrp;
    } else {
      if ((np = getnodebyname (name)) == NULL)
	return (0);
      dnaddr.a_len = np->n_length;
      memcpy (dnaddr.a_addr, np->n_addr, np->n_length);
    }
    *length = dnaddr.a_len;
    *pAddr = (unsigned char *)&dnaddr.a_addr;
    return(1);	/* Found it */
  }
#endif DNETCONN
#ifdef SUN_SECURE_RPC
    /*
     * If it has an '@',  its a netname
     */
    if (strchr(name, '@')) {
        *family = FamilySunSecureRPC;
        *length = strlen(name);
        *pAddr = (unsigned char *)name;
        return 1;
    }
#endif SUN_SECURE_RPC
  /*
   * First see if inet_addr() can grok the name; if so, then use it.
   */
  if ((addr.s_addr = inet_addr(name)) != -1) {
    *family = FamilyInternet;
    *length = sizeof(addr.s_addr);
    *pAddr = (unsigned char *)&addr.s_addr;
    return(1);	/* Found it */
  } 
  /*
   * Is it in the namespace?
   */
  else if (((hp = gethostbyname(name)) == (struct hostent *)NULL)
       || hp->h_addrtype != AF_INET) {
    return (0);		/* Sorry, you lose */
  } else {
    *family = XFamily(hp->h_addrtype);
    *length = hp->h_length;
    *pAddr = (unsigned char *)hp->h_addr;
    return (1);	/* Found it. */
  }
}

static char *authorization_file;

InitAuthorizations(file_name)
    char *file_name;
{
    authorization_file = file_name;
}

/*
 * Initialize X and NeWS client authorization.
 * This operator is called from NeWS/authorize.ps.
 */
void
osi_initauthorization()
{
    static int already;

    if (already)
	return;
    already = 1;

    /*
     * If any authorization records were read then
     * don't add anyone, including our local host,
     * to the host-based access list (HostRegistry).
     */
    if (!LoadAuthorization())
	LoadHosts();
}


/*
 * Reads the X-style authorization file passed to the server
 * through the -auth command line option.
 */
int
LoadAuthorization ()
{
    FILE    *f;
    Xauth   *auth;
    int     i;
    int     count = 0;
    struct object *ClassAuthorization;
    struct object true_obj;

    if (!authorization_file)
        return 0;
    f = fopen (authorization_file, "r");
    if (!f)
        return 0;
    /*
     * Lookup up ClassAuthorization in systemdict.
     */
    ClassAuthorization = find_object_in_dictionary(new_name_from_str("ClassAuthorization"),
	system_dictionary);
    safe_lookup(ClassAuthorization, "ClassAuthorization", "systemdict");
    set_boolean_object(&true_obj, TRUE);

    while (auth = XauReadAuth (f)) {
	/*
	 * Enable the authorization method and initialize
	 * data for it, if any.
	 */
	    if (auth->name_length == 18 && !memcmp(auth->name, "MIT-MAGIC-COOKIE-1", 18)) {
	    struct object cookie;

	    /*
	     * REMIND
	     * Should check for out-of-memory.
	     */
	    (void)new_composite(NO_POOL, &cookie, string_type, auth->data_length,
		auth->data, nulldict);

	    /*
	     * Set the value of ServerMagicCookie.
	     */
	    define_object_in_dictionary(new_name_from_str("ServerMagicCookie"), cookie,
		dict_of(*ClassAuthorization), (ENTITY *)0);

	    /*
	     * Enable MIT-MAGIC-COOKIE-1 authorization.
	     */
	    define_object_in_dictionary(new_name_from_str("EnableMITMagicCookie?"),
		true_obj, dict_of(*ClassAuthorization), (ENTITY *)0);
	    count++;

	}
#ifdef SUN_SECURE_RPC
	else if (auth->name_length == 14 && !memcmp(auth->name, "SUN-SECURE-RPC", 14)) {
	    /*
	     * Enable SUN-SECURE-RPC authorization.
	     */
	    define_object_in_dictionary(new_name_from_str("EnableSunSecureRPC?"),
		true_obj, dict_of(*ClassAuthorization), (ENTITY *)0);
	    LoadNetNames(auth->data, auth->data_length);
	    count++;
	}
#endif SUN_SECURE_RPC
        XauDisposeAuth (auth);
    }
    fclose (f);
    return count;
}


/*
 * Reads /etc/X?.hosts and initializes HostRegistry.
 */
int
LoadHosts()
{
    char                hostname[120];	/* > MAXHOSTNAMELEN + 1 */
    char                fname[32];
    FILE *		fd;
    char *		ptr;
    extern int		connection_number;
    struct object *	ClassAuthorization;
    struct object *	HostRegistry;
    struct object 	true_obj;
    struct hostent *	hp;
    int			i;

    /*
     * Lookup up HostRegistry in ClassAuthorization.
     */
    ClassAuthorization = find_object_in_dictionary(new_name_from_str("ClassAuthorization"),
	system_dictionary);
    safe_lookup(ClassAuthorization, "ClassAuthorization", "systemdict");
    HostRegistry = find_object_in_dictionary(new_name_from_str("HostRegistry"),
	dict_of(*ClassAuthorization));
    safe_lookup(HostRegistry, "HostRegistry", "ClassAuthorization");
    set_boolean_object(&true_obj, TRUE);

    /*
     * First, add our local hostname and it's aliases.
     */
    if (gethostname(hostname, sizeof(hostname)) == -1)
	perror("XNeWS: gethostname: ");
    else {
	int add_hostname=1;

	hostname[MAXHOSTNAMELEN] = '\0';

	/* There is a problem with just adding components from hostent structure, 
	   namely some people run NIS without the hosts map, and for them, name
	   returned by gethostname may not be in the list returned by gethostbyname. 
	   So, we have to add name as returned by gethostname to the dictionary,
	   HostRegistry. rmtc.central does just that.    micky */

	hp = gethostbyname(hostname);
	if (hp) {
	    if (strcmp(hostname, hp->h_name) == 0)
		add_hostname = 0;
	    define_object_in_dictionary(new_name_from_str(hp->h_name), true_obj,
		dict_of(*HostRegistry), (ENTITY *)0);
	    for (i=0; hp->h_aliases[i]; i++) {
		if (strcmp(hostname, hp->h_aliases[i]) == 0)
			add_hostname = 0;
		define_object_in_dictionary(new_name_from_str(hp->h_aliases[i]), true_obj,
		    dict_of(*HostRegistry), (ENTITY *)0);
	    }
	}
	if (add_hostname)
	    define_object_in_dictionary(new_name_from_str(hostname), true_obj,
		dict_of(*HostRegistry), (ENTITY *)0);
    }

    /*
     * Add "localhost".
     */
    define_object_in_dictionary(new_name_from_str("localhost"), true_obj,
	dict_of(*HostRegistry), (ENTITY *)0);

    sprintf(fname, "/etc/X%d.hosts", connection_number);
    if (fd = fopen (fname, "r")) {
        while (fgets (hostname, sizeof (hostname), fd)) {
            if (ptr = strchr(hostname, '\n'))
                *ptr = 0;

	    /*
	     * If it has an '@' in the name then we assume it is a
	     * SUN-SECURE-RPC netname. We don't want to add netnames
	     * here.
	     */
            if (strchr(hostname, '@'))
		continue;

	    /*
	     * Add the name into the HostRegistry dictionary.
	     */
	    define_object_in_dictionary(new_name_from_str(hostname), true_obj,
		dict_of(*HostRegistry), (ENTITY *)0);
	}
        fclose (fd);
    }
}


#ifdef SUN_SECURE_RPC
/*
 * Reads /etc/X?.hosts and initializes NetuserRegistry
 * dictionary in ClassAuthorization.
 */
int
LoadNetNames(data, len)
    char *data;
    int len;
{
    char                hostname[120];
    char		netname[MAXNETNAMELEN + 1];
    char                fname[32];
    FILE                *fd;
    char                *ptr;
    extern int		connection_number;
    struct object *ClassAuthorization;
    struct object *NetuserRegistry;
    struct object true_obj;

    /*
     * Lookup up NetuserRegistry in ClassAuthorization.
     */
    ClassAuthorization = find_object_in_dictionary(new_name_from_str("ClassAuthorization"),
	system_dictionary);
    safe_lookup(ClassAuthorization, "ClassAuthorization", "systemdict");
    NetuserRegistry = find_object_in_dictionary(new_name_from_str("NetuserRegistry"),
	dict_of(*ClassAuthorization));
    safe_lookup(NetuserRegistry, "NetuserRegistry", "ClassAuthorization");
    set_boolean_object(&true_obj, TRUE);

    /* 
     * REMIND
     * What should we do if the name is too long? It's
     * probably bogus.
     *
     * Add the netname passed in to us from the X authority
     * file as the first netuser. This is our "real"
     * user.
     */
    if (len <= MAXNETNAMELEN) {
	memcpy(netname, data, len);
	netname[len] = '\0';
	define_object_in_dictionary(new_name_from_str(netname), true_obj,
	    dict_of(*NetuserRegistry), (ENTITY *)0);
    }

    /*
     * REMIND
     * We're in trouble if we can't lookup our own netname.
     * Also, should we even do this? Maybe only add the entry
     * in the data field from the authority file?
     *
     * Add our own netname.
     */
    if (getnetname(netname)) {
	netname[MAXNETNAMELEN] = '\0'; /* paranoia */
        define_object_in_dictionary(new_name_from_str(netname), true_obj,
	    dict_of(*NetuserRegistry), (ENTITY *)0);
    }

    sprintf(fname, "/etc/X%d.hosts", connection_number);
    if (fd = fopen (fname, "r")) {
        while (fgets (hostname, sizeof (hostname), fd)) {
            if (ptr = strchr(hostname, '\n'))
                *ptr = 0;

	    /*
	     * If it has an '@' in the name then we assume it is a
	     * SUN-SECURE-RPC netname.
	     */
            if (!strchr(hostname, '@'))
		continue;

	    /*
	     * Add the name into the NetuserRegistry dictionary.
	     */
	    define_object_in_dictionary(new_name_from_str(hostname), true_obj,
		dict_of(*NetuserRegistry), (ENTITY *)0);
	}
        fclose (fd);
    }
}


/*
 * takes a message and len and either returns a cooked credential including
 * netname and a session key for further encryption why is why it didn't work
 * or AUTH_OK if it worked.
 */
struct authdes_cred *
authdes_ezdecode(inmsg, len, why)
        char           *inmsg;
        int             len;
        enum auth_stat *why;
{
        struct rpc_msg  msg;
        char            cred_area[MAX_AUTH_BYTES];
        char            verf_area[MAX_AUTH_BYTES];
	char		*temp_inmsg;
        struct svc_req  r;
	bool_t		res0, res1;
        XDR             xdr;
        SVCXPRT         xprt;

	temp_inmsg = malloc(len);
	bcopy(inmsg, temp_inmsg, len);

        memset(&msg, 0, sizeof(msg));
        memset(&r, 0, sizeof(r));

        msg.rm_call.cb_cred.oa_base = cred_area;
        msg.rm_call.cb_verf.oa_base = verf_area;
        *why = AUTH_FAILED;

        if ((r.rq_clntcred = (caddr_t) Xalloc(MAX_AUTH_BYTES)) == NULL)
            goto bad1;
        r.rq_xprt = &xprt;

        /* decode into msg */
	res0 = xdr_opaque_auth(&xdr, &(msg.rm_call.cb_cred));
	res1 = xdr_opaque_auth(&xdr, &(msg.rm_call.cb_verf));
	if ( ! (res0 && res1) )
		goto bad2;

        /* do the authentication */

        r.rq_cred = msg.rm_call.cb_cred;        /* read by opaque stuff */
        if (r.rq_cred.oa_flavor != AUTH_DES) {
                *why = AUTH_TOOWEAK;
                goto bad2;
        }
        if ((*why = _authenticate(&r, &msg)) != AUTH_OK) {
                goto bad2;
        }
        return ((struct authdes_cred *) r.rq_clntcred);

bad2:
        Xfree(r.rq_clntcred);
bad1:
        return ((struct authdes_cred *) NULL);
}


/*
 * Take a string with an encrypted credential, decrypt it
 * and hand back a string with the decrypted netname in it.
 */
char *
osi_sunsecurerpcdecrypt(data, len)
    char *data;
    int len;
{
    enum auth_stat why;
    struct authdes_cred *cred;

    cred = authdes_ezdecode(data, len, &why);

    if (why != AUTH_OK)
	return (char *)0;
    else
        return cred->adc_fullname.name;

}

#endif SUN_SECURE_RPC


