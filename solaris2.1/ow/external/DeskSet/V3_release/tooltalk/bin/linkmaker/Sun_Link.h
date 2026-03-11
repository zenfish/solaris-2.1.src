/*
 *
 * Sun_Link.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _SUN_LINK_H
#define _SUN_LINK_H

void SL_observe_msg(Tt_message msg, int opnum);
Ls_status SL_handle_object_msg(Tt_message msg, int opnum);
Ls_status SL_create_link(Tt_message msg);
Ls_status SL_follow_link(Tt_message msg);
Ls_status SL_delete_link(Tt_message msg);
Ls_status SL_check_link(Tt_message msg);
Ls_status SL_update_link(Tt_message msg);
void SL_link_changed(char *node, char * link, char *change);

#endif /* _SUN_LINK_H */
