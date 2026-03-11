/*      @(#)nmwdefs.h 1.16 89/08/15 Copyright 1988 Sun Microsystems	*/

#ifndef nmw_nmwdefs_h
#define nmw_nmwdefs_h

#include "c_varieties.h"
/**
 * Useful defines
 *
 * START_C_FUNC - declare this function with C linkage
 * END_C_FUNC - put at the end of the function
 *
 * CALLOC - allocate memory and clear it
 *		foo = CALLOC(15, char *);		-- alloc 15 ptrs
 *
 * MALLOC - allocate memory
 *		foo = MALLOC(struct foobar);		-- alloc 1 foobar
 *
 * REALLOC - re-allocate a larger amount of memory
 *		foo = REALLOC(foo, 10, struct foo);	-- extend to 10 foos
 *
 * FREE - de-allocate memory
 *
 * XXX - the (long) in the following defines is used to make
 * XXX   lint shut up about pointer alignment problems.
 **/
#define START_C_FUNC	extern "C" {
#define END_C_FUNC	} /* close extern "C" */
#define MALLOC(type)	\
	(type *)(long)malloc(sizeof (type))
#define CALLOC(number, type) \
	(type *)(long)calloc((unsigned)(number), sizeof (type))
#define REALLOC(ptr, number, type) \
	(type *)(long)realloc((char *)(ptr), (unsigned)(number) * sizeof (type))
#define FREE(ptr)	\
	(void) free((char *)(ptr))

/*
 * Definitions for useful things that may or may not be defined elsewhere.
 */
#ifndef NULL
#define NULL	(0)
#endif
#ifndef TRUE
#define TRUE	(1)
#endif
#ifndef FALSE
#define FALSE	(0)
#endif

/*
 * In general, this file includes only those things which are
 * necessary for this file to be included correctly.  Thus,
 * Include files should be justified.
 *
 * malloc.h is included because we define the MALLOC/CALLOC/REALLOC
 * 	macros - which will be used rather than malloc/calloc/realloc.
 * 	Since people who use MALLOC/CALLOC/REALLOC never use malloc/etc,
 *	they shouldn't need to include malloc.h themselves.
 */
#include <malloc.h>

/*
 * The rest of this file is separated into those things needed for
 * C++ and those things needed for standard C.
 */
#ifdef __cplusplus
/**********************************************************************
 *
 *	THESE ARE THE THINGS NEEDED BY C++
 *
 **********************************************************************/
/*
 * sys/types.h is included because caddr_t - which is needed
 *	because on_exit doesn't have a C++ definition.
 */
#include <sys/types.h> 
EXTERN_FUNCTION( int on_exit, (void (*)(int, caddr_t), caddr_t));

/**********************************************************************
 *
 *	END OF THINGS NEEDED BY C++
 *
 **********************************************************************/
#else
/**********************************************************************
 *
 *	THESE ARE THE THINGS NEEDED BY STANDARD C
 *
 **********************************************************************/
/*
 * sys/types.h is included because off_t is defined there.  off_t is
 *	needed to extern lseek.  Once lseek is defined in the appropriate
 *	header file, both the include <sys/types.h> and extern lseek
 *	lines can be removed.
 */
#include <sys/types.h>

/*
 * A set of "externs" that should be in various system header files,
 * but aren't.  Once they are in the appropriate system header files,
 * they should be removed from here and the appropriate headers included.
 *
 */
extern char *calloc(unsigned int, size_t);

extern char *getenv(const char *);

extern off_t lseek(int, long int, int);

extern char *realpath();

extern long strtol(const char *, char **, int);

/*
 * sprintf is tricky - it is currently defined as a char * for most, but
 * it is an int in the System V stuff - and Saber.
 */
#ifndef SABER
extern char *sprintf(char *, const char *, ...); /* XXX - in stdio.h, but only for vaxen */
#endif


/***********************************************************************
 *
 *	END OF THINGS NEEDED FOR STANDARD C
 *
 ************************************************************************/
#endif


#endif /*! nmw_nmwdefs_h */
