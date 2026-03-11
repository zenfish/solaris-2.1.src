/*
 * Copyright (c) 1985 by Sun Microsystems, Inc. 
 */

/*
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#ifndef lint
static char sccsid[] = "@(#)pstoc.c	23.19 92/09/28 Copyright 1987, 1990 Sun Microsystems";
#endif

/*-
	Receiving typed messages from postscript
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <sys/types.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>
#include <malloc.h>
#include <stdarg.h>
#include <NeWS/encoding.h>
#include <NeWS/pstoctable.h>
#include <NeWS/psio.h>

#ifndef EWOULDBLOCK
#define EWOULDBLOCK EAGAIN
#endif


#define formtag(ptr)		((short) ((ptr)[1] << 8) + (ptr)[2])

#define comparetag(ptr,tag)	\
    ( (((ptr)[0] == enc_new_tag) || ((ptr)[0] == enc_old_tag)) && \
      (formtag(ptr) == (short) (tag)) )

#define INITBUF(p) if ((p)->bufsiz == 0) psio_initbuf(p)

#define FLUSH_OUTPUTSIDE(p)						\
    if (psio_getassoc(p) && psio_needsflush(psio_getassoc(p)))		\
	(psio_setblockok(psio_getassoc(p)),				\
	    psio_flush(psio_getassoc(p)))

#define PSRESET(p) if ((p)->protected_size) _psreset(p)


#define case2(tag) case tag: case tag+1:
#define case4(tag) case tag: case tag+1: case tag+2: case tag+3
#define case16(tag) case4(tag):case4(tag+4):case4(tag+8):case4(tag+12)
#define case32(tag) case16(tag):case16(tag+16)
	

pscanf(PSFILE *f, const unsigned char *fmt, ...)
{
    va_list		args;
    unsigned char	dtype;

    va_start(args, fmt);
    FLUSH_OUTPUTSIDE(f);
    while (*fmt) {
	int    		c;
	int    		temp;
	int    		len;
	const int	default_len = 0x7fffffff;

	c = *fmt++;
	if  (c == '*')  {
	    len = va_arg(args, int);
	    c = *fmt++;
	} else len = default_len ;

	if ((dtype = ttype[c]) == 0)
	    continue;

	c = psio_getc(f);
	if (dtype == enc_string + 1) {
	    *va_arg(args, char *) = c;
	    continue;
	}
	
	/* Select action based on token read */
	switch (c) {
	case enc_boolean:
	    /*
	     * An encoded boolean: the second byte encodes the value
	     * 0 for false and 1 for true.  (Actually, any non-zero value
	     * will be interpreted as true.)  The destination is expected
	     * to be a boolean_t (enum).
	     */
	    if  ((dtype == enc_boolean) || (dtype == enc_int)) {
		c = psio_getc(f) ;
		*va_arg(args, boolean_t *) = ((int)(c != 0)) ;
	    } else return -1 ;
	    break;
	    
	    case16(enc_int):
	    {
		/*
		 * An encoded integer: the bottom two bits of the opcode = (the
		 * number of bytes in the number)-1;  the next two bits = the
		 * number of bytes that are to follow the binary point
		 */
		int    n;
		temp = c;
		c = psio_getc(f);
		n = (char) c;
		while (temp & 3) {
		    --temp;
		    n = (n << 8) | psio_getc(f);
		}
		
		/* Switch on type from format string */
		switch (dtype) {
		case enc_int:		/* int */
		    *va_arg(args, int *) = n >> ((temp >> 2) & 3) * 8;
		    break;
		case enc_int + 1:	/* fixed */
		    c = (2 - ((temp >> 2) & 3)) * 8;
		    if (c > 0) {
			*va_arg(args, int *) = n << c;
		    }
		    else if (c < 0) {
			*va_arg(args, int *) = n >> -c;
		    }
		    else {
			*va_arg(args, int *) = n;
		    }
		    break;
		case enc_IEEEfloat:	/* float */
		    *va_arg(args, float *) = ((float) n) / (1 << (((temp >> 2) & 3) * 8));
		    break;
		case enc_IEEEdouble:	/* double */
		    *va_arg(args, double *) = ((double) n) / (1 << (((temp >> 2) & 3) * 8));
		    break;
		default:
		    return -1;
		}
	    }		/* end case16(enc_int) nested scope */
	    break;
	    
	    case16(enc_short_string):
		temp = c & 017 ;
	    	goto read_encoded_string;
	    
	    case4(enc_string):
		temp = 0;
	    	{
		    int    i = c & 3;
		    do {
			temp = (temp << 8) | psio_getc(f);
		    } while (--i >= 0);
		}
	    
read_encoded_string:
		if (dtype != enc_string)	return -1;
	    
		{
		    char *p = va_arg(args, char *);
		    while (--temp >= 0 && len > 0)
			*p++ = psio_getc(f), len--;
		    if (len == 0) {
			while (temp-- >= 0)
			    (void) psio_getc(f);
		    }
		    else
			*p++ = 0;
		}
	    break;
	    
	case enc_IEEEfloat:
	{
	    union {
		float		fl;
		unsigned long   n;
	    }		           fu;
	    fu.n = psio_getc(f);
	    fu.n = (fu.n << 8) | psio_getc(f);
	    fu.n = (fu.n << 8) | psio_getc(f);
	    fu.n = (fu.n << 8) | psio_getc(f);
#if defined(vax)
	    /* This call is dangerous, the first instance of
	     * u is treated as a long and the second instance as
	     * float. The conversion is returned in the second fu.
	     * If the following routine is modified, one must be
	     * careful to isolate the values.
	     */
	    ieee_vax_float(&fu.n, &fu.fl);
#endif
	    switch (dtype) {
	    case enc_int:
		*va_arg(args, int *) = fu.fl;
		break;
	    case enc_int + 1:
		*va_arg(args, int *) = fu.fl * 65536.0;
		break;
	    case enc_IEEEfloat:
		*va_arg(args, float *) = fu.fl;
		break;
	    case enc_IEEEdouble:
		*va_arg(args, double *) = fu.fl;
		break;
	    default:
		return -1;
	    }
	}
	    break;
	    
#if !defined(vax)
	    /*
	     * Note: The following code doesn't handle byte swapping
	     * 	 or machines that don't use IEEE format internally
	     */
	case enc_IEEEdouble:
	{
	    union {
		double   d;
		char	 b[8];
	    }               u;
	    
	    
	    u.b[0] = psio_getc (f) ;
	    u.b[1] = psio_getc (f) ;
	    u.b[2] = psio_getc (f) ;
	    u.b[3] = psio_getc (f) ;
	    u.b[4] = psio_getc (f) ;
	    u.b[5] = psio_getc (f) ;
	    u.b[6] = psio_getc (f) ;
	    u.b[7] = psio_getc (f) ;
	    
	    switch (dtype) {
	    case enc_int:
		*va_arg(args, int *) = u.d;
		break;
		
	    case enc_int + 1:
		*va_arg(args, int *) = u.d * 65536.0;
		break;
		
	    case enc_IEEEfloat:
		*va_arg(args, float *) = u.d;
		break;
		
	    case enc_IEEEdouble:
		*va_arg(args, double *) = u.d;
		break;
		
	    default:
		return -1;
	    }
	}
	    break;
#endif
	    
	case enc_syscommon:
	    /*
	     * Note:	This prevents the use of the `t' format character
	     *		to read tags from old servers.  But since the `t'
	     * 		format didn't exist in releases that overloaded
	     * 		the enc_tag on top of enc_syscommon; it shouldn't
	     * 		be much of a problem.
	     *
	     * 		It also fails miserably if the data actually -is-
	     * 		a tag from an older server (since tags have the
	     * 		value in the following two bytes.)
	     */
	    if  (dtype != enc_syscommon)	return (-1) ;
	    *va_arg(args, int*) = c & 0x1f ;
	    break ;

	case enc_syscommon2:
	    if  (dtype != enc_syscommon)	return (-1) ;
	    *va_arg(args, int*) = psio_getc(f) + 32 ;
	    break ;
	    
	case enc_image:
	    if (dtype != enc_image)
		return -1;
	    
	    {
		/*
		 * pscanf (f, "i",  &type, &length_read, &buffer) ;
		 * pscanf (f, "*i", buffer_size, &type, &length_read, &buffer);
		 *
		 * At this point len is the buffer size, the next byte
		 * in the input stream contains the format type and
		 * number of bytes in the length; the next item in
		 * the varargs list is the type pointer.
		 */
		int		n = 0 ;
		int		l;
		unsigned int	t = 0 ;
		
		
		c = psio_getc(f) ;
		
		l = (c >> 2) & 0x03;
		do {
		    t = (t << 8) | psio_getc (f) ;
		} while (l-- > 0) ;
		*va_arg(args, int *) = l ;
		
		while (c-- & 3) {
		    n = (n << 8) | psio_getc (f) ;
		}
		*va_arg(args, int *) = n ;
		
		
		if  (n > len) {
		    /*
		     * Consume the data and return an error if the buffer
		     * isn't large enough.
		     */
		    while (--n)		psio_getc(f) ;
		    return -1 ;
		}
		
		{
		    char *b = va_arg(args, char *) ;

		    while  (--n)	*b++ = psio_getc(f) ;
		}
	    }
	    break;
	    
	case enc_larray:
	case enc_earray:
	    if  ((dtype != enc_larray) && (dtype != enc_larray))
		return -1;
	    
	    {
		/*
		 * pscanf (f, "ax", &length_sent, &array) ;
		 * pscanf (f, "Ax", &length_sent, &array) ;
		 * pscanf (f, "*ax", maxlength, &length_sent, &array) ;
		 * pscanf (f, "*Ax", maxlength, &length_sent, &array) ;
		 */
		int		 nelem = (psio_getc(f) << 8) | psio_getc(f) ;
		unsigned char	*newfmt = (unsigned char *)"?" ;


		*va_arg(args, int *) = nelem ;

		c = *fmt++ ;
		newfmt[0] = c ;

		switch  (ttype[c])  {
		case enc_larray:
		case enc_earray:
		    break ;

		case enc_string+1:		/* character */
		{
		    char	*buf = va_arg(args, char *);

		    while (nelem-- && len--)	*buf++ = psio_getc(f) ;
		}
		    break ;

		case enc_boolean:
		{
		    boolean_t	*buf = va_arg(args, boolean_t *) ;
		    long	 elem ;

		    while  (nelem-- || len-- && pscanf(f, newfmt, *buf++));
		}
		    break ;


		case enc_int:			/* int */
		case enc_int+1:			/* fixed */
		case enc_old_tag:
		case enc_new_tag:
		    /*
		     * These are all four-bytes per element
		     */
		{
		    long	*buf = va_arg(args, long *) ;
		    long	 elem ;

		    while  (nelem-- || len-- && pscanf(f, newfmt, *buf++));
		}
		    break ;

		case enc_IEEEfloat:
		{
		    float	*buf = va_arg(args, float *) ;
		    float	 elem ;

		    while  (nelem-- && len-- && pscanf(f, newfmt, *buf++));
		}
		    break ;

		case enc_IEEEdouble:
		{
		    double	*buf = va_arg(args, double *) ;
		    double	 elem ;

		    while  (nelem-- && len-- && pscanf(f, newfmt, *buf++));
		}
		    break ;

		    /*
		     * We should include enc_syscommon here, but it conflicts
		     * with the enc_old_tag.
		     */
		case enc_string:
		{
		    /*
		     * An array of strings is taken as an array of
		     * pointers to individual string buffers.  Unfortunatly
		     * there isn't any good way to indicate the maximum
		     * size of the individual strings.
		     */
		    char	**buf = va_arg(args, char **) ;
		    char	 *elem ;

		    while  (nelem-- && len-- && pscanf(f, newfmt, *buf++));
		}
		    break ;

		case enc_image:
		    /*
		     * This is complicated by the fact that each image
		     * is arbitrarily long, and has a type and a length
		     * associated with it.
		     *
		     * For now, we will just dis-allow reading arrays of
		     * images via pscanf().
		     */
		    break ;

		default:
		    break ;
		}


		if  (nelem)	{
		    while  (nelem--)	ps_skip (f) ;
		    return -1 ;
		}
	    }
	    break;
	    
	case enc_new_tag:
	    if  (dtype != enc_new_tag)	return -1 ;
	    *va_arg(args, int *) = (psio_getc(f) << 8) | psio_getc(f) ;
	    break ;
	    
	    
	case32(enc_usercommon):
	    if  (dtype != enc_usercommon)	return -1;
	    *va_arg(args, int*) = c & 0x1f ;
	    break ;

	case enc_lusercommon:
	    if  (dtype != enc_usercommon)	return -1;
	    *va_arg(args, int*) = ((c & 0x03) << 8) + (psio_getc(f) + 32);
	    break ;
	    
	case enc_eusercommon:
	    if  (dtype != enc_usercommon)	return -1;
	    *va_arg(args, int*) = (psio_getc(f) << 8) + psio_getc(f) + 1056;
	    break ;
	    
	case enc_nonobject:
	    /*
	     * There's no appropriate c data type for this, so we won't
	     * even eat a parameter out of the va_list; but there isn't
	     * any particular reason to prevent an application from
	     * expecting a non-object token - so we'll just ensure that
	     * that is what they were asking for...
	     */
	    if  (dtype != enc_nonobject)	return -1;
	    break;
				   
	case enc_binary:
	case enc_extended:
	    /*
	     * These tokens is reserved, but the formats haven't been
	     * defined yet; so we can't even eat the right number of
	     * characters...
	     */
	    
	default:
	    return -1;
	}
    }
    va_end(args);
    return 0;
}

