/*
 * @(#)sls.h 4.1 92/05/07
 *
 */
/*
 *************************************************************
 *                                                           *
 *   Copyright (c) 1991, 1990 by Sun Microsystems, Inc.      *
 *                                                           *
 *   This program is protected by Federal Copyright Law.     *
 *   No part of this program may be reproduced, stored in    *
 *   a retrieval system, translated, transcribed, or         *
 *   transmitted, in any form or by any means manual,        *
 *   electric, electronic, electro-magnetic, mechanical,     *
 *   optical, or otherwise, without prior explicit written   *
 *   permission from Sun Microsystems, Inc.                  *
 *                                                           *
 *************************************************************
 */

/*
 * sls.h
 *	
 */


extern void	_sls_decode(char *, int, char *, int, char *);
extern void	_sls_make_encrypted_key(char *, char *, char *);
extern int	_sls_is_expired(char *, char **);
extern int	sls_ic_strncmp(char *, char *, int);

static int	sls_encode_single_char(char, char, char *);
static int	_sls_encode_1(char *, char *, int, long, char *);
static void	_sls_decode_1(char *, char *, int, char *);

extern char	*sls_message(char *, char *);
extern int	sls_check_line(char *, char *, char *, int, char *, int, char **);
extern int	sls_ic_strncmp(char *, char *, int);

