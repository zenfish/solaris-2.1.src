#ident "@(#)sls_encdec.c	1.2 91/07/06 LIBFOLIO SMI"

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


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <ctype.h>


/* NOTE:  In order to make encrypted passwords that come from a simple
 *		character set (A-Z, 0-9), we convert all characters into
 *		something in that range.  A-Z and a-z get mapped onto
 *		0 - 25.  '0' - '9' get mapped onto 26 - 35.  These characters
 *		are recovered by using the "sls_map_from_int" aray.
 *
 *		All other characters get mapped onto 0 - 34.  These
 *		characters are "quoted" by prefacing them with
 *		a 'q'.  These characters are recovered by
 *		using the "sls_map_from_quote" array.
 *
 * NOTE:  The character 'q' has the same number for both regular
 *		character work and for "special" character work.
 *		Thus, sls_map_from_quote[sls_map_to_int['q']] == 'q'
 */	

#define MAKEINT(c)	(sls_map_to_int[c - ' '])
#define MAKECHAR(i)	(sls_map_from_int[i])
#define MAKEQCHAR(i)	(sls_map_from_quote[i])
#define SETSIZE		(sizeof(sls_map_from_int))
/* make sure that result of x % SETSIZE is positive!!! */

static
short	sls_map_to_int[] = {
	/* Sp  !  "  #  $  %  &  '  (  )  *   +   ,   -   .   /    */
	    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
	/* 0   1   2   3   4   5   6   7   8   9 */
	   26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
	/* :   ;   <   =   >   ?   @   A   B   C   D   E   F   G*/
	  17, 18, 19, 20, 21, 22, 23,  0,  1,  2,  3,  4,  5,   6,
	/* H   I   J   K   L   M   N   O   P   Q   R   S   T   U*/
	   7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
	/* V   W   X   Y   Z */
	  21, 22, 23, 24, 25,
	/* [   \   ]   ^   _   ` */
	  24, 25, 26, 27, 28, 29,
	/* a   b   c   d   e   f   g   h   i   j   k   l   m   n   o */
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,
	/* p   q   r   s   t   u   v   w   x   y   z */
	  15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
	/* {  |    }   ~  ^? */
	  30, 31, 32, 33, 34
	};
	
static
char	sls_map_from_int[] = {
	'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M',
	'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
	'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'
	};
	

static
char	sls_map_from_quote[] = {
	/*  0    1    2    3    4    5    6    7     8    9   10 */
	   ' ', '!', '"', '#', '$', '%', '&', '\'', '(', ')', '*',
	/* 11   12   13   14   15   16   17   18   19   20   21   22*/
	  '+', ',', '-', '.', '/', 'q', ':', ';', '<', '=', '>', '?',
	/* 23    24   25   26   27   28   29   30   31   32   33 */
	   '@', '[', '\\', ']', '^', '_', '`', '{', '|', '}', '~',
	/* 34*/
	  037
	};


/* this will encode a single char - but may map multiple chars onto
 * the same encoded char.  To prevent this, use "encode"
 * to put in the correct escape codes.
 */
static
sls_encode_single_char(cleartext, key, ciphertext)
	char	cleartext;
	char	key;
	char	*ciphertext;
{
	short	tmp;
	
	tmp = MAKEINT(cleartext); /* make this an integer */

	/* encrypt the character */
	tmp += key;
	*ciphertext = MAKECHAR(tmp % SETSIZE);
	return(0);
}

int
_sls_encode(message, version, key, key_len, cipher_len, cipher)
	char	*message;
	int	version;
	char	key[];
	int	key_len;
	long	cipher_len;
	char	*cipher;

{
	switch(version) {
	case 1:
		return(_sls_encode_1(message, key, key_len, cipher_len, cipher));
		break;
	default:
		return(-1);
	}
	/*NOTREACHED*/
}


static int
_sls_encode_1(message, key, key_len, cipher_len, cipher)
	char	*message;
	char	key[];
	int	key_len;
	long	cipher_len;
	char	*cipher;

