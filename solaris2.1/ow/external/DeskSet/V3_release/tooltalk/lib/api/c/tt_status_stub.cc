/*
 *
 * tt_status_stub.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/* 
 * This file just includes the status page for error codes for the stub
 * library.
 */

#include "api/c/tt_c.h"

char _tt_api_status_page[(int)TT_STATUS_LAST];
