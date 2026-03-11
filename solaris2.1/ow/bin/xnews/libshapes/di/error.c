#ident "@(#)error.c	23.2 91/07/07 LIBSHAPES/DI SMI"  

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


/****
 *
 *	@@@@@  @@@@   @@@@    @@@   @@@@
 *	@      @   @  @   @  @   @  @   @
 *	@@@@   @@@@   @@@@   @   @  @@@@
 *	@      @   @  @   @  @   @  @   @
 *	@@@@@  @   @  @   @   @@@   @   @
 *
 *	ERROR - Shapes Error Handling
 *
 ********/
#include "di/shapes.h"
#include "sh_CTX.h"

/****
 *
 * sh_error_get()
 * Returns internal error and resets to 0.
 *
 * sh_error_print()
 * Returns internal error code and prints error message.
 *
 ****/
Unsgn8
sh_error_get()
{
	Unsgn8	n;

	n = sh_err_no;
	sh_err_no = 0;
	return (n);
}

Unsgn8
sh_error_print()
{
extern	char	*sh_err_str;
	Unsgn8	n;

	if (sh_err_no)
	   printf("Error #%d %s\n", n, sh_err_str);
	return (sh_error_get());
}

/****
 *
 * sh_error_int(n, msg)
 * Issue internal error. If there has already been an internal
 * error, the new error code is not saved.
 *
 * sh_fatal_int(n, msg)
 * Issue fatal internal error. Override existing error if necessary.
 *
 ****/
void
sh_error_int(n, msg)
/*    --needs--			 */
	Unsgn8	n;		/* new error code */
	char	*msg;		/* new error message */
{
#ifdef	DEBUG
	printf("Error #%d %s\n", n, msg);
#endif	/* DEBUG */
	if (sh_err_no == 0) sh_err_no = n;
}

void
sh_fatal_int(n, msg)
/*    --needs--			 */
	Unsgn8	n;		/* new error code */
	char	*msg;		/* new error message */
{
#ifdef	DEBUG
	printf("Error #%d %s\n", n, msg);
#endif	/* DEBUG */
	sh_err_no = n;
}

/****
 *
 * sh_error_ctx(ctx, n, msg)
 * Issue context error. If the CTX_ERROR attribute is non-zero
 * the new error code is not saved.
 *
 * sh_fatal_ctx(ctx, n, msg)
 * Issue fatal context error. Override existing CTX_ERROR value.
 *
 ****/
void
sh_error_ctx(ctx, n, msg)
/*    --needs--			 */
FAST	CONTEXT	ctx;
	Unsgn8	n;		/* new error code */
	char	*msg;		/* new error message */
{
#ifdef	DEBUG
	printf("Error #%d %s\n", n, msg);
#endif	/* DEBUG */
	if (ctx->CTX_ERROR == 0) ctx->CTX_ERROR = n;
}

void
sh_fatal_ctx(ctx, n, msg)
/*    --needs--			 */
FAST	CONTEXT	ctx;
	Unsgn8	n;		/* new error code */
	char	*msg;		/* new error message */
{
#ifdef	DEBUG
	printf("Error #%d %s\n", n, msg);
#endif	/* DEBUG */
	ctx->CTX_ERROR = n;
}
