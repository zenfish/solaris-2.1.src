
#ident "@(#)mitauth.c	1.2 91/04/17 OWLOGIN SMI"


/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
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

#include <sys/types.h>
#include <memory.h>
#include "misc.h"

#define AUTH_DATA_LEN   16      /* bytes of authorization data */


static long	key[2];

static void
GenerateCryptoKey (auth, len)
    char	*auth;
    int	len;
{
    long    data[2];
    int	    seed;
    int	    value;
    int	    i;
  
    struct timeval  now;
    struct timezone zone;
    gettimeofday (&now, &zone);
    data[0] = now.tv_sec;
    data[1] = now.tv_usec;
  
  
    seed = (data[0] + key[0]) + ((data[1] + key[1]) << 16);
    srand (seed);
    for (i = 0; i < len; i++) {
	value = rand ();
	auth[i] = value & 0xff;
    }
    value = len;
    if (value > sizeof (key))
	value = sizeof (key);
    memcpy ((char *) key, auth, value);
}


# define FILE_LIMIT	1024	/* no more than this many buffers */

static int
sumFile (name, sum)
    char	*name;
    long	sum[2];
{
    long    buf[1024*2];
    int	    cnt;
    int	    fd;
    int	    loops;
    int	    reads;
    int	    i;
  
    fd = open (name, 0);
    if (fd < 0)
	return 0;
    reads = FILE_LIMIT;
    while ((cnt = read (fd, (char *)buf, sizeof (buf))) > 0 && --reads > 0) {
	loops = cnt / sizeof (long);
	for (i = 0; i < loops; i+= 2) {
	    sum[0] += buf[i];
	    sum[1] += buf[i+1];
	}
    }
    return 1;
}

static int  cryptoInited = 0;

static void
InitCryptoKey ()
{
    char    *key_file = "/dev/mem";
  
    if (cryptoInited)
	return;

    key[0] = time ((time_t *) 0);
    if (!sumFile (key_file, key)) 
	key[1] = time ((time_t *) 0);

    cryptoInited = 1;
}




/* ARGSUSED */
int
InitMITAuth(name_len, name)
    int name_len;
    char *name;
{
    InitCryptoKey ();
    return 0;
}


/* ARGSUSED */
Xauth *
GetMITAuth(namelen, name, data)
    int  namelen;
    char  *name;
    caddr_t data;
{
    Xauth   *new;

    new = (Xauth *) malloc (sizeof (Xauth));
  
    if (!new)
	return (Xauth *) 0;
    new->family = FamilyWild;
    new->address_length = 0;
    new->address = 0;
    new->number_length = 0;
    new->number = 0;
  
    new->data = (char *) malloc (AUTH_DATA_LEN);
    if (!new->data) {
	free ((char *) new);
	return (Xauth *) 0;
    }
    new->name = (char *) malloc ((unsigned)namelen);
    if (!new->name) {
	free ((char *) new->data);
	free ((char *) new);
	return (Xauth *) 0;
    }
    memcpy (new->name, name, namelen);
    new->name_length = namelen;
    GenerateCryptoKey (new->data, AUTH_DATA_LEN);
    new->data_length = AUTH_DATA_LEN;
    return new;
}
