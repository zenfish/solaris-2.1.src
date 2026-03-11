/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ident	"@(#)g721_states.c	1.6	91/04/19 SMI" 	/* from libaudio */

/*
 * g721_states.c
 *
 * Description:
 *
 *
 * g721_create_state(),g721_init_state(),g721_destroy_state() -
 *
 * These routines create (allocate), initialize, and destroy (free) 
 * G721_STATE structures used to maintain the states of the encoder and
 * decoder between calls.
 */

#include <math.h>
#include "libaudio.h"
#include "libaudio_impl.h"
#include "ulaw2linear.h"
#include "audio_hdr.h"
#include "audio_g721.h"

/*
 * g721_init_state()
 *
 * Description:
 *
 * This routine initializes and/or resets the G721_STATE structure
 * pointed to by 'state_ptr'.
 */
void g721_init_state(G721_STATE *state_ptr)
{
	int cnta;

	state_ptr->yl = 34816;
	state_ptr->yu = 544;
	state_ptr->dms = 0;
	state_ptr->dml = 0;
	state_ptr->ap = 0;
	for (cnta = 0; cnta < 2; cnta++) {
		state_ptr->a[cnta] = 0;
		state_ptr->pk[cnta] = 0;
		state_ptr->sr[cnta] = 32;
	}
	for (cnta = 0; cnta < 6; cnta++) {
		state_ptr->b[cnta] = 0;
		state_ptr->dq[cnta] = 32;
	}
	state_ptr->td = 0;

	state_ptr->leftover = s2u(0);
	state_ptr->leftover_flag = 0;
}

/*
 * g721_create_state()
 *
 * Description:
 *
 * This routine allocates space for a 'G721_STATE' structure,
 * initializes it and returns a pointer to this structure.
 *
 * Notes:
 *
 * If unable to allocate the space, NULL is returned.
 */
G721_STATE *g721_create_state(void)
{
	G721_STATE *state_ptr;

	if ((state_ptr = CALLOC(1, G721_STATE)) != NULL)
		g721_init_state(state_ptr);
	return (state_ptr);
}

/* 
 * g721_state_destroy()
 *
 * Description:
 *
 * This routine frees the G721 state structure pointed
 * to by 'state_ptr'.
 *
 */
void g721_destroy_state(G721_STATE *state_ptr)
{
	FREE(state_ptr);
}
