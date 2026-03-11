/* @(#)cmc.h 1.3 90/11/16 */

/*
** Copyright (c) 1990 by Sun Microsystems, Inc.
*/

/*
** Definitions for all Colormap compacting operations
*/

#ifndef CMC_INCLUDE
#define CMC_INCLUDE


/*
** External Data
*/

extern char	*display_name;
extern char	*basename;
extern int	warn;


/*
** External Functions
*/

extern void	fatal_error();
extern void	cmc_save();
extern void	cmc_init();
extern void	cmc_show();
extern void	cmc_discard();
extern void	cmc_dealloc();
extern void	cmc_NeWSinit();


#endif  !CMC_INCLUDE
