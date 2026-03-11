/*  @(#)allodisk.h 1.3 91/07/08 SMI  */

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _allodisk_h
#define _allodisk_h

/* 
 * allodisk.h 
 *
 * stub until we get a real allocate disk space method
 *
 * This stub header file was assembled from the Rev 1.1-June 4 1991 revision
 * of the Spec for SunOS 5.0 DIsk Allocation Methods.  The assumption is
 * that we're going to use a method provided by the "install" group--
 * specifically the same method used inside 'disktool' at system installation
 * time.  
 *
 * Since * we don't have either their actual code or their header file, 
 * we're faking it.  
 */

/*
 * class name
 */

#ifndef ALDK_CLASS
#define ALDK_CLASS		"install"
#endif

/* 
 * method names 
 */

#define ALLOC_DISK_MTHD		"allocate_disk_space"

/*
 * parameter names
 */

#define ALDK_ID_PAR			"id"
#define ALDK_OP_PAR			"op"
#define ALDK_DONE_PAR			"done"
#define ALDK_INIT_INSTALL_PAR		"initial_install"
#define ALDK_DATA_TYPE_PAR		"data_type"
#define ALDK_SRC_PAR			"src"
#define ALDK_DST_PAR			"dst"
#define ALDK_SIZE_PAR			"size"

/*
 * well-known parameter values
 */

#define ALDK_VAL_OP_RESERVE		"reserve"
#define ALDK_VAL_OP_FREE		"free"
#define ALDK_VAL_OP_INITSIZE		"initsize"

#define ALDK_VAL_DONE_FALSE		"false"
#define ALDK_VAL_DONE_TRUE		"true"

#define ALDK_VAL_INIT_INSTALL_FALSE	"false"
#define ALDK_VAL_INIT_INSTALL_TRUE	"true"

#define ALDK_VAL_DATA_TYPE_PACKAGE	"package"
#define ALDK_VAL_DATA_TYPE_FILE		"file"
#define ALDK_VAL_DATA_TYPE_PARTITION	"partition"

#endif /* !_allodisk_h */
