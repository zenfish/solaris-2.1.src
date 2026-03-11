#ident "@(#)access.c	1.30 92/02/26 LIBNPSISUN DEC/MIT"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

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

/*
**	Sun operating system interface routines
**	Some contents of this file taken from clients/xhost/xhost.c
*/

#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <sys/param.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>

#include <string.h>

extern char *strchr();

#ifdef SUN_SECURE_RPC
#include <rpc/rpc.h>
#endif SUN_SECURE_RPC

#ifndef SYSV
#    undef NULL
#endif SYSV

#include <stdio.h>
#include <X11/X.h>
#include <Xau/Xauth.h>

/*
 * This UGLY hack is to undef the param.h versions of these macros.
 */
#undef roundup
#undef btop
#include <NeWS/PostScript.h>

/*  DECnet stuff */

#ifdef DNETCONN
typedef unsigned char Utiny;
typedef unsigned short Ushort;
#include <sys/fcntl.h>
#include <X11/nodename.h>
#include <X11/comstats.h>
#include <X11/nmdefs.h>
char *getnodebyname();
char *getnodename();
char *dnet_ntoa();
#endif

#ifdef DNETSVR4
extern struct hostent *(*dnet_gethostbyname)();
extern struct hostent *(*dnet_gethostbyaddr)();
extern char *(*dnet_ntoa)();
#endif

extern unsigned long inet_addr();
extern char *inet_ntoa();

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

static int alreadyInited;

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
 *  The DNETCONN stuff has been changed to work with Sun's
 *  Sunlink DNI.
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
#ifdef DNETCONN
  static char *nodename;
  int dniaddr;
  unsigned char b1,b2;
#endif DNETCONN

  if (family == FamilyInternet) {
    if ((hp = gethostbyaddr ((char *) pAddr, length, AF_INET)))
      return (hp->h_name);
    else return (inet_ntoa(*((struct in_addr *)pAddr)));
  }
#ifdef DNETSVR4
  if (family == FamilyDECnet && dnet_gethostbyaddr && dnet_ntoa) {
    u_short addr;

    if (hp = (struct hostent *)(*dnet_gethostbyaddr)((char *)pAddr, length,
AF_DECnet))
        return(hp->h_name);
    else
        return(char *)((*dnet_ntoa)((char * )pAddr));
  }
#endif

#ifdef DNETCONN
  if (family == FamilyDECnet) {
    nodename = (char *)malloc(10);
    b1 = *pAddr;
    b2 = *++pAddr;
    dniaddr = b1 << 8 | b2;
    sprintf(nodename, "%d", dniaddr);
    return(nodename);
  }
