/*	@(#)ds_popup.h 1.4 IEI SMI	*/

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_ds_popup_h
#define	_ds_popup_h

/*
 * Location ops 
 */
#define DS_POPUP_RIGHT 0	/* Place popup to right of baseframe */
#define DS_POPUP_LEFT 1		/* Place popup to left of baseframe */
#define DS_POPUP_ABOVE 2	/* Place popup above baseframe */
#define DS_POPUP_BELOW 3	/* Place popup below baseframe */
#define DS_POPUP_LOR 4		/* Place popup to right or left of baseframe */
#define DS_POPUP_AOB 5		/* Place popup above or below baseframe */

int	ds_position_popup();
int	ds_position_popup_rect();
int	ds_force_popup_on_screen();
int	ds_get_screen_size();
int	ds_center_items();

#endif /*!_ds_popup_h*/