{
    int		i;
    int		key_index;
    long	sum;
    char	c;
    
    key_index = MAKEINT(*message) % key_len;
    while(*message && sls_encode_single_char(*message, key[0], cipher)) {
    	message++;
    	key_index = MAKEINT(*message) % key_len;
    }
    if(*message == '\0') {
	/* if we got here, the message is bad - there weren't any characters
	 * that could be encoded!
	 */
	*++cipher = '\0';
	return(-1);
    }
    
    message++;
    cipher++;
    cipher_len--;
    
    for(sum = 0, i = 0; i < cipher_len || *message; i++) {
	if(*message) {
		c = *message;
		message++;
	} else {
		c = ' ';
	}

    	
	if(!isascii(c) || iscntrl(c)){
	    continue;
	}
	
	if(!isalnum(c) || c == 'q' || c == 'Q') {
		cipher[i] = MAKEINT('q');
		sum += cipher[i];
		i++;
	}
	cipher[i] = MAKEINT(c);
	sum += cipher[i];
    }
    
    sum %= SETSIZE;
    
    /* add modulus to sum so that subtraction will still be positive */
    sum += SETSIZE;
    
    /* when we get down to here, cipher[i-1] == last char in  the cipher */
    cipher[i] = '\0';
    
    /* determine what the key offset is of the last character */
    key_index = (i + key_index - 1) % key_len;
    for(i--; i > 0; i--) {
    	cipher[i] = MAKECHAR((sum - cipher[i-1] + key[key_index]) % SETSIZE);
    	if(--key_index < 0)
    		key_index = key_len - 1;
    	
    }
    cipher[0] = MAKECHAR((sum + key[key_index]) % SETSIZE);

    return(0);
}

_sls_decode(message, version, key, key_len, cleartext)
	char	*message;
	int	version;
	char	key[];
	int	key_len;
	char	*cleartext;

{
	switch(version) {
	case 1:
		_sls_decode_1(message, key, key_len, cleartext);
		break;
	default:
		/* error */
		break;
	}
}

static
_sls_decode_1(message, key, key_len, cleartext)
	char	*message;
	char	key[];
	int	key_len;
	char	*cleartext;

{
    int		key_index;
    long	sum, newsum;
    int		quoted;

    /* decode the first char and use that to tell how far in the
     * polyalphabetic substitution cipher to start
     */
    *cleartext = (MAKEINT(*message) - key[0] + SETSIZE) % SETSIZE;
    while(*cleartext < 0)
    	*cleartext += SETSIZE;
    key_index = *cleartext % key_len;
    *cleartext = MAKECHAR(*cleartext);
    message++;
    cleartext++;
    
    sum = (MAKEINT(*message) - key[key_index] + SETSIZE) % SETSIZE;
    while(sum < 0)
    	sum += SETSIZE;
    if(++key_index >= key_len)
    	key_index = 0;
    message++;
    quoted = 0;
    newsum = 0;
    while(*message) {
	/* skip any spaces */
	if(isspace(*message)){
	    message++;
	    continue;
	}
	/* when we find something thats not alphanumeric, stop decoding! */
	if(!isalnum(*message)) {
		break;
	}

	*cleartext = (sum + key[key_index] - MAKEINT(*message) + SETSIZE)
			% SETSIZE;
	if(++key_index >= key_len)
		key_index = 0;
	newsum += *cleartext;
	if(quoted) {
		*cleartext = MAKEQCHAR(*cleartext);
		quoted = 0;
	} else {
		*cleartext = MAKECHAR(*cleartext);
		if(*cleartext == 'q' || *cleartext == 'Q') {
			quoted = 1;
			cleartext--;
		}
	}
	cleartext++;
	message++;
    }
    
    newsum %= SETSIZE;
    
    *cleartext = (sum - newsum + SETSIZE) % SETSIZE;
    if(quoted)
    	*cleartext = MAKEQCHAR(*cleartext);
    else
    	*cleartext = MAKECHAR(*cleartext);
    *++cleartext = '\0';
}
