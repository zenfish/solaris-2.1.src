/*
 * @(#)dlutil.h 1.1 90/11/11
 */

#ifndef _dlutil_h
#define _dlutil_h

/* OSI interface to dynamic library routines */
extern  FILE *osi_opentbl();
extern  void *osi_dlopen();
extern  void *osi_dlsym();
extern  int  osi_dlclose();

#endif /* _dlutil_h */