static
_psfilbuf(p, blockok)
    PSFILE *p;
{
    char *free_buffer;
    int	bytes_read;
    int    avail;
    int fcntl_flags;
    int read_errno;
    extern int errno;
    if (p->cnt == 0 && p->bufsiz > PSKEEPBUFSIZ)
	psio_freebuf(p);
    INITBUF(p);
    while ((avail = p->bufsiz - p->cnt) <= 0) {
	if (psio_expandbuf(p, 0) < 0)
	    return -1;
    }
    if (p->ptr > p->base) {
	if (p->cnt > 0)
	    bcopy((char *)p->ptr, (char *)p->base, p->cnt);
	p->ptr = p->base;
    }
    free_buffer = (char *) p->base + p->cnt;
    if (!blockok) {
	/* Remember original flags */
	if ((fcntl_flags = fcntl(p->file, F_GETFL, 0)) < 0)
	    return -1;
    }
    while (1) {
	if (!blockok && !(fcntl_flags & O_NDELAY)) {
	    /* Set to be non-blocking */
	    if (fcntl(p->file, F_SETFL, fcntl_flags | O_NDELAY) < 0)
		return -1;
	}
	bytes_read = read(p->file, free_buffer, avail);
	read_errno = errno;
	if (!blockok && !(fcntl_flags & O_NDELAY)) {
	    /* Restore original flags */
	    if (fcntl(p->file, F_SETFL, fcntl_flags) < 0)
		return -1;
	}
	if (bytes_read > 0) {
	    p->cnt += bytes_read;
	    return 0;
	}
	if (bytes_read == 0) {
	    p->flag |= PSEOF;
	    return -1;
	}
	if (read_errno == EINTR) {
	    continue;
	} else if (read_errno == EWOULDBLOCK) {
	    if (blockok)
		psio_wait(p->file, 1);
	    else
		return -1;
	    continue;
	} else {
	    p->flag |= PSERR;
	    p->cnt = 0;
	    return -1;
	}
    }
}

