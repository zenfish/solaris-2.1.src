/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Pointer.cc 1.13     92/10/23 SMI"

/*
 *  Internal gneral 2D and 3D pointer class definitions
 */

#include <stdio.h>
#include <stdlib.h>
#include "xgl/xgl.h"
#include "xgli/Pointer.h"

void XglPointer::memAlloc(Xgl_usgn32  num)
{
    currentPtr = basePtr = (void*) malloc((unsigned int) num*size);
    if (!currentPtr) {
      // TODO: will system state exist here ? Can XGL_DI_ERROR()
      // be called
      // XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_OBJ, NULL, NULL);
#     ifdef XGL_DBG
      fprintf(stderr,"malloc() failure in XglPointer::memAlloc()\n");
#     endif
      return ;
    }
    stepSize = size;
    offset = 0;
}


void XglPointer::memFree()
{
    free((char*) basePtr);
    currentPtr = (void*) NULL;
    stepSize = 0;
}


void XglPointer::print(char  *name)
{
#ifdef XGL_DEBUG
    fprintf(stderr, "%s:\n", name);
    fprintf(stderr, "         Base   : 0x%x\n", basePtr);
    fprintf(stderr, "         Current: 0x%x\n", currentPtr);
    fprintf(stderr, "         Step   : %d\n", stepSize);
    fprintf(stderr, "         Offset : %d\n", offset);
    fprintf(stderr, "         Size   : %d\n", size);
#endif
}
