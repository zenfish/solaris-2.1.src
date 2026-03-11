/*
 *
 * tt_enumname.h
 *
 * Declarations for _tt_enumname() functions for each enumeration type
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#if !defined(_TT_ENUMNAME_H)
#define _TT_ENUMNAME_H
#include "api/c/tt_c.h"

const char * _tt_enumname(Tt_status x);
const char * _tt_enumname(Tt_filter_action x);
const char * _tt_enumname(Tt_mode x);
const char * _tt_enumname(Tt_scope x);
const char * _tt_enumname(Tt_class x);
const char * _tt_enumname(Tt_category x);
const char * _tt_enumname(Tt_address x);
const char * _tt_enumname(Tt_disposition x);
const char * _tt_enumname(Tt_state x);

#endif
