/* @(#)ck_free.c	2.1 - 90/07/16 */

/* Free.c -- corresponds to Malloc */


void
ck_free( ptr )
void *ptr;
{
	if( ptr ) free( ptr );
}