static
_psreset(p)
    PSFILE *p;
{
    if (p->protected_size) {
	if (p->cnt > 0) {
	    bcopy((char *)p->ptr, (char *)p->base + p->protected_size, p->cnt);
	    p->cnt += p->protected_size;
	}
	else
	    p->cnt = p->protected_size;
	p->ptr = p->base;
	p->protected_size = 0; 
    }
}

static
_psgetoplength(ptr)
    unsigned char *ptr;
{
    char c;
    c = oplength[*ptr];
    if (c <= 0) {
	switch (c) {
	case  0:
	    /*
	     * Special case for enc_image.  First parameter byte is
	     * (format-type << 2) | bytes-in-length
	     */
	    c = 1 - ((*++ptr) & 0x03) ;
	    /* Fall into loop below */

	case -2:
	case -3:
	case -4:
	case -5: {
	    int len = 0;
	    while (++c < 0) {
		len = len << 8 + *++ptr;
	    }
	    return (len + 2);
	}

	default:
		return 1;
        }
    } else return c;
}

/* For the following routines, here are the entry/exit conditions (the
 * state of the PostScriptInput structure between procedure calls):
 *
 *	p->base always points to the beginning of the input buffer.
 *	p->bufsiz is always the size of the input buffer.
 *	p->protected_size indicates the number of characters at the beginning
 *		of the buffer which were skipped over from the last call
 *		to ps_checkfor(method = PSIO_WAIT_TAG).  All other calls
 *		currently leave p->protected_size = 0.  After psio_checkfor
 *		leaves protected_size > 0, some I/O is done temporarily by
 *		pscanf from the place in the buffer where the tag was
 *		found by ps_checkfor.  The next call to one of these functions
 *		will rejoin the buffer by calling _psreset.
 *	p->ptr points to the current byte to be read.  If ps_checkfor has
 *		found some tag for synchronous input, then p->ptr will point
 *		to the first yet-to-be-read character beyond the protected
 *		portion.  In all other cases, p->ptr will point to the first
 *		yet-to-be-read character from the beginning of the buffer.
 *	p->cnt points to the number of valid characters following p->ptr.
 *		Again, this may or may not be all of the characters in the
 *		buffer depending on a recent call to ps_checkfor.  Generally,
 *		p->cnt + p->protected_size == all of the yet-to-be-read
 *		characters in the entire buffer.
 *
 * Possible scenarios:
 *
 *	p->base	      p->protected_size	p->ptr		p->cnt	p->bufsiz
 *	|ccccccccccccc|.................|ccccccccccccccc|.......|
 * ps_checkfor found a tag at p->base+p->protected_size and I/O is continuing
 * at p->ptr via pscanf.  None of the other ps_??? functions have been
 * called since.
 *
 *	p->protected_size
 *	p->base		p->ptr			p->cnt		p->bufsiz
 *	|...............|ccccccccccccccccccccccc|...............|
 * Input is currently going on at p->ptr (either by pscanf or by the
 * ps_??? functions).  ps_checkfor has not been called recently.
 */

