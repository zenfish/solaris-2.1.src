#ident "@(#)auth.c	1.7 91/04/19 OWLOGIN SMI"


/*
 * Copyright (c) 1990,1991 by Sun Microsystems, Inc.
 */


/*
 * $XConsortium: auth.c,v 1.17 89/12/14 09:42:18 rws Exp $
 *
 * Copyright 1988 Massachusetts Institute of Technology
 *
 * Permission to use, copy, modify, and distribute this software and its
 * documentation for any purpose and without fee is hereby granted, provided
 * that the above copyright notice appear in all copies and that both that
 * copyright notice and this permission notice appear in supporting
 * documentation, and that the name of M.I.T. not be used in advertising or
 * publicity pertaining to distribution of the software without specific,
 * written prior permission.  M.I.T. makes no representations about the
 * suitability of this software for any purpose.  It is provided "as is"
 * without express or implied warranty.
 *
 * Author:  Keith Packard, MIT X Consortium
 */


#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <X11/X.h>
#include <X11/Xos.h>
#include <string.h>
#include <memory.h>

#include "misc.h"

#define TRUE 1
#define FALSE 0
  
extern int InitMITAuth();
extern Xauth *GetMITAuth();
extern int InitSunDESAuth();
extern Xauth *GetSunDESAuth();

static void DefineLocal();
static void setAuthNumber();
static void writeAuth();
static void DefineSelf();

void setenv();
extern int runAsRoot;

struct AuthProtocol {
  int  name_length;
  char		*name;
  int		(*InitAuth)();
  Xauth		*(*GetAuth)();
  int		(*GetXdmcpAuth)();
  int		inited;
};

struct addrList {
  unsigned short	family;
  unsigned short	address_length;
  char	*address;
  unsigned short	number_length;
  char	*number;
  struct addrList	*next;
};

static struct addrList	*addrs;

static struct AuthProtocol AuthProtocols[] = {
	{
		(int) 18,	"MIT-MAGIC-COOKIE-1",
		InitMITAuth, GetMITAuth, NULL,
	},
	{
		(unsigned short) 9, "SUN-DES-1",
		InitSunDESAuth, GetSunDESAuth, NULL,
	},
};


static int
binaryEqual (a, b, len)
    char	*a, *b;
    int	len;
{
    while (len-- > 0)
	if (*a++ != *b++)
	    return 0;
    return 1;
}


static int
checkAddr (family, address_length, address, number_length, number)
    int	family;
    unsigned short	address_length, number_length;
    char	*address, *number;
{
    struct addrList	*a;
  
    for (a = addrs; a; a = a->next) {
	if (a->family == family &&
		a->address_length == address_length &&
		binaryEqual (a->address, address, address_length) &&
		a->number_length == number_length &&
		binaryEqual (a->number, number, (int) number_length)) {
	    return 1;
	}
    }
    return 0;
}


static void
saveAddr (family, address_length, address, number_length, number)
    unsigned short	family;
    unsigned short	address_length, number_length;
    char	*address, *number;
{
    struct addrList	*new;
  
    if (checkAddr ((int)family, address_length, address, number_length, number))
	return;
    new = (struct addrList *) malloc (sizeof (struct addrList));
    if (!new) {
	LogWarning("saveAddr (%m)");
	return;
    }
    if ((new->address_length = address_length) > 0) {
	new->address = (char *) malloc (address_length);
	if (!new->address) {
	    LogWarning("saveAddr (%m)");
	    free ((char *) new);
	    return;
	}
	memcpy (new->address, address, (int) address_length);
    } else
	new->address = 0;
    if ((new->number_length = number_length) > 0) {
	new->number = (char *) malloc (number_length);
	if (!new->number) {
	    LogWarning("saveAddr (%m)");
	    free (new->address);
	    free ((char *) new);
	    return;
	}
	memcpy (new->number, number, (int) number_length);
    } else
	new->number = 0;
    new->family = family;
    new->next = addrs;
    addrs = new;
    return;
}


static void
writeLocalAuth (file, auth, name)
    FILE	*file;
    Xauth	*auth;
    char	*name;
{
    int	fd;

    setAuthNumber (auth, name);
#ifdef TCPCONN
    fd = socket (AF_INET, SOCK_STREAM, 0);
    DefineSelf (fd, file, auth);
    close (fd);
#endif
#ifdef DNETCONN
    fd = socket (AF_DECnet, SOCK_STREAM, 0);
    DefineSelf (fd, file, auth);
    close (fd);
#endif
    DefineLocal (file, auth);
}


