/*
 *
 * notemgr_status.h - status codes for the NOTEMGR server package
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _NOTEMGR_STATUS_H
#define _NOTEMGR_STATUS_H

#include "ls_c.h"

/*
 * These error codes are in addition to those defined in the API.
 * These are only for one module in the notemgr reporting an
 * API-unrelated error condition to another internal module.
 */
 
enum Nm_status {
	NM_OK,
	NM_ERR_INTERNAL = LS_STATUS_LAST+1,
	NM_WRN_CANCEL,
	NM_ERR_NO_HOME_DIR,
	NM_ERR_NO_MEM,
	NM_ERR_FILE,
	NM_STATUS_LAST
	};

#endif /* _NOTEMGR_STATUS_H */