/* What is the type of the next token? */
int
ps_tokentype (p)
    PSFILE	*p;
{
    INITBUF(p);
    FLUSH_OUTPUTSIDE(p);
    PSRESET(p);
    while (B_TRUE) {
	if  (p->cnt > 0)
	{
	    int		i = (p->ptr[0] & enc_mask) ;


	    if  (i < 128)			return (0) ;
	    else switch (i)
	    {
	      case16(enc_int):			return (enc_int) ;
	      case16(enc_short_string):		return (enc_short_string) ;
	      case4(enc_string):		return (enc_string) ;
	      case enc_IEEEfloat:		return (enc_IEEEfloat) ;
	      case enc_IEEEdouble:		return (enc_IEEEdouble) ;
	      case enc_syscommon2:		return (enc_syscommon2) ;
	      case4(enc_lusercommon):		return (enc_lusercommon) ;
	      case enc_eusercommon:		return (enc_eusercommon) ;
	      case enc_boolean:			return (enc_boolean) ;
	      case enc_image:			return (enc_image) ;
	      case enc_earray:			return (enc_earray) ;
	      case32(enc_syscommon):		return (enc_syscommon) ;
	      case32(enc_usercommon):		return (enc_usercommon) ;
	      case enc_nonobject:		return (enc_nonobject) ;
	      case enc_new_tag:			return (enc_new_tag) ;
	      case enc_binary:			return (enc_binary) ;
	      case enc_extended:		return (enc_extended) ;
	      Default:				return (-1) ;
	    }
	}
	
	if (_psfilbuf(p, 1) < 0)		return (-1) ;
    }
}	/*  ps_tokentype() */


