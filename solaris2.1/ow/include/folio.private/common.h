/*
 * @(#)common.h	23.3 90/07/23
 *
 */

/*
 *************************************************************
 *                                                           *
 *   Copyright (c) 1989, 1987 by Sun Microsystems, Inc.      *
 *                                                           *
 *   This program is protected by Federal Copyright Law.     *
 *   No part of this program may be reproduced, stored in    *
 *   a retrieval system, translated, transcribed, or         *
 *   transmitted, in any form or by any means manual,        *
 *   electric, electronic, electro-magnetic, mechanical,     *
 *   optical, or otherwise, without prior explicit written   *
 *   permission from Sun Microsystems, Inc.                  *
 *                                                           *
 *************************************************************
 */

/*
    This file exists purely for convenience reasons, preserving
    the include order for the common files and unloading clients
    from this responsibility. 
    NOTE: makefiles still have to know about these include files
*/
#include <math.h>
#include <folio/gdefs.h>
#include <folio.private/cmath.h>
#include <folio.private/pair.h>
#include <folio.private/trans.h>
#include <folio.private/bbox.h>
#include <folio.private/line.h>
#include <folio.private/errors.h>
