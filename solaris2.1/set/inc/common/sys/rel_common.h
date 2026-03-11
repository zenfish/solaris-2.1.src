/*      @(#)rel_common.h 1.19 92/07/21 SMI      */

#ifndef _REL_COMMON_H
#define _REL_COMMON_H

#ifndef lint


const char *__copyright = "\
Copyright (C) 1992 Sun Microsystems, Inc.  Printed in the United\n\
States of America.  Sun Microsystems, Inc., 2550 Garcia Avenue,\n\
Mountain View, California, 94043-1100 U.S.A.\n\
\n\
All rights reserved.  This product or document is protected by\n\
copyright and distributed under licenses restricting its use,\n\
copying, distribution and decompilation.  No part of this product\n\
or document may be reproduced in any form by any means without\n\
prior written authorization of Sun and its licensors, if any.\n\
\n\
This product or the products depicted herein may be protected by\n\
one or more U.S. or international patents or pending patents.\n\
\n\
Portions of this product may be derived from the UNIX(R) and\n\
Berkeley 4.3 BSD systems, licensed from UNIX System Laboratories,\n\
Inc. and the University of California, respectively.  Third\n\
party font software in this product is protected by copyright and\n\
licensed from Sun's Font Suppliers.\n\
\n\
RESTRICTED RIGHTS LEGEND:  Use, duplication, or disclosure by the\n\
government is subject to restrictions as set forth in subparagraph\n\
(c)(1)(ii) of the Rights in Technical Data and Computer Software\n\
clause at DFARS 252.227-7013 and FAR 52.227-19.\n\
\n\
Sun, Sun Microsystems, and the Sun Logo are trademarks or\n\
registered trademarks of Sun Microsystems, Inc.  UNIX and OPEN\n\
LOOK are registered trademarks of UNIX System Laborartories, Inc.\n\
All other product names mentioned herein are the trademarks of\n\
their respective owners.\n\
\n\
All SPARC trademarks, including the SCD Compliant Logo, are\n\
trademarks or registered trademarks of SPARC International, Inc.\n\
SPARCstation, SPARCserver, SPARCworks, and SPARCompiler are\n\
licensed exclusively to Sun Microsystems, Inc.  Products bearing\n\
SPARC trademarks are based upon an architecture developed by Sun\n\
Microsystems, Inc.\n\
\n\
The OPEN LOOK(R) and Sun(TM) Graphical User Interfaces were\n\
developed by Sun Microsystems, Inc. for its users and licensees.\n\
Sun acknowledges the pioneering efforts of Xerox in researching\n\
and developing the concept of visual or graphical user interfaces\n\
for the computer industry.  Sun holds a non-exclusive license\n\
from Xerox to the Xerox Graphical User Interface, which license\n\
also covers Sun's licensees who implement OPEN LOOK GUI's and\n\
otherwise comply with Sun's written license agreements.\n\
\n\
The X Window System is a product of the Massachusetts Institute\n\
of Technology.\n\
";

#include "rel_date.h"

#ifndef	_INLINE_FILE
#define str(s) #s
#else	/* _INLINE_FILE */
#define str(s) s
#endif	/* _INLINE_FILE */

#define xstr(s) str(s)
#ifdef _PRODUCT_VERSION
#define SCVERSION(release) xstr(release  DATE_STRING _PRODUCT_VERSION)
#else
#define SCVERSION(release) xstr(release  DATE_STRING)
#endif

#define RELEASE_STRING SCVERSION(@(#)RELEASE VERSION SC2.0.1)

/* Use ident strings for svr4 and static character strings for 4.x */
#ifndef	_INLINE_FILE

#if defined(ELF) || defined(ELFOBJ) || defined(ELF_OBJ)
#ident RELEASE_STRING
#else
static  char *rel_version = RELEASE_STRING;
#endif

#else	/* _INLINE_FILE */
!RELEASE_STRING
#endif	/* _INLINE_FILE */



#endif  /* lint */

#endif /* REL_COMMON_H */
