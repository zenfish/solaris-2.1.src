/*
 *
 * status.h - status codes for the link package
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _LS_STATUS_H
#define _LS_STATUS_H

#include "api/c/ls_c.h"

/* 
 * These error codes are in addition to those defined in the API.
 */

enum _Ls_lm_status {
	_LS_OK = LS_OK,
	_LS_ERR = LS_STATUS_LAST+1,	// unknown error
	_LS_WRN_STOPPED,
	_LS_ERR_INTERNAL,
	_LS_ERR_LINK_LOCKED,
	_LS_ERR_NOT_LOCKED,
	_LS_ERR_NOT_FOUND,
	_LS_ERR_NO_LINK,
	_LS_ERR_NOT_WRITABLE,
	_LS_ERR_LINK_EXISTS,
	_LS_ERR_NO_ENDS,
	_LS_ERR_NO_TYPE,
	_LS_ERR_MSG,
	_LS_ERR_LOST_LINK,
	_LS_ERR_BAD_OID,
	_LS_ERR_DB,
	_LS_ERR_SPEC,
	_LS_ERR_NOT_MASTER,
	_LS_ERR_XDR
};

#endif /* _LS_STATUS_H */
