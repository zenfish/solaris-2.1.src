/*
 *
 * mp_message_utils.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Utilities declarations for _Tt_message
 */
#ifndef MP_MESSAGE_UTILS_H
#define MP_MESSAGE_UTILS_H
#include <util/tt_object.h>
#include <util/tt_list.h>

class _Tt_message;
class _Tt_s_message;

declare_list_of(_Tt_message)
declare_derived_ptr_to(_Tt_s_message,_Tt_message)
#endif				/* MP_MESSAGE_UTILS_H */
