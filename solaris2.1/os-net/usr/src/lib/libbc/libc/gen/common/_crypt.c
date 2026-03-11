#pragma ident	"@(#)_crypt.c	1.3	92/12/14 SMI"  /* from S5R2 1.3 */

/*LINTLIBRARY*/
/*
 * This program implements the
 * Proposed Federal Information Processing
 *  Data Encryption Standard.
 * See Federal Register, March 17, 1975 (40FR12134)
 */


/*
 * Set up the key schedule from the key.
 */

#ifndef CRYPT
static
#endif
void
setkey(key)
char *key;
{
}



/*
 * The payoff: encrypt a block.
 */

void
encrypt(block, edflag)
char	*block;
int	edflag;
{
}

char *
_crypt(pw, salt)
char	*pw, *salt;
{
}

