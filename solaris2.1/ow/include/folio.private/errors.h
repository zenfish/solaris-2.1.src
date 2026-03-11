/*
 * @(#)errors.h 2.1 90/01/18
 *
 */
/*
 *************************************************************
 *                                                           *
 *   Copyright (c) 1989, 1987 by Sun Microsystems, Inc.      *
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

#define error_NOERROR       ((int8)0)
#define error_FATAL         ((int8)1)
#define error_NOTFATAL      ((int8)2)


extern	void	error_Clear();
/*
	Clears all past errors.
*/


extern	int32	error_GetCount();


extern	void	error_SetStatus(/*errptr,severity*/);
/*char	*errptr;*/
/*int8	severity;*/
/*
	To report a new error.
*/


extern	char	*error_GetNextError();
/*
	This function returns the most recent unread error message or 
	error_CLEAR if no more errors remain.
*/


extern	int8    error_GetSeverity();
/*
	This function returns the most recent unread error severity or
	error_NOERROR if no more error severities remain.
*/ 

extern	int8	error_GetNextSeverity();
/*
	This function returns the most recent unread error severity or
	error_NOERROR if no more error severities remain. It removes
	the current error from the stack of errors.
*/

