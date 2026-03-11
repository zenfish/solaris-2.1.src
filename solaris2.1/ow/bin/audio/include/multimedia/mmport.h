/*      @(#)mmport.h 1.2 89/07/07 Copyright 1989 Sun Microsystems	*/
#ifndef _mmport_h
#define _mmport_h

#ifdef OSK
#define L_SET	(0)
#define L_INCR	(1)
#define L_XTND	(2)
#define EMFILE  (-1523)
typedef long off_t;
#define HUGE_VAL HUGE
#define PAGESIZE 4096
#define O_RDONLY	(0)
#define O_WRONLY	(1)
#define O_RDWR		(2)
#define NOFILE	_NFILE
#endif

#endif