#endif DNETCONN
#ifdef SUN_SECURE_RPC
  if (family == FamilySunSecureRPC) {
    static char netname[120]; /* < MAXNETNAMELEN + 1 */

    if (length >= sizeof(netname))
	return (NULL);
    xnewscopy(netname, (char*)pAddr, length);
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

#ifdef DNETSVR4
  if (!strchr(name, '.') && isdigit(name[0]) && dnet_gethostbyaddr){
    u_short addr = atoi(name);
    *family = FamilyDECnet;
     if (hp = (struct hostent *)(*dnet_gethostbyaddr)(&addr,2,AF_DECnet)) {
        *pAddr = (u_char *)hp->h_addr_list[0];
        *length = hp->h_length;
        return(1);
     }
     else
        return(0);
  }
#endif

#ifdef DNETCONN
  if (!strchr(name, '.') && isdigit(name[0])) {
    *family = FamilyDECnet;
     if (*pAddr = (unsigned char *)getnodebyname (name))
        return(1);
     else
        return(0);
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


#ifdef DNETCONN
/* input:  DECnet node name or node address in ascii format  */
/* returns: pointer to bytes containing DECnet address */
/*  in (area * 1024 +node) format  */
/* ex.  8.31    ( 8 * 1024 + 31 ) = 8223 */

char *getnodebyname(nodename)
        char *nodename;
{
    int ll, ret;
    M_Snt data;
    char *nodeaddr;
 
    nodeaddr = (char *)malloc(2);
    if ((ll = open("/dev/dninm", O_RDWR)) == -1) {
      osi_server_message(MESSAGE_WARNING,"Cannot open /dev/dnim. Is this machine configured to support DNI?");
      return(0);
    }
 
     if (isalpha(nodename[0]) && strlen(nodename) < 7){
            strcpy(&data.m_snt_c.mc_en[0], nodename);
            data.m_snt_c.mc_nn = 0;
     }
     else if (isdigit(nodename[0])) {/* must be node number in ascii*/
	    data.m_snt_c.mc_nn = atoi(nodename);
            data.m_snt_c.mc_en[0] = 0;
     }
     else
         return(0);
    if ((ret = ioctl((int)ll, NMARS_READ_SNT, (char *)&data)) != 0) {
        osi_server_message(MESSAGE_WARNING,"Cannot ioctl(NMARS_READ_SNT) /dev/dnim: %m");
        return (0);
    }
 
    if (data.m_snt_c.mc_nn == 0)
        return(0);
    xnewscopy(nodeaddr, &data.m_snt_c.mc_nn, 2);
    close (ll);
    return (nodeaddr);
}

/* input:  DECnet node address in ascii format ( area * 1024 +node)  */
/* ex.  8.31  ( 8 * 1024 + 31 ) = 8223 */
/* returns: node name */ 

char *getnodename(nodename)
        char *nodename;
{
    int ll, ret;
    M_Snt data;
 
    if (isdigit(nodename[0])) {/* must be node number in ascii*/
	   data.m_snt_c.mc_nn = atoi(nodename);
       data.m_snt_c.mc_en[0] = 0;
    }
    else
        return(0);

    if ((ll = open("/dev/dninm", O_RDWR)) == -1) {
      osi_server_message(MESSAGE_WARNING,"Cannot open /dev/dnim. Is this machine configured to support DNI?");
      return(0);
    }
 
    if ((ret = ioctl((int)ll, NMARS_READ_SNT, (char *)&data)) != 0) {
        osi_server_message(MESSAGE_WARNING,"Cannot ioctl(NMARS_READ_SNT) /dev/dnim: %m");
        return (0);
    }
 
    if (data.m_snt_c.mc_nn == 0)
        return(0);
    close (ll);
    strcat(data.m_snt_c.mc_en, "::");
    return (data.m_snt_c.mc_en);
}

/* input: pointer to char of bytes containing the node addres */
/* in (area * 1024 + node ) format. */
/* returns: node name in above format */

char *dnet_ntoa(nodeaddr)
   char *nodeaddr;
{
    unsigned char b1,b2;
    int dniaddr;
    char *name;

    name = (char *)malloc(7);
    b1 = *nodeaddr;
    b2 = *++nodeaddr;
    dniaddr = b1 << 8 | b2;
    sprintf(name,"%d",dniaddr);
    return(name);
}
#endif /* DNETCONN */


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

    if (alreadyInited)
		return;

    /*
     * If any authorization records were read then
     * don't add anyone, including our local host,
     * to the host-based access list (HostRegistry).
     */
    if (!LoadAuthorization())
		LoadHosts();
    alreadyInited = 1;
}

/* Remove all entries from the dictionary, called with either HostRegistry or
 * NetuserRegistry. Invoked in response to a SIGHUP, usually sent by 
 * xdm/owlogin to ask the server to reinitialize its authorization entries.
 */

ResetAuth()
{
  struct object key, value;
  DictEnumState es;
  struct object *ClassAuthorization, *NeWSPackage;
  struct object *NetuserRegistry, *HostRegistry, *dictobj;
  struct _keys {
    struct object key;
    struct _keys *next;
  } *Keys, *keysp, *temp;
  
  /*
   * Lookup up ClassAuthorization in the NeWS package.
   */
  NeWSPackage=(struct object *) find_package(new_name_from_str("NeWS"), 3, 0);
  safe_lookup(NeWSPackage, "NeWS", "PackageDirectory");
  ClassAuthorization =
    FindObjectInDict(new_name_from_str("ClassAuthorization"),
		     dict_of(*NeWSPackage));
  safe_lookup(ClassAuthorization, "ClassAuthorization", "NeWS Package");

  /*
   * Lookup up NetuserRegistry and HostRegistry in ClassAuthorization.
   */
  NetuserRegistry = FindObjectInDict(new_name_from_str("NetuserRegistry"),
				     dict_of(*ClassAuthorization));
  safe_lookup(NetuserRegistry, "NetuserRegistry", "ClassAuthorization");
  HostRegistry = FindObjectInDict(new_name_from_str("HostRegistry"),
				  dict_of(*ClassAuthorization));
  safe_lookup(HostRegistry, "HostRegistry", "ClassAuthorization");


  for (dictobj=HostRegistry ; ; dictobj=NetuserRegistry) {
    Keys = (struct _keys *)0;
    es = DictEnumInit(dict_of(*dictobj));
    while (DictEnumNext(&key, &value, &es)) {
      keysp = Keys;
      if (!keysp) {
	keysp = Keys = (struct _keys *)malloc(sizeof(struct _keys));
	Keys->next = (struct _keys *)0;
	Keys->key = key;
      } else {
	while (keysp->next) keysp = keysp->next;
	keysp->next = temp = (struct _keys *)malloc(sizeof(struct _keys));
	temp->key = key;
	temp->next = (struct _keys *)0;
      }
    }
    while (Keys) {
      DeleteObjectFromDict(Keys->key, dict_of(*dictobj));
      Keys = Keys->next;
    }
    if (dictobj == NetuserRegistry)
      return;
  }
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
    struct object *ClassAuthorization, *NeWSPackage;
    struct object true_obj;

    if (!authorization_file)
        return 0;
    f = fopen (authorization_file, "r");
    if (!f)
        return 0;
    /*
     * Lookup up ClassAuthorization in the NeWS package.
     */
    NeWSPackage=(struct object *) find_package(new_name_from_str("NeWS"), 3, 0);
    safe_lookup(NeWSPackage, "NeWS", "PackageDirectory");
    ClassAuthorization =
	FindObjectInDict(new_name_from_str("ClassAuthorization"),
	dict_of(*NeWSPackage));
    safe_lookup(ClassAuthorization, "ClassAuthorization", "NeWS Package");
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
		auth->data);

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
	else if (auth->name_length == 9 && !memcmp(auth->name, "SUN-DES-1", 9)) {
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


int
osi_getnamefromaddr(ee)
register struct execution_environment *ee;
{
  register struct object *addr;
  register unsigned char *string;
  register struct object *data;
  register struct corpus *c;
  struct object ret_obj;
  static char ret[30];
  struct hostent *hp;
  u_long netlong;
  char *node;
  static char inetarg[30];

  check_ostackunderflow(1);
  addr = ee->ostack_ptr-1;

  if (!is_string_type(addr->type))
    declare_error(typecheck);

  string = corpus_of(*addr)->corpus.string.chars +
    addr->value.substring.start;

  /* jw - if same as the last inet, skip forward */
  if (strncmp(inetarg, (char *)string, addr->value.substring.length)) {
    strncpy(inetarg, (char *)string, addr->value.substring.length);  
    inetarg[addr->value.substring.length] = '\0';

    netlong = inet_addr(inetarg);
    if (strchr((char *)inetarg, '.') != NULL) {
      /* It is a inet address, in internet format */

loop:
	errno = 0;
      hp = gethostbyaddr((char *)&netlong, 4, AF_INET);
      if (!hp) {
		if (errno == EINTR)
			goto loop;
		else
      		declare_error(invalidaccess);
      } else 
        strcpy(ret, hp->h_name);
    }
#ifdef DNETSVR4
    else if (dnet_gethostbyaddr && (hp = (struct hostent *)(*dnet_gethostbyaddr)(inetarg, 2, AF_DECnet)))
        strcpy(ret, hp->h_name);
#endif

#ifdef DNETCONN

    else if (node = getnodename(inetarg))
      strcpy(ret, node);

#endif /* DNETCONN */
    else
      declare_error(invalidaccess);

  } /* strncmp() */

  if ((c = new_composite(current_pool, &ret_obj, string_type,
		      strlen(ret), ret)) == NULL)
      declare_error(VMerror);

  data = ee->ostack_ptr - 1;
  object_decref(data);
  *data = ret_obj;
  JUMP_OLD;
}

int
osi_getaddrfromname(ee)
register struct execution_environment *ee;
{
  register struct object *addr;
  register unsigned char *string;
  register struct object *data;
  register struct corpus *c;
  struct object ret_obj;
  char ret[30];
  char hostname[30];
  struct hostent *hp;
  char *cp;
  char *nodeaddr;
  extern char* index();

  check_ostackunderflow(1);
  addr = ee->ostack_ptr-1;

  if (!is_string_type(addr->type))
    declare_error(typecheck);

  string = corpus_of(*addr)->corpus.string.chars +
    addr->value.substring.start;
  strncpy(hostname, (char *)string, addr->value.substring.length);
  hostname[addr->value.substring.length] = '\0';

#ifdef DNETSVR4
  if ((cp = strchr (hostname, ':')) && (*(cp + 1) == ':') && dnet_gethostbyname ) {
    *cp = '\0';
    if ((hp = (struct hostent *)(*dnet_gethostbyname)(hostname)) == NULL){
          osi_server_message(MESSAGE_WARNING,
                "Unble to get node name for \"%s::\"\n",hostname);
          return 0;
    }
       sprintf(ret,"%d",*(u_short *)hp->h_addr_list[0]);
 
    if ((c = new_composite(current_pool, &ret_obj, string_type,
                      strlen(ret), ret)) == NULL)
      declare_error(VMerror);
       
    data = ee->ostack_ptr - 1;
    object_decref(data);
    *data = ret_obj;
    JUMP_OLD;
  }    
#endif

#ifdef DNETCONN
  if ((cp = index (hostname, ':')) && (*(cp + 1) == ':')) {
    *cp = '\0';
    if ((nodeaddr = getnodebyname (hostname)) == NULL) {
          osi_server_message(MESSAGE_WARNING, "Unble to get node name for \"%s::\"\n",hostname);
          return 0;
    }
      strcpy(ret, dnet_ntoa(nodeaddr));

    if ((c = new_composite(current_pool, &ret_obj, string_type,
		      strlen(ret), ret)) == NULL)
      declare_error(VMerror);

    data = ee->ostack_ptr - 1;
    object_decref(data);
    *data = ret_obj;
    JUMP_OLD;
  }
#endif /* DNETCONN */

loop:
  errno = 0;
  if (hp = gethostbyname(hostname)) {
    strcpy(ret, inet_ntoa(hp->h_addr_list[0]));
    if ((c = new_composite(current_pool, &ret_obj, string_type,
		      strlen(ret), ret)) == NULL)
      declare_error(VMerror);

    data = ee->ostack_ptr - 1;
    object_decref(data);
    *data = ret_obj;
    JUMP_OLD;
  } 
  else {
	if (errno == EINTR)
		goto loop;
	else
		declare_error(invalidaccess);
  }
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
    struct object	*ClassAuthorization, *NeWSPackage;
    struct object	*HostRegistry;
    struct object 	true_obj;
    struct hostent *	hp;
    int			i;

    /*
     * Lookup up HostRegistry in ClassAuthorization.
     */
    NeWSPackage=(struct object *) find_package(new_name_from_str("NeWS"), 3, 0);
    safe_lookup(NeWSPackage, "NeWS", "PackageDirectory");
    ClassAuthorization =
	FindObjectInDict(new_name_from_str("ClassAuthorization"),
	dict_of(*NeWSPackage));
    safe_lookup(ClassAuthorization, "ClassAuthorization", "NeWS Package");
    HostRegistry =
	FindObjectInDict(new_name_from_str("HostRegistry"),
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
           for (i=0; hp->h_addr_list[i]; i++)
          define_object_in_dictionary(
	      new_name_from_str(inet_ntoa(hp->h_addr_list[i])),true_obj,
              dict_of(*HostRegistry), (ENTITY *)0);
      }
    }

    /*
     * Add "localhost".
     */
    define_object_in_dictionary(new_name_from_str("127.0.0.1"), true_obj,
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
         * Add the inetaddr into the HostRegistry dictionary.
         */
		/* Under jup pre-beta1, gethostbyname can return non-null values for invalid
		   hostnames. eg. gethostbyname("") => non-nil and an inet addr of 0.0.0.0 
		   Remove checks when bug is fixed. 1080361 */
            hp = gethostbyname(hostname);
		if (hp) {
            	for(i=0;hp->h_addr_list[i];i++) {
				char dot_not[15];
				int t1, t2,t3,t4;

				strcpy(dot_not, inet_ntoa(hp->h_addr_list[i]));
				sscanf(dot_not,"%d.%d.%d.%d",&t1,&t2,&t3,&t4);
				if (t1==0 && t2==0 && t3==0 && t4==0) {
				  osi_server_message(MESSAGE_WARNING,"Ill-formed/Invalid hostname >%s< in %s\n", hostname, fname);
				  continue;
				}
              		define_object_in_dictionary(
              			new_name_from_str(dot_not),true_obj,
              			dict_of(*HostRegistry), (ENTITY *)0);
			}
		} else
	  		osi_server_message(MESSAGE_WARNING,"Ill-formed/Invalid hostname >%s< in %s\n", 
					hostname, fname);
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
    struct object *ClassAuthorization, *NeWSPackage;
    struct object *NetuserRegistry;
    struct object true_obj;

    /*
     * Lookup up ClassAuthorization in the NeWS package.
     */
    NeWSPackage=(struct object *) find_package(new_name_from_str("NeWS"), 3, 0);
    safe_lookup(NeWSPackage, "NeWS", "PackageDirectory");
    ClassAuthorization =
	FindObjectInDict(new_name_from_str("ClassAuthorization"),
	dict_of(*NeWSPackage));
    safe_lookup(ClassAuthorization, "ClassAuthorization", "NeWS Package");


    /*
     * Lookup up NetuserRegistry in ClassAuthorization.
     */
    NetuserRegistry = FindObjectInDict(new_name_from_str("NetuserRegistry"),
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
	xnewscopy(netname, data, len);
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
	xnewscopy(temp_inmsg, inmsg, len);

        memset((char*)&msg, 0, sizeof(msg));
        memset((char*)&r, 0, sizeof(r));

        msg.rm_call.cb_cred.oa_base = cred_area;
        msg.rm_call.cb_verf.oa_base = verf_area;
        *why = AUTH_FAILED;
	xdrmem_create(&xdr, temp_inmsg, len, XDR_DECODE);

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
#ifdef SYSV
	/* libnsl from prebeta1 onwards has double underscores for private routines */
        if ((*why = __authenticate(&r, &msg)) != AUTH_OK) {
#else
        if ((*why = _authenticate(&r, &msg)) != AUTH_OK) {
#endif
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


