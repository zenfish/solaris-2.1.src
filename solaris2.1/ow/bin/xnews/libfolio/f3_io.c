#ident "@(#)f3_io.c	23.8 91/07/06 LIBFOLIO SMI"

/* from io.c 2.3 90/04/18 */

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

#include        <stdio.h>
#include        <string.h>
#include        <math.h>
#include        "cdefs.h"
#include	"frmath.h"
#include    	"f3io.h"

int32	(*f3_FontReadBINTXX)( /* FILE * */ );
int32 	(*f3_FontReadWINTXX)( /* FILE * */ );
int32 	(*f3_FontReadLINTXX)( /* FILE * */ );
fract 	(*f3_FontReadSREALXX)( /* FILE * */ );
fract 	(*f3_FontReadFREALXX)( /* FILE * */ );

#ifdef	F3WRIO
void 	(*f3_FontWriteBINTXX)( /* FILE *, int32 */ );
void 	(*f3_FontWriteWINTXX)( /* FILE *, int32 */ );
void 	(*f3_FontWriteLINTXX)( /* FILE *, int32 */ );
void 	(*f3_FontWriteSREALXX)( /* FILE *, fract */ );
void 	(*f3_FontWriteFREALXX)( /* FILE *, fract */ );
#endif	/*F3WRIO*/

long	f3_EncryptState;

void	f3_Seed(s)
int32 s;
{
	f3_EncryptState = s;
}

#define	CRYPT(b) { \
	b ^= ((f3_EncryptState >> 24) & 0xFF); \
	f3_EncryptState = f3_EncryptState * 77631821 + 1; \
}

#define	putbyteNE(fp,b)	putc(b,fp);
#define putbyteE(fp,b) { \
	char c; \
	c = b; \
	CRYPT(c); \
	putc(c,fp); \
}

/*  	--------------------	*/
int32 	f3_FontReadBINTNE(fp)
FILE	*fp;
/*  	--------------------	*/
{   	int16 	b;

	getbyteNE(fp,b)	/*;*/
   	return(b);
}

#ifdef	F3WRIO
/*  	------------------------	*/
void 	f3_FontWriteBINTNE(fp,v)
FILE	*fp;
int32	 v;
/*  	------------------------	*/
{
	putbyteNE(fp,v)	/*;*/
}
#endif	/*F3WRIO*/

/*  	--------------------	*/
int32 	f3_FontReadWINTNE(fp)
FILE	*fp;
/*  	--------------------	*/
{   	int16	v;
	int32	b1,b2;
	

	getbyteNE(fp,b1)	/*;*/
	getbyteNE(fp,b2)	/*;*/
	v = (b1<<8) | b2;
	return((int32)v);
}

#ifdef	F3WRIO
/*  	-------------------------    */
void	f3_FontWriteWINTNE(fp,v)
FILE	*fp;
int32 	 v;
/*  	-------------------------    */
{   	putbyteNE(fp,v>>8)	/*;*/
   	putbyteNE(fp,v)		/*;*/
}
#endif	/*F3WRIO*/

/*  	----------------------	*/
int32 	f3_FontReadLINTNE(fp)
FILE	*fp;
/*  	----------------------	*/
{   	int32	v;
	int32	b1,b2,b3,b4;
	

	getbyteNE(fp,b1)	/*;*/
	getbyteNE(fp,b2)	/*;*/
	getbyteNE(fp,b3)	/*;*/
	getbyteNE(fp,b4)	/*;*/
	v = (b1<<24) | (b2<<16) | (b3<<8) | b4;
	return(v);
}

#ifdef	F3WRIO
/*  	-------------------------    */
void	f3_FontWriteLINTNE(fp,v)
FILE	*fp;
int32 	 v;
/*  	-------------------------    */
{   	putbyteNE(fp,v>>24)	/*;*/
   	putbyteNE(fp,v>>16)	/*;*/
   	putbyteNE(fp,v>>8)	/*;*/
   	putbyteNE(fp,v)		/*;*/
}
#endif	/*F3WRIO*/

/*  	-----------------------	    */
fract	f3_FontReadSREALNE(fp)
FILE	*fp;
/*  	-----------------------	    */
{    	fract	f;

    	f = f3_FontReadWINTNE(fp);
	f <<= 6;
	
    	return(f);
}

#ifdef	F3WRIO
/*	-------------------------	*/
void	f3_FontWriteSREALNE(fp,v)
FILE	*fp;
fract 	 v;
/*	-------------------------	*/
{
	f3_FontWriteWINTNE(fp,v>>6);
}
#endif	/*F3WRIO*/

/*  	------------------------	*/
fract 	f3_FontReadFREALNE(fp)
FILE	*fp;
/*  	------------------------	*/
{
	return((fract)f3_FontReadLINTNE(fp));
}

#ifdef	F3WRIO
/*  	---------------------------	    */
void	f3_FontWriteFREALNE(fp,v)
FILE	*fp;
fract 	 v;
/*  	---------------------------	    */
{
	f3_FontWriteLINTNE(fp,(int32)v);
}
#endif	/*F3WRIO*/

/********************************************/

/*  	--------------------	*/
int32 	f3_FontReadBINTE(fp)
register FILE	*fp;
/*  	--------------------	*/
{   	Rint16 	b;

	getbyteE(fp,b)	/*;*/
   	return(b);
}

#ifdef	F3WRIO
/*  	------------------------	*/
void 	f3_FontWriteBINTE(fp,v)
FILE	*fp;
int32	 v;
/*  	------------------------	*/
{
	putbyteE(fp,v)	/*;*/
}
#endif	/*F3WRIO*/

