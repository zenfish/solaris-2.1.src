#ident  "@(#)gt_hat_conf.c  1.1 92/09/23 SMI"
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * gt_hat_conf.c -- interface routines for multiple hats.
 * Should really become part of common/vm/hat_conf.c.
 * If approved as part of the ddi, change names from gt_ to ddi_.
 */

/*
 * This stuff is from common/vm/hat_conf.c and can go away if this
 * file becomes the lower part of common/vm/hat_conf.c.
 */
extern struct hatsw *hattab;
#define NHATTAB 4

/*
 * The model is not defined, but extant code in hat.c presumes that
 * the last hatsw entry in hattab will never be used as the NULL 
 * pointers are relied upon to terminate the loops in hat_memload()
 * and hat_init(). Based on this model the code in hat_getops() is
 * wrong as it potentially transits the loop one too many times.
 */

/*
 * gt_hat_configure() - configure a hat into the system.
 *
 * INPUT:	hat_name_p -- address of a string containing the name.
 *		hat_ops_p -- address of hatops struct already 
 *			initialized for the hew hat.
 *
 * OUTPUT:	Pointers to the name and struct hatops are loaded
 *		into the hattab array if possible. The initialization 
 *		routine of the hat is called as the last step of
 *		configuring in the hat.
 *
 * NOTE:	It is presumed that the spaces pointed to by both
 *		hat_name and hat_ops_p will remain valid until a 
 *		sucessful gt_hat_unconfigure() operation completes.
 *
 * RETURN:	DDI_SUCCESS if the hat_configure is successful.
 *		DDI_FAILURE if the hat_configure is unsuccessful.
 *		Failure could be because of:
 *			The hattab array is found in an illegal state.
 *				NULL entries before initialized ones.
 *				Missing terminating NULL entry.
 *			Another hat with the same name is already
 *				configured into the system. This must
 *				be an error based on how hat_getops()
 *				works.
 *			No more slots available in the hattab array.
 *			Hat_name_p is NULL or points to a NULL string.
 *			Hat_ops_p is NULL.
 *		It would be nice to pass back a code indicating why
 *		gt_hat_configure() fails. This would need to be 
 *		defined by the DDI architects. XXX
 */
int
gt_hat_configure(char *hat_name_p, struct hatops *hat_ops_p)
{
	struct hatsw *hatsw_p;			/* hattab slot ptr   */
	struct hatsw *last_hatsw_slot_p;	/* last hattab slot  */

	mutex_enter(&hat_mutex);

	/*
	 * The last slot must contain only NULL pointers.
	 * Check the current configuration.
	 */
	last_hatsw_slot_p = &hattab[NHATTAB - 1];
	if (last_hatsw_slot_p->hsw_name || last_hatsw_slot_p->hsw_ops)
		goto error_out;		/* hattab configured wrong */

	if ((! hat_name_p) || (! hat_ops_p))
		goto error_out;		/* bad argument error */

	if (*hat_name_p == '\0')
		goto error_out;		/* null name error */

	for (hatsw_p = &hattab[0] ;
			hatsw_p < last_hatsw_slot_p ; ++hatsw_p)
	{
		/*
		 * Check for good empty slot.
		 */
		if ((! hatsw_p->hsw_name) && (! hatsw_p->hsw_ops))
		{
			/*
			 * Found one, Check that the next slot will
			 * serve as a terminator.
			 */
			++hatsw_p;  /* points to would be terminator */
			if (hatsw_p->hsw_name || hatsw_p->hsw_ops)
			{
				goto error_out;	/* table config error*/
			}
			--hatsw_p;  /* points to slot to put hat in  */

			/*
			 * OK, configure and init the hat.
			 */
			hatsw_p->hsw_name = hat_name_p;
			hatsw_p->hsw_ops = hat_ops_p;
			(*hatsw_p->hsw_ops->h_init)();
			goto success_out;
		}

		/*
		 * Check for same name already installed.
		 */
		if (strcmp(hatsw_p->hsw_name, hat_name_p) == 0)
		{
			/*
			 * Error, name of hat is already in use.
			 */
			goto error_out;
		}
	}

	/*
	 * If we got here, the table is full, and we're not in it.
	 */
	goto error_out;			/* sorry, no room */

success_out:
	mutex_exit(&hat_mutex);
	return DDI_SUCCESS;

error_out:
	mutex_exit(&hat_mutex);
	return DDI_FAILURE;
}

