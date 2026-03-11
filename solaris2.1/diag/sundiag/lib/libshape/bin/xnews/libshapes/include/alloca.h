/*	@(#)alloca.h	1.4	88/08/19	SMI	*/

#ifndef _alloca_h
#define _alloca_h

#if defined(sparc)
# define alloca(x) __builtin_alloca(x)
#endif

#endif /*!_alloca_h*/
