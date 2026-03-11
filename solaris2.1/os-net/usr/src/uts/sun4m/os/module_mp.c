/*
 * Copyright (c) 1990 - 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)module_mp.c	1.4	92/10/08 SMI"

#include <sys/machparam.h>
#include <sys/module.h>

#ifndef	lint
extern void mp_mmu_flushall();
extern void mp_mmu_flushctx();
extern void mp_mmu_flushrgn();
extern void mp_mmu_flushseg();
extern void mp_mmu_flushpage();
extern void mp_mmu_flushpagectx();
#else
void mp_mmu_flushall(){}
void mp_mmu_flushctx(){}
void mp_mmu_flushpage(){}
void mp_mmu_flushpagectx(){}
void mp_mmu_flushrgn(){}
void mp_mmu_flushseg(){}
#endif

void	(*s_mmu_flushall)() = 0;
void	(*s_mmu_flushctx)() = 0;
void	(*s_mmu_flushrgn)() = 0;
void	(*s_mmu_flushseg)() = 0;
void	(*s_mmu_flushpage)() = 0;
void	(*s_mmu_flushpagectx)() = 0;

#ifndef lint
extern void mp_vac_usrflush();
extern void mp_vac_ctxflush();
extern void mp_vac_rgnflush();
extern void mp_vac_segflush();
extern void mp_vac_pageflush();
extern void mp_vac_pagectxflush();
extern void mp_vac_flush();
#else
void mp_vac_usrflush(){}
void mp_vac_ctxflush(){}
void mp_vac_rgnflush(){}
void mp_vac_segflush(){}
void mp_vac_pageflush(){}
void mp_vac_pagectxflush(){}
void mp_vac_flush(){}
#endif

void	(*s_vac_usrflush)() = 0;
void	(*s_vac_ctxflush)() = 0;
void	(*s_vac_rgnflush)() = 0;
void	(*s_vac_segflush)() = 0;
void	(*s_vac_pageflush)() = 0;
void	(*s_vac_pagectxflush)() = 0;
void	(*s_vac_flush)() = 0;

#ifndef lint
extern void mp_cache_flushall();
extern void mp_cache_flushctx();
extern void mp_cache_flushrgn();
extern void mp_cache_flushseg();
extern void mp_cache_flushpage();
extern void mp_cache_flushpagectx();
#else
void mp_cache_flushall() {}
void mp_cache_flushctx() {}
void mp_cache_flushrgn() {}
void mp_cache_flushseg() {}
void mp_cache_flushpage() {}
void mp_cache_flushpagectx() {}
#endif

void		(*s_cache_flushall)() = 0;
void		(*s_cache_flushctx)() = 0;
void		(*s_cache_flushrgn)() = 0;
void		(*s_cache_flushseg)() = 0;
void		(*s_cache_flushpage)() = 0;
void		(*s_cache_flushpagectx)() = 0;

/*
 * Support for multiple processors
 */
#define	TAKE(name)	s_##name = v_##name; v_##name = mp_##name

mp_setfunc()
{

	TAKE(mmu_flushall);
	TAKE(mmu_flushctx);
	TAKE(mmu_flushrgn);
	TAKE(mmu_flushseg);
	TAKE(mmu_flushpage);
	TAKE(mmu_flushpagectx);
	TAKE(vac_usrflush);
	TAKE(vac_ctxflush);
	TAKE(vac_rgnflush);
	TAKE(vac_segflush);
	TAKE(vac_pageflush);
	TAKE(vac_pagectxflush);
	TAKE(vac_flush);
	TAKE(cache_flushall);
	TAKE(cache_flushctx);
	TAKE(cache_flushrgn);
	TAKE(cache_flushseg);
	TAKE(cache_flushpage);
	TAKE(cache_flushpagectx);
#undef	TAKE
	v_mmu_writepte = v_mp_mmu_writepte;	/* use the module's mp func */
}
