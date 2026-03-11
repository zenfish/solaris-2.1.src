
#ifndef lint
#ident	"@(#)prompts.h	1.2	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ifndef	_PROMPTS_
#define	_PROMPTS_


int	get_ncyl(void);
int	get_acyl(int n_cyls);
int	get_pcyl(int n_cyls, int p_cyls);
int	get_nhead(void);
int	get_phead(int n_heads, u_long *option);
int	get_nsect(void);
int	get_psect(u_long *option);
int	get_bpt(int n_sects, u_long *option);
int	get_rpm(void);
int	get_fmt_time(u_long *option);
int	get_cyl_skew(u_long *option);
int	get_trk_skew(u_long *option);
int	get_trks_zone(u_long *option);
int	get_atrks(u_long *option);
int	get_asect(u_long *option);
int	get_cache(u_long *option);
int	get_threshold(u_long *option);
int	get_min_prefetch(u_long *option);
int	get_max_prefetch(int min_prefetch, u_long *option);
int	get_bps(void);
int	get_drive_type(u_long *option);
char	*get_asciilabel(void);

#endif	_PROMPTS_