/* How many bytes will it take to store the next data object? */
int
ps_itemlength (p)
    PSFILE	*p;
{
    switch (ps_tokentype (p))
    {
    case enc_short_string:	return (p->ptr[0] & 0x0f) ;
	
    case enc_string:	{
	/*
	 * byte 0:		enc_string + w		(0 <= w <= 3)
	 * bytes 1..(w+1)	length
	 * bytes w...		string data
	 */
	int		 w = (p->ptr[0] & 0x03) + 1;
	unsigned char	*q = p->ptr;
	int		 l = 0;
	

	while  (p->cnt < w) {
	    if  (_psfilbuf(p, 1) < 0)	return -1;
	}

	while  (w--)	l = (l << 8) | *(++q) ;

	return (l) ;
    }
	
    case enc_larray:
    case enc_earray:	{
	/*
	 * byte 0:		enc_?array
	 * bytes 1..2:		length
	 * bytes 3...		data
	 *
	 * Note that this returns number of elements, not actual size.
	 */
	while  (p->cnt < 3) {
	    if  (_psfilbuf(p, 1) < 0)	return -1;
	}

	return ((p->ptr[1] << 8) | p->ptr[2]) ;
    }

    case enc_image: {
	/*
	 * byte 0:			enc_image
	 * byte 1:			(tl << 2) | ll	 (0<=tl<=3) (0<=ll<=3)
	 * bytes 2..(tl+2)		image data type
	 * bytes (tl+3)..(tl+ll+3)	image data length
	 * bytes (tl+ll+4)...		image data
	 */
	while  (p->cnt < 2) {
	    if  (_psfilbuf(p, 1) < 0)	return -1;
	}

    	{
	    int			 ll = (p->ptr[1] & 0x03) + 1;
	    int			 tl = ((p->ptr[1] >> 2) & 0x03) + 1;
	    int			 l = 0;
	    unsigned char	*q = &p->ptr[tl + 1];

	    
	    while  (p->cnt < (tl+ll+2)) {
		if  (_psfilbuf(p, 1) < 0)	return -1;
	    }

	    while (--ll)	l = (l << 8) | *(q++) ;

	    return (l) ;
	}
    }


	/*
	 * Basic simple data types (plus enc_tag)
	 */
    case 0:			return (1) ;
    case enc_int:		return (sizeof(int)) ;
    case enc_new_tag:		return (sizeof(int)) ;
    case enc_IEEEfloat:		return (sizeof(float)) ;
    case enc_IEEEdouble:	return (sizeof(double)) ;
    case enc_boolean:		return (sizeof(boolean_t)) ;

	/*
	 * No client-side representation, or not implemented yet.
	 */
    case enc_syscommon2:	return (-1) ;
    case enc_lusercommon:	return (-1) ;
    case enc_syscommon:		return (-1) ;
    case enc_nonobject:		return (-1) ;
    case enc_binary:		return (-1) ;
    case enc_extended:		return (-1) ;
    Default:			return (-1) ;
    }
}	/*  ps_itemlength() */

