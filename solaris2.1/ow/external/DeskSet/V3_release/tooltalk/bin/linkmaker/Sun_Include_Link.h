/*
 *
 * Sun_Include_Link.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _SUN_INCLUDE_LINK_H
#define _SUN_INCLUDE_LINK_H

#define SIL_TYPE_PROPNAME ".Sun_Include_Link_Typename"
#define SIL_GET_DATA_OP "get_contents"
#define SIL_PUT_DATA_OP "put_contents"

struct SIL_create_data {
	_Tt_string *typename;
	Tt_message msg;
};

void SIL_observe_msg(Tt_message msg, int opnum);
Ls_status SIL_handle_object_msg(Tt_message msg, int opnum);

#endif /* _SUN_INCLUDE_LINK_H */
