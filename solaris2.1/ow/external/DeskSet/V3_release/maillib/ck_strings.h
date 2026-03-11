/* @(#)ck_strings.h	2.4 - 91/05/06 */

/* ck_strings.h -- define "no-error" string package */

#ifndef ck_strings_h_
#define ck_strings_h_

void *ck_malloc();
char *ck_strdup();
void ck_free();
void *ck_zmalloc();
void *ck_mmap();
void *ck_zfree();
void *ck_unmap();

#endif ck_strings_h_
