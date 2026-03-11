/*
 *
 * linkmaker.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _LINKMAKER_H
#define _LINKMAKER_H

const int lm_start = 0;
const int lm_end = lm_start+100;
const int obj_changed = 1;
const int obj_deleted = 2;

const int SL_start = 100;
const int SL_end = SL_start+100;
const int SL_end_deleted = 100;
const int SL_end_changed = 101;
const int SL_create = 120;
const int SL_update = 121;
const int SL_follow = 122;
const int SL_delete = 123;
const int SL_check = 124;

const int SIL_start = 200;
const int SIL_end = SIL_start+100;
const int SIL_end_deleted = 200;
const int SIL_end_changed = 201;
const int SIL_create = 220;
const int SIL_delete = 221;

int lm_set_prop(char *link, char *propname, char *value);

#endif /* _LINKMAKER_H */