static void
writeAddr (family, addr_length, addr, file, auth)
    int	family;
    int	addr_length;
    char	*addr;
    FILE	*file;
    Xauth	*auth;
{
    auth->family = (unsigned short) family;
    auth->address_length = addr_length;
    auth->address = addr;
    writeAuth (file, auth);
}


static void
DefineSelf (fd, file, auth)
     int fd;
     FILE	*file;
     Xauth	*auth;
{
    char		buf[2048];
    struct ifconf	ifc;
    register int	n;
    int 		len;
    char 		*addr;
    int 		family;
    register struct ifreq *ifr;
  
    ifc.ifc_len = sizeof (buf);
    ifc.ifc_buf = buf;
    ioctl (fd, SIOCGIFCONF, (char *) &ifc);

    for (ifr = ifc.ifc_req, n = ifc.ifc_len / sizeof (struct ifreq); --n >= 0;
       ifr++) {
#ifdef DNETCONN
	/*
	 * this is ugly but SIOCGIFCONF returns decnet addresses in
	 * a different form from other decnet calls
	 */
	if (ifr->ifr_addr.sa_family == AF_DECnet) {
	    len = sizeof (struct dn_naddr);
	    addr = (char *)ifr->ifr_addr.sa_data;
	    family = FamilyDECnet;
	} else
#endif
	{
	    if (ConvertAddr (&ifr->ifr_addr, &len, &addr) <= 0)
		continue;

	    if (len == 4 &&
		addr[0] == 127 && addr[1] == 0 &&
		addr[2] == 0 && addr[3] == 1) {
		    continue;
	    }
	    family = FamilyInternet;
	}
	writeAddr (family, len, addr, file, auth);
    }
}


static void
DefineLocal (file, auth)
     FILE	*file;
     Xauth	*auth;
{
  writeAddr (FamilyLocal, strlen (GR.hostname), GR.hostname, file, auth);
}




/* code stolen from server/os/4.2bsd/access.c */
static int
ConvertAddr (saddr, len, addr)
    register struct sockaddr	*saddr;
    int				*len;
    char			**addr;
{
    if (len == 0)
	return (0);
    switch (saddr->sa_family) {
	case AF_UNSPEC:
	    return (0);
#ifdef TCPCONN
	case AF_INET:
	    *len = sizeof (struct in_addr);
	    *addr = (char *) &(((struct sockaddr_in *) saddr)->sin_addr);
	    return (AF_INET);
#endif
      
#ifdef DNETCONN
	case AF_DECnet:
	    *len = sizeof (struct dn_naddr);
	    *addr = (char *) &(((struct sockaddr_dn *) saddr)->sdn_add);
	    return (AF_DECnet);
#endif
	default:
	    break;
    }
    return (-1);
}


static void
setAuthNumber (auth, name)
     Xauth   *auth;
     char    *name;
{
    char	*colon, *malloc ();
    char	*dot, *number;
  
    colon = strrchr (name, ':');
    if (colon) {
	++colon;
	dot = strchr (colon, '.');
	if (dot != NULL)
	    auth->number_length = dot - colon;
	else
	    auth->number_length = strlen (colon);
	number = malloc (auth->number_length + 1);
	if (number) {
	    strncpy (number, colon, (int)auth->number_length);
	    number[auth->number_length] = '\0';
	} else {
	    LogWarning("setAuthNumber (%m)");
	    auth->number_length = 0;
	}
	auth->number = number;
    }
}


static int
openFiles (name, new_name, oldp, newp)
    char	*name, *new_name;
    FILE	**oldp, **newp;
{
    int mask;
  
    strcpy (new_name, name);
    strcat (new_name, "-n");
    mask = umask (0077);
    (void) unlink (new_name);
    *newp = fopen (new_name, "w");
    (void) umask (mask);
    if (!*newp) {
	return 0;
    }
    *oldp = fopen (name, "r");

    return 1;
}


static void
writeAuth (file, auth)
    FILE	*file;
    Xauth	*auth;
{
    saveAddr (auth->family, auth->address_length, auth->address,
	    auth->number_length,  auth->number);
    XauWriteAuth (file, auth);
}


static void
doneAddrs ()
{
    struct addrList	*a, *n;
    for (a = addrs; a; a = n) {
	n = a->next;
	if (a->address)
	    free (a->address);
	if (a->number)
	    free (a->number);
	free ((char *) a);
    }
}


