/*
 *	@(#)wire_types.h 1.10 92/05/06 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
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

#ifndef _WIRE_TYPES_INCLUDED
#define _WIRE_TYPES_INCLUDED

#include <sys/types.h>

/*
 * We need <NeWS/psio.h> for the definition of boolean_t when we aren't
 * compiling under SVr4, which has it in <sys/types.h>
 */
#include <NeWS/psio.h>

typedef int		wire_Wire;

/*
 * This is primarily for backwards API compatability.
 */
typedef boolean_t	boolean ;

#if !defined(TRUE)
# define TRUE	B_TRUE
#endif

#if !defined(FALSE)
# define FALSE	B_FALSE
#endif


typedef struct {
    int	count;
    int	*array;
} wire_TokenArray;

typedef union arg {
    int	    	 integer;
    double 	 real;
    char	*string;
    boolean_t	 bool;
} wire_CommandLineArg;


#if (defined(__STDC__)  &&  __STDC__)  ||  defined(__cplusplus)  || defined(c_plusplus)
typedef	void	(*wire_Handler)(int tag, caddr_t user_data);
typedef int	(*wire_ArgHandler) (int argc, char *argv[], caddr_t values);
typedef void	(*wire_FileHandler)(caddr_t user_data);
#else
typedef	void	(*wire_Handler)();
typedef int	(*wire_ArgHandler)();
typedef void	(*wire_FileHandler)();
#endif

#endif