/* are we looking at a particular tag? */
ps_lookingat(p, tag)
    PSFILE *p;
{
    INITBUF(p);
    FLUSH_OUTPUTSIDE(p);
    PSRESET(p);
    while (p->cnt < 3) {
	if  ((p->cnt > 0)		&&
	     (p->ptr[0] != enc_new_tag)	&&
	     (p->ptr[0] != enc_old_tag))
	{
	    return 0;
	}
	
	if (_psfilbuf(p, 1) < 0)
	    return -1;
    }
    if (comparetag(p->ptr, tag)) {
	p->ptr += 3;
	p->cnt -= 3;
	return 1;
    }
    return 0;
}

/* are we looking at a particular tag? */
ps_currenttag(p, method, tagbuf)
    PSFILE *p;
    int method;
    int *tagbuf;
{
    INITBUF(p);
    FLUSH_OUTPUTSIDE(p);
    PSRESET(p);
    while (p->cnt < 3) {
	if  ((p->cnt > 0)		&&
	     (p->ptr[0] != enc_new_tag)	&&
	     (p->ptr[0] != enc_old_tag))
	{
	    return 0;
	}

	if (_psfilbuf(p, 1) < 0)
	    return -1;
    }
    if ( (p->ptr[0] != enc_new_tag)  && (p->ptr[0] != enc_old_tag))
	return 0;
    
    *tagbuf = formtag(p->ptr);
    if (method == PSIO_GET_TAG) {
	p->ptr += 3;
	p->cnt -= 3;
    }
    return 1;
}

