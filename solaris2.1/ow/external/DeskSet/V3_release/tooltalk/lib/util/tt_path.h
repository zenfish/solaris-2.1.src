/*
 * Tool Talk Utility - tt_path.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Extern declarations for filepath utility functions
 *
 */

#ifndef  _TT_PATH_H
#define  _TT_PATH_H

#include <util/tt_string.h>

extern int _Tt_dirname(const char *, int len = 0);
extern int _Tt_basename(const char *, int len = 0);
extern _Tt_string_list_ptr _tt_dir_entries(_Tt_string path,
					   bool_t follow_symlinks);

#endif /* _TT_PATH_H */
