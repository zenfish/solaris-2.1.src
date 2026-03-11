#ident "@(#)compact.h	1.6 92/01/28 LIBSHAPES_DD_REC SMI"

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
  

/*
 *	compact shapes representation using ARE
 */

#define MIN(a,b) ((a)>(b) ? (b):(a))

/*
#define METHOD1(x1,x2) ((x1 >= -8 && x1 < 8) && (x2 >= -8 && x2 < 8))
#define METHOD2(x1,x2) ((x1 >= -128 && x1 < 128) && (x2 >= -128 && x2 < 128))
*/

#define METHOD1(dxl,dxr) ((((dxl)+8 & ~0xF)|((dxr)+8 & ~0xF))==0)
#define METHOD2(dxl,dxr) ((((dxl)+128 & ~0xFF)|((dxr)+128 & ~0xFF))==0)


#define M_REL0	0
#define M_REL1	1
#define M_REL2	2
#define M_REL3	3
/* for internal use only */
#define M_INIT	0
#define M_REL1a 4
#define M_REL3a 5

#define EOS 0
#define SECT0 1
#define SECT1 2

#define MAX_COLMN 24
/* MAX_CHUNK should  be even */
#define MAX_CHUNK 8192

struct HEAD {
	unsigned short method:2;
	unsigned short count:14;
};

struct NIBBLE {
	char dx0:4;
	char dx1:4;
};

union REL_REC {
	char dx;
	struct NIBBLE nibble;
};

struct CHUNK {
	struct HEAD  head;
	union REL_REC buf[MAX_CHUNK];
};


#define SIGNX2(n) ((n)>7 ? (n)-16:(n))
#define SIGNX(n) (((n)<<28) >> 28)

struct xspan { int x0,x1; };

#define MAX_RESTARTINFO 760

union ENTRY {
	struct HEAD head;
	short	word;
	char	dx[2];
	struct NIBBLE nib[2];
};

struct restart_info {
	union ENTRY *sptr;
	union ENTRY *sav_sptr;
	unsigned short method;
	unsigned short count;
	unsigned short n;
	unsigned short curr_n;
	struct xspan a[1];
};

void flush_sh(),write_sh();
void flush_sp();
int  read_sh();
