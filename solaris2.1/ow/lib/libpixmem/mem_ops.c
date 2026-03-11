/* @(#)mem_ops.c 1.2 91/06/25 SMI */

/*
 * Copyright 1987 by Sun Microsystems,  Inc.
 */

/* This source was adapted from libpixrect sources
 * with minimal alterations.  What was used was ported
 * for acc compatibility also.
 *
 * The additional mem_oldcallN() routines (N=>1,11)
 * are there in case old vectors get called, this will
 * assist in isolating the problem...  >mag<
 */

#include <sys/types.h>
#include <pixrect/pixrect.h>
#include <pixrect/memvar.h>

#include <varargs.h>

void mem_oldcall1(va_list);
void mem_oldcall2(va_list);
void mem_oldcall3(va_list);
void mem_oldcall4(va_list);
void mem_oldcall5(va_list);
void mem_oldcall6(va_list);
void mem_oldcall7(va_list);
void mem_oldcall8(va_list);
void mem_oldcall9(va_list);
void mem_oldcall10(va_list);
void mem_oldcall11(va_list);

struct pixrectops mem_ops

#if !defined(SHLIB_SA)
= {
	(int(*)())mem_oldcall1,
	(int(*)())mem_oldcall2,
	(int(*)())mem_oldcall3,
	0,
	(int(*)())mem_destroy,
	(int(*)())mem_oldcall4,
	(int(*)())mem_oldcall5,
	(int(*)())mem_oldcall6,
	(Pixrect *(*)())mem_oldcall7,
	(int(*)())mem_oldcall8,
	(int(*)())mem_oldcall9,
	(int(*)())mem_oldcall10,
	(int(*)())mem_oldcall11
}
#endif
;

/*
 * mem_oldcallN(variable list)
 *   this is really a set of stubs in case old routines get called
 *   therefore the variable arg list and error message... >mag<
 *   No other easy way to determine which stub was called
 *   that is why call1,call2...
 */

void mem_oldcall1(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_rop stub\n");
 }

void mem_oldcall2(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_stencil stub\n");
 }

void mem_oldcall3(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_batchrop stub\n");
 }

void mem_oldcall4(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_get stub\n");
 }

void mem_oldcall5(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_put stub\n");
 }

void mem_oldcall6(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_vector stub\n");
 }

void mem_oldcall7(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_region stub\n");
 }

void mem_oldcall8(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_putcolormap stub\n");
 }

void mem_oldcall9(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_getcolormap stub\n");
 }

void mem_oldcall10(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_putattributes stub\n");
 }

void mem_oldcall11(var)
  va_list    var;
 {
   printf("mem_oldcall:[mem_ops.c] trying to call mem_getattributes stub\n");
 }