#define NUM_AUTHORIZATION (sizeof (AuthProtocols) / sizeof (AuthProtocols[0]))

static struct AuthProtocol *
findProtocol (name_length, name)
    int  name_length;
    char	    *name;
{
    int	i;
  
    for (i = 0; i < NUM_AUTHORIZATION; i++)
	if (AuthProtocols[i].name_length == name_length &&
		memcmp (AuthProtocols[i].name, name, name_length) == 0) {
	    return &AuthProtocols[i];
	}
    return (struct AuthProtocol *) 0;
}

static Xauth *
GenerateAuthorization (name, name_length, data)
    char *name;
    int	name_length;
    caddr_t data;
{
    struct AuthProtocol	*a;
    Xauth   *auth = 0;
  
    a = findProtocol (name_length, name);
    if (a) {
	if (!a->inited) {
	    (*a->InitAuth) (name_length, name);
	    a->inited = TRUE;
	}
	auth = (*a->GetAuth) (name_length, name, data);
    }
    return auth;
}





static int
SaveServerAuthorization (authFile, auths, count)
    char *authFile;
    Xauth **auths;
    int count;
{
    FILE	*auth_file;
    int		mask;
    int		ret;
    int		i;

    /*
     * Change to real user id, before writing any files
     */
    if (runAsRoot && setreuid(GR.serverUID, -1) == -1) {
	LogWarning("Couldn't set user ID (%m)");
	return FALSE;
    }

    mask = umask (0077);
    (void) unlink (authFile);
    auth_file = fopen (authFile, "w");
    umask (mask);
    if (!auth_file) {
	ret = FALSE;
    } else {
	ret = TRUE;
	for (i = 0; i < count; i++) {
	    if (!XauWriteAuth (auth_file, auths[i]) ||
		fflush (auth_file) == EOF) {
		ret = FALSE;
		break;
	    }
	}
	fclose (auth_file);
    }
    chmod(authFile, S_IREAD);
    if (runAsRoot)
	chown(authFile, GR.serverUID, GR.serverGID);

    /*
     * Revert to super
     */
    if (runAsRoot && setreuid(geteuid(), -1) == -1)
	LogWarning("Couldn't revert user ID (%m)");

    return ret;
}


/*
 * Write out the users authority file.
 */
void
SetUserAuthorization ()
{
    FILE	*old, *new;
    char	home_name[1024], new_name[1024];
    char	*name;
    char	*home;
    char	*envname = 0;
    int	lockStatus;
    Xauth	*entry, **auths;
    int	do_setenv;
    char	**setEnv ();
    extern char *getenv ();
    struct stat	statb;
    int i, magicCookie;
  
    auths = GR.authorizations;
    if (auths != NULL) {
	home = getenv("HOME");
	lockStatus = LOCK_ERROR;
	if (home) {
	    sprintf (home_name, "%s/.Xauthority", home);
	    lockStatus = XauLockAuth (home_name, 1, 2, 10L);
	    if (lockStatus == LOCK_SUCCESS) {
		if (openFiles (home_name, new_name, &old, &new)) {
		    name = home_name;
		    do_setenv = 0;
		} else {
		    XauUnlockAuth (home_name);
		    lockStatus = LOCK_ERROR;
		}	
	    }
	}

	if (lockStatus != LOCK_SUCCESS) {
	    lockStatus = XauLockAuth (GR.tmpAuthFile, 1, 2, 10L);
	    if (lockStatus == LOCK_SUCCESS) {
		if (openFiles (GR.tmpAuthFile, new_name, &old, &new)) {
		    name = GR.tmpAuthFile;
		    do_setenv = 1;
		} else {
		    XauUnlockAuth (GR.tmpAuthFile);
		    lockStatus = LOCK_ERROR;
		}	
	    }
	}

	if (lockStatus != LOCK_SUCCESS) {
	    return;
	}

	addrs = 0;

	/*
	 * Write MIT-MAGIC-COOKIE-1 authorization first, so that
	 * R4 clients which only knew that, and used the first
	 * matching entry will continue to function
	 */
	magicCookie = -1;
	for (i = 0; i < GR.authNum; i++) {
	    if (auths[i]->name_length == 18 &&
			!strncmp (auths[i]->name, "MIT-MAGIC-COOKIE-1", 18)) {
		magicCookie = i;
		writeLocalAuth (new, auths[i], GR.Display);
		break;
	    }
	}
	for (i = 0; i < GR.authNum; i++) {
	    if (i != magicCookie) {
		writeLocalAuth(new, auths[i], GR.Display);
	    }
	}

	if (old) {
	    if (fstat (fileno (old), &statb) != -1)
		chmod (new_name, (int) (statb.st_mode & 0777));
	    while ((entry = XauReadAuth (old)) != NULL) {
		if (!checkAddr ((int)entry->family,
			entry->address_length, entry->address,
			entry->number_length, entry->number)) {
		    writeAuth (new, entry);
		}
		XauDisposeAuth (entry);
	    }
	    fclose (old);
	}
	doneAddrs ();
	fclose (new);
	unlink (name);

	envname = name;
	if (link (new_name, name) == -1) {
	    do_setenv = 1;
	    envname = new_name;
	} else {
	    unlink (new_name);
	}

	if (do_setenv) {
	    setenv("XAUTHORITY=", envname, True);
	}
	XauUnlockAuth (name);
    }
}



