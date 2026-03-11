#ident "@(#)fnt_licdec.c	1.5 91/07/06 LIBFOLIO SMI"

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
 * fnt_licstate_decode.c  --  Collect either licensed fonts or unlicensed fonts,
 *                            depending upon flag.  Determine if actual font
 *                            file is licensed or not.
 *
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include "cdefs.h"
#include "frmath.h"
#include "f3io.h"
#include "font_prot.h"
#include "npsecurity.h"

#define LIC_OFFSET	17 * sizeof(long)	/* 17 longs to license offset */
#define F3BSUFFIX	".f3b"
#define NOGOOD		'N'

/* Function declarations */
char	get_lic_state();

#define MAKEINT(c)	(sls_map_to_int[c - ' '])
#define MAKECHAR(i)	(sls_map_from_int[i])
#define MAKEQCHAR(i)	(sls_map_from_quote[i])
#define SETSIZE		(sizeof(sls_map_from_int))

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

static
short	license_mask[] = {
	0x80, 0x40, 0x20, 0x10,
	0x08, 0x04, 0x02, 0x01,
	0x00
};

void
decode_small(message, key, key_len, cleartext)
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

char
get_lic_state(IFp, pfname)
FILE	*IFp;
PSTR	pfname;
{
	short	retval;
	char	pw[80], cleartext[80];
	long	magic_number, hdr_length, lic_state;

	memset((char *)pw, 0, 80);
	memset((char *)cleartext, 0, 80);
	/* go to beginning of output file */
	F3SEEK(IFp, 0L, 0);

	/* check magic number */
	/* If it's not encrypted, then return no good, since  */
	/*  it's either an unencrypted font (and np_filter will */
	/*  let it through) or it's not an F3 font */
	magic_number = f3_FontReadLINTNE(IFp);
	if (magic_number != f3_EMAGICNUMBER)
		return(NOGOOD);

	/* read the font header length */
	hdr_length = f3_FontReadLINTNE(IFp);
	F3SEEK(IFp, hdr_length + LIC_OFFSET, 0);
	lic_state = f3_FontReadLINTNE(IFp);

	/* go to beginning of comment section of header to grab 'true' font name */
	F3SEEK(IFp, 2 * sizeof(long) + 1, 0);

	sprintf(pw, "%c%c%c%c", (lic_state>>24), (lic_state>>16) & 0x00FF,
							(lic_state>>8) & 0x00FF, lic_state & 0x00FF);
	decode_small(pw, SLS_DECODE_KEY, 4, cleartext);

	return(cleartext[3]);
}

