/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PipeLib.cc	1.4	92/10/23 SMI"

#include "xgli/PipeLib.h"


// Empty funciton: force virtual destruction and prevent static definition
//     - XglGlobalState::XglPipeLibList destroys it as XglPipeLib
XglPipeLib::~XglPipeLib() {}