/* Is a particular tag or any event waiting in the input */
int
ps_checkfor(PSFILE *p, int method, int tag)
{
    unsigned char *examine;
    int bytes_needed, bytes_examined;
    INITBUF(p);
    FLUSH_OUTPUTSIDE(p);
    PSRESET(p);
    if (p->ptr > p->base) {
	if (p->cnt > 0)
	    bcopy((char *)p->ptr, (char *)p->base, p->cnt);
	p->ptr = p->base;
    }
    bytes_examined = 0;
    bytes_needed = (method == PSIO_CHECK_INPUT) ? 1 : 3;
    while (1) {
	while (p->cnt - bytes_examined < bytes_needed) {
	    if (_psfilbuf(p, (method == PSIO_WAIT_TAG)) < 0)
		return (psio_error(p) || psio_eof(p)) ? -1 : 0;
	}
	examine = p->base + bytes_examined;
	if (method == PSIO_CHECK_INPUT || comparetag(examine, tag)) {
	    if (method == PSIO_WAIT_TAG) {
		p->protected_size = bytes_examined;
		p->ptr = examine + 3;
		p->cnt -= (bytes_examined + 3);
	    }
	    return 1;
	}
	bytes_examined += _psgetoplength (examine);
    }
}

/* wait for some particular tag, included for binary compatibility */
ps_waitfor(p, tag)
    PSFILE *p;
{
    return ps_checkfor(p, PSIO_WAIT_TAG, tag);
}

/* skip over some event in the buffer */
/*
 * REMIND: If event to skip is an enc_?array, should the elements be skipped?
 */
ps_skip(p)
    PSFILE *p;
{
    int eventsize = 1;
    int  sizeknown = 0;
    int  used = 0;
    INITBUF(p);
    FLUSH_OUTPUTSIDE(p);
    PSRESET(p);
    while (eventsize) {
	if (p->cnt > 1 && !sizeknown) {
	    eventsize = _psgetoplength(p->ptr);
	    sizeknown = 1;
	}
	if (sizeknown) {
	    if (eventsize > p->cnt)
		used = p->cnt;
	    else
		used = eventsize;
	    p->cnt -= used;
	    p->ptr += used;
	    eventsize -= used;
	}
	if (eventsize) {
	    if (_psfilbuf(p, 1) < 0)
		return -1;
	}
    }
    return 1;
}

#if defined(vax)

/* What IEEE single precision floating point looks like on a Vax */
struct	ieee_single {
	unsigned int	mant: 23;
	unsigned int	exp     : 8;
	unsigned int	sign    : 1;
};

/* Vax single precision floating point */
struct	vax_single {
	unsigned int	mant1 : 7;
	unsigned int	exp       : 8;
	unsigned int	sign      : 1;
	unsigned int	mant2 : 16;
};

#define VAX_SNG_BIAS	0x81
#define IEEE_SNG_BIAS	0x7f

static struct sgl_limits {
	struct vax_single s;
	struct ieee_single ieee;
} sgl_limits[2] = {
	{{ 0x7f, 0xff, 0x0, 0xffff },	/* Max Vax */
	{ 0x0, 0xff, 0x0 }},		/* Max IEEE */
	{{ 0x0, 0x0, 0x0, 0x0 },	/* Min Vax */
	{ 0x0, 0x0, 0x0 }}		/* Min IEEE */
};

/* This routine is typically called with lp, and rfp pointing to
 * the same location (as a union). You can not modify part of rfp
 * and expect lp not to be changed.
 */
ieee_vax_float(lp, rfp)
	long *lp;
	float *rfp;
{
	struct ieee_single is;
	struct vax_single *vsp;
	struct sgl_limits *lim;
	int i;


	is = *((struct ieee_single *)lp);
	vsp = (struct vax_single *)rfp;
	for (i = 0, lim = sgl_limits;
		i < sizeof(sgl_limits)/sizeof(struct sgl_limits);
		i++, lim++) {
		if ((is.exp == lim->ieee.exp) &&
			(is.mant == lim->ieee.mant)) {
			*vsp = lim->s;
			goto returnit;
		}
	}
	vsp->exp = is.exp - IEEE_SNG_BIAS + VAX_SNG_BIAS;
	vsp->mant2 = is.mant;
	vsp->mant1 = (is.mant >> 16);
returnit:
	vsp->sign = is.sign;
}

#endif
