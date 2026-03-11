/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIPELIB_H
#define _XGLI_PIPELIB_H

#pragma ident	"@(#)PipeLib.h	1.5	92/10/23 SMI"

#include "xgli/DbgObject.h"

//
// PipeLib class hierarchy:
//	Base class of the SwpLib and the DpLib classes, which further
//	derived to different subclasses by each pipeline implementation. 
//	No object will be created directly from this class.
//
// Purpose:
// 	Each PipeLib derived class object represents the loaded shared 
//	library of a device or software pipeline.  Currently there is
//	no operation in this class, it is used only to group DpLib and
//	SwpLib.
//
// Derived classes:  
//		DpLib
//		SwpLib
//

class XglPipeLib : public XglDbgObject {
public:
    // Empty funciton: force virtual destruction and prevent static definition 
    //     - XglGlobalState::XglPipeLibList destroys it as XglPipeLib
    virtual ~XglPipeLib();
};


#endif  /* _XGLI_PIPELIB_H */
