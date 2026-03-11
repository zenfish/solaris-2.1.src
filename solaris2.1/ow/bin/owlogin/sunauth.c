
#ident "@(#)sunauth.c	1.2 91/04/17 OWLOGIN SMI"


/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * generate SecureRPC authorization records
 */

#include <sys/types.h>
#include <rpc/rpc.h>
#include <rpc/key_prot.h>
#include <pwd.h>
#include "misc.h"


/* ARGSUSED */
InitSunDESAuth(name_len, name)
    unsigned short  name_len;
    char	    *name;
{
    return 0;
}

Xauth *
GetSunDESAuth(namelen, name, pw)
    int namelen;
    char *name;
    struct passwd *pw;
{
    char    key[MAXNETNAMELEN+1];
    char    domainname[128];
    Xauth   *new;

    new = (Xauth *) malloc (sizeof *new);
    if (!new)
	return (Xauth *) 0;
    new->family = FamilyWild;
    new->address_length = 0;
    new->address = 0;
    new->number_length = 0;
    new->number = 0;

    if (!pw) {
	if (!getnetname(key)) {
	    LogWarning("getnetname failed (%m)");
	    free((char *) new);
	    return (Xauth *) 0;
	}
    } else if (getdomainname(domainname, sizeof(domainname)) != 0) {
	LogWarning("getdomainname failed (%m)");
	free((char *) new);
	return (Xauth *) 0;
    } else if (user2netname(key, pw->pw_uid, domainname) == 0) {
	LogWarning("user2netname failed (%m)");
	free((char *) new);
	return (Xauth *) 0;
    }

    new->data_length = strlen(key);
    new->data = (char *) malloc (new->data_length);
    if (!new->data) {
	free ((char *) new);
	return (Xauth *) 0;
    }
    new->name = (char *) malloc (namelen);
    if (!new->name) {
	free ((char *) new->data);
	free ((char *) new);
	return (Xauth *) 0;
    }
    bcopy (name, new->name, namelen);
    new->name_length = namelen;
    bcopy (key, new->data, new->data_length);
    return new;
}
