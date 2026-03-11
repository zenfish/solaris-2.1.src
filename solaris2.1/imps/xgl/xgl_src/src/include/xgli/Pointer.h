/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_POINTER_H
#define _XGLI_POINTER_H

#pragma ident	"@(#)Pointer.h	1.12	92/10/23 SMI"	/* SOURCE	*/

/* #define XGLI_MAX_LEVELS		15 *//*To get rid of bogus warning message */

class XglPointer {
  public:
    inline void	init (void*      base,
                      void*      current,
                      Xgl_usgn8  step,
                      Xgl_usgn8  offs,
                      Xgl_usgn8  ptsize) {
        basePtr = base;
        currentPtr = current;
        stepSize = step;
        offset = offs;
        size = ptsize;
    }

    inline void	 setCurrentPtr(void* p) {currentPtr = p;}
    inline void* getCurrentPtr() {return (currentPtr);}
    inline void* getBasePtr() {return (basePtr);}
    inline int	 getOffset() {return (offset);}
    inline int	 getStepSize() {return (stepSize);}
    inline void	 setStepSize(Xgl_usgn8 step) {stepSize = step;}
    inline void	 increment(Xgl_usgn32 nsteps) {
			    currentPtr = (void*)((char*)currentPtr +
							 nsteps*stepSize);
			}
    inline void	 decrement(Xgl_usgn32 nsteps) {
			    currentPtr = (void*)((char*)currentPtr -
							 nsteps*stepSize);
			}
    void	 memAlloc(Xgl_usgn32 num);
    void	 memFree();

    void         print(char *name);

  private:
    void*               basePtr;        // The original pointer
    void*               currentPtr;     // Working pointer
    Xgl_usgn8           stepSize;       // Bytes to step for the next one
    Xgl_usgn8           offset;         // Original offset
    Xgl_usgn8           size;           // Point size
    Xgl_usgn8		flags;		// status bits
};

#endif  /* _XGLI_POINTER_H */