/*  	--------------------	*/
int32 	f3_FontReadWINTE(fp)
register FILE	*fp;
/*  	--------------------	*/
{   	Rint16	v;
	Rint32	b1,b2;
	

	getbyteE(fp,b1)	/*;*/
	getbyteE(fp,b2)	/*;*/
	v = (b1<<8) | b2;
	return((int32)v);
}

#ifdef	F3WRIO
/*  	-------------------------    */
void	f3_FontWriteWINTE(fp,v)
FILE	*fp;
int32 	 v;
/*  	-------------------------    */
{   	putbyteE(fp,v>>8)	/*;*/
   	putbyteE(fp,v)		/*;*/
}
#endif	/*F3WRIO*/

/*  	----------------------	*/
int32 	f3_FontReadLINTE(fp)
FILE	*fp;
/*  	----------------------	*/
{   	int32	v;
	int32	b1,b2,b3,b4;
	

	getbyteE(fp,b1)	/*;*/
	getbyteE(fp,b2)	/*;*/
	getbyteE(fp,b3)	/*;*/
	getbyteE(fp,b4)	/*;*/
	v = (b1<<24) | (b2<<16) | (b3<<8) | b4;
	return(v);
}

#ifdef	F3WRIO
/*  	-------------------------    */
void	f3_FontWriteLINTE(fp,v)
FILE	*fp;
int32 	 v;
/*  	-------------------------    */
{   	putbyteE(fp,v>>24)	/*;*/
   	putbyteE(fp,v>>16)	/*;*/
   	putbyteE(fp,v>>8)	/*;*/
   	putbyteE(fp,v)		/*;*/
}
#endif	/*F3WRIO*/

/*  	-----------------------	    */
fract	f3_FontReadSREALE(fp)
FILE	*fp;
/*  	-----------------------	    */
{    	fract	f;

    	f = f3_FontReadWINTE(fp);
	f <<= 6;
	
    	return(f);
}

#ifdef	F3WRIO
/*	-------------------------	*/
void	f3_FontWriteSREALE(fp,v)
FILE	*fp;
fract 	 v;
/*	-------------------------	*/
{
	f3_FontWriteWINTE(fp,v>>6);
}
#endif	/*F3WRIO*/

/*  	------------------------	*/
fract 	f3_FontReadFREALE(fp)
FILE	*fp;
/*  	------------------------	*/
{
	return((fract)f3_FontReadLINTE(fp));
}

#ifdef	F3WRIO
/*  	---------------------------	    */
void	f3_FontWriteFREALE(fp,v)
FILE	*fp;
fract 	 v;
/*  	---------------------------	    */
{
	f3_FontWriteLINTE(fp,(int32)v);
}
#endif	/*F3WRIO*/

/*	-----------------------		*/
void	f3_SetFontEncryption(t)
bool	t;
/*	-----------------------		*/
{	if (t) {
		f3_FontReadBINTXX =	f3_FontReadBINTE;
	 	f3_FontReadWINTXX =	f3_FontReadWINTE;
	 	f3_FontReadLINTXX =	f3_FontReadLINTE;
	 	f3_FontReadSREALXX =	f3_FontReadSREALE;
	 	f3_FontReadFREALXX =	f3_FontReadFREALE;
#ifdef	F3WRIO
	 	f3_FontWriteBINTXX =	f3_FontWriteBINTE;
	 	f3_FontWriteWINTXX =	f3_FontWriteWINTE;
	 	f3_FontWriteLINTXX =	f3_FontWriteLINTE;
	 	f3_FontWriteFREALXX =	f3_FontWriteFREALE;
#endif	/*F3WRIO*/
	} else {
		f3_FontReadBINTXX =	f3_FontReadBINTNE;
	 	f3_FontReadWINTXX =	f3_FontReadWINTNE;
	 	f3_FontReadLINTXX =	f3_FontReadLINTNE;
	 	f3_FontReadSREALXX =	f3_FontReadSREALNE;
	 	f3_FontReadFREALXX =	f3_FontReadFREALNE;
#ifdef	F3WRIO
	 	f3_FontWriteBINTXX =	f3_FontWriteBINTNE;
	 	f3_FontWriteWINTXX =	f3_FontWriteWINTNE;
	 	f3_FontWriteLINTXX =	f3_FontWriteLINTNE;
	 	f3_FontWriteFREALXX =	f3_FontWriteFREALNE;
#endif	/*F3WRIO*/
	}
}

/******************************************************************************/

#include <sys/mman.h>
#include <sys/stat.h>

#if	!defined(F3WRIO) && !defined(DEBUG) && !defined(DOS)
#define	F3_OPENFILESMAX	8

#ifdef SYSV
static FILE f3_mmapbufs[F3_OPENFILESMAX];
#else
static struct _iobuf f3_mmapbufs[F3_OPENFILESMAX];
#endif

FILE *
f3_mmapopen(name, mode)
    char *name, *mode;
{
    register FILE *fp;
    Rint32 fd;
    struct stat st;
    register char *paddr;

    for (fp=f3_mmapbufs; fp<&f3_mmapbufs[F3_OPENFILESMAX]; fp++)
	if (!fp->_flag)
	    break;

    if (fp >= &f3_mmapbufs[F3_OPENFILESMAX])
	return NULL;

    if (strcmp(mode, "r") || (fd = open(name, 0)) < 0)
	return NULL;
    
    if (fstat(fd, &st) < 0 || (paddr = mmap((caddr_t) NULL, st.st_size,
		    PROT_READ, MAP_SHARED, fd, (off_t) 0)) == (caddr_t) -1) {
	close(fd);
	return NULL;
    }

    (void) close(fd);
    fp->_base = (u_char *) paddr;
    fp->_ptr = (u_char *) paddr;
    fp->_cnt = st.st_size;
    fp->_flag = _IOREAD;

    return fp;
}
#endif	/* !F3WRIO && !DEBUG && !DOS */