/*
 * Write out the server's authorization file.
 */
static void
writeLocalAuthorization(data)
    caddr_t data;
{
    Xauth	*auth, **auths;
    int i, j;
    extern int runAsRoot;

    if (GR.authorizations) {
	for (i = 0; i < GR.authNum; i++)
	    XauDisposeAuth (GR.authorizations[i]);
	free(GR.authorizations);
	GR.authorizations = (Xauth **) NULL;
	GR.authNum = 0;
    }

    auths = (Xauth **) malloc(GR.authNameNum * sizeof(Xauth *));
    if (!auths)
	return;

    j = 0;
    for (i = 0; i < GR.authNameNum; i++) {
	auth = GenerateAuthorization(GR.authNames[i], GR.authNameLens[i], data);
	if (auth)
	    auths[j++] = auth;
    }

    if (SaveServerAuthorization (GR.authFile, auths, j)) {
	GR.authorizations = auths;
	GR.authNum = j;
    } else {
	for (i = 0; i < j; i++)
	    XauDisposeAuth (auths[i]);
    }
    return;
}

/*
 * Write out the server's authorization file.
 */
void
SetLocalAuthorization()
{
    writeLocalAuthorization((caddr_t) NULL);
    return;
}

/*
 * Reset the servers authorization file.  Remove root access,
 * and add the newly validated user.
 */
void
ResetLocalAuthorization(pw)
    caddr_t pw;
{
    writeLocalAuthorization((caddr_t) pw);
    return;
}


/*
 * Set the authorization of this process.  Used to allow this process
 * to connect to the X server.
 */
void
SetAuthorization()
{
    Xauth   **auth;

    auth = GR.authorizations;
    if (auth && *auth)
	XSetAuthorization((*auth)->name, (int) (*auth)->name_length,
			  (*auth)->data, (int) (*auth)->data_length);
    return;
}


/*
 * These two routines help remember file names across forks
 */
void
owl_CleanupTmpAuthFile()
{
    if (GR.tmpAuthFile) {
	unlink(GR.tmpAuthFile);
	free(GR.tmpAuthFile);
	GR.tmpAuthFile = NULL;
    }
    return;
}

void
owl_AllocateTmpAuthFile()
{
    char *fullname;
    char *name = "/.XauthXXXXXX";
    char *mktemp();

    fullname = (char *) malloc(strlen(GR.userAuthDir) + strlen(name) + 1);
    strcpy(fullname, GR.userAuthDir);
    strcat(fullname, name);
    mktemp(fullname);
    owl_CleanupTmpAuthFile();
    GR.tmpAuthFile = fullname;
    return;
}


/*
 * Initialize the authorization mechanism including auth files and
 * a cache of the length of all authorization mechanism names
 */
void
InitAuthorization()
{
    int i;
    char **names;
    int *lens;

    GR.authorizations = NULL;
    GR.userAuthDir = "/tmp";
    GR.authFile = (char *) mktemp(DEFAULT_AUTH_FILE);
    
    names = GR.authNames;
    i = 0;
    while (names[i]) i++;
    GR.authNameNum = i;

    lens = (int *) malloc(i * sizeof(int));
    if (!lens) {
	GR.authNameNum = 0;
	return;
    }

    for (i = 0; names[i]; i++)
	lens[i] = strlen(names[i]);
    GR.authNameLens = lens;
    return;
}
