/*
 *
 * ui_status.h - status codes for the UI server package
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _UI_STATUS_H
#define _UI_STATUS_H

#include "api/c/ls_c.h"

/*
 * These error codes are in addition to those defined in the API.
 * These are only for one module in the ui server reporting an
 * API-unrelated error condition to another internal module.  If you
 * ever have the urge to pass back one of these in a reply to a
 * request, that means that that error code needs to be defined in
 * Ls_status, and not here.
 */
 
 
enum Ui_status {
	UI_OK,
	UI_ERR_INTERNAL = LS_STATUS_LAST+1,
	UI_ERR_NO_NODEID,
	UI_ERR_NO_HOME_DIR,
	UI_STATUS_LAST
	};

#endif /* _UI_STATUS_H */
