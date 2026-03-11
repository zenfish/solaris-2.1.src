#ident "@(#)cbx_server.h 1.3 92/01/27 CBX SMI"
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
/*-
 *-----------------------------------------------------------------------
 * These types are used on the server side. 
 *-----------------------------------------------------------------------
 */

 /* Info which is the same for each layer that identifies the global picture */
typedef struct cv_cbx_info {
    RCANVAS 		rend[2];	/* The rendering canvases */
    RCANVAS 		alpha[2]; 	/* the alpha canvases 	*/
    XID			layer0;		/* wid for layer0	*/
    unsigned  long	op;		/* The current blend op */
    int			update_time;	/* For simulated blend 	*/
    unsigned char	nlayers;	/* Number of layers 	*/
    unsigned		blend:1;	/*=1 if we are blending	*/
    unsigned		mode:1;	
} *CV_CBX_INFO;

#define CBX_TOP(cv) ((cv)->cbx.layer_num == 0 && (cv)->cbx.rend)