/*
 * gt_hat_unconfigure() - configure a hat out of the system.
 *
 * INPUT:	hat_name_p -- address of a string containing the name.
 *		hat_ops_p -- address of hatops struct which will
 *			become invalid. 
 *
 * OUTPUT:	Pointers to the name and struct hatops are removed
 *		from the hattab array if possible.
 *
 * NOTE:	This routine prevents the hat from being located by 
 *		name in the future. It does not release the hat's
 *		resources or delete any references to the hat that
 *		already exist.
 *
 * RETURN:	DDI_SUCCESS if the hat_configure is successful.
 *		DDI_FAILURE if the hat_configure is unsuccessful.
 *		Failure could be because of:
 *			The hattab array is found in an illegal state.
 *				NULL entries before initialized ones.
 *				Missing terminating NULL entry.
 *			Hat_name_p is NULL or points to a NULL string.
 *			Hat_ops_p is NULL.
 *			The name was not found.
 *			The name was found but the hat_ops_p did not
 *				match. This "can't happen".
 *		It would be nice to pass back a code indicating why
 *		gt_hat_unconfigure() fails. This would need to be 
 *		defined by the DDI architects. XXX
 */
int
gt_hat_unconfigure(char *hat_name_p, struct hatops *hat_ops_p)
{
	struct hatsw *hatsw_p;			/* hattab slot ptr   */
	struct hatsw *last_hatsw_slot_p;	/* last hattab slot  */
	struct hatsw *next_hatsw_slot_p;	/* next hattab slot  */

	mutex_enter(&hat_mutex);

	/*
	 * The last slot must contain only NULL pointers.
	 * Check the current configuration.
	 */
	last_hatsw_slot_p = &hattab[NHATTAB - 1];
	if (last_hatsw_slot_p->hsw_name || last_hatsw_slot_p->hsw_ops)
		goto error_out;		/* hattab configured wrong */

	if ((! hat_name_p) || (! hat_ops_p))
		goto error_out;		/* bad address error */

	if (*hat_name_p == '\0')
		goto error_out;		/* null name error */

	for (hatsw_p = &hattab[0] ;
			hatsw_p < last_hatsw_slot_p ; ++hatsw_p)
	{
		/*
		 * Check for terminator slot in array.
		 */
		if ((! hatsw_p->hsw_name) && (! hatsw_p->hsw_ops))
		{
			/* Reached end of array, and we're not in it */
			goto error_out;
		}

		/*
		 * Check for a name match.
		 */
		if (strcmp(hatsw_p->hsw_name, hat_name_p))
		{
			continue;	/* slot in use, but not ours */
		}

		/*
		 * If we got here, we found our name.
		 * Check the hat_ops_p.
		 */
		if (hatsw_p->hsw_ops != hat_ops_p)
		{
			/*
			 * The name was right, but the ops vector
			 * is wrong. This should never happen.
			 */
			goto error_out;	
		}

		/*
		 * If we got here, we found the correct slot, and
		 * hatsw_p points to it.
		 */
		break;

	}

	/*
	 * Decomission this slot (pointed to by hatsw_p), by
	 * copying each of the remaining slots toward the front
	 * of the array, thus packing the array. There is potential
	 * waste of effort here, but checking is just as expensive.
	 */
	for (next_hatsw_slot_p = hatsw_p + 1 ; 
			hatsw_p < last_hatsw_slot_p ;
				++hatsw_p, ++next_hatsw_slot_p)
	{
		*hatsw_p = *next_hatsw_slot_p;
	}

	mutex_exit(&hat_mutex);
	return DDI_SUCCESS;

error_out:
	mutex_exit(&hat_mutex);
	return DDI_FAILURE;
}
