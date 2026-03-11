/*
 *
 * tt_log.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#if !defined(_LOG_H)
#define _LOG_H

void _tt_log_error(int errno, int line, char *file, char *msg);

#define LOG_ERR(err, msg) \
_tt_log_error((int)err, __LINE__, __FILE__, (char *)msg)

#endif /* _LOG_H */
