/*
 *
 * tt_base64.h
 *
 * Simple routines for encoding and decoding unsigned longs as base-64 numbers
 * Note that encode returns a pointer to internal static storage.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _TT_BASE64_H
#define _TT_BASE64_H

unsigned long _tt_base64_decode(const char *s);
const char *_tt_base64_encode(unsigned long n);

#endif /* _TT_BASE64_H */

