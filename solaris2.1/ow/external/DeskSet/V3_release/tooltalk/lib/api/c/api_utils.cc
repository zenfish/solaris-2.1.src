/*
 *
 * api_utils.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include "util/tt_object.h"
#include "util/tt_list.h"
#include "mp/mp.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"
#include "api/c/api_handle.h"
#include "api/c/api_storage.h"

implement_list_of(_Tt_api_handle)
implement_list_of(_Tt_api_userdata)
implement_list_of(_Tt_api_callback)
implement_list_of(_Tt_api_stg_stack_elm)
implement_ptr_to(_Tt_api_stg_stack)
