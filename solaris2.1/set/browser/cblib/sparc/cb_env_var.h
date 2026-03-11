/* LINTLIBRARY */

#ifndef sw_release_h_INCLUDED
#include <sparcworks/release.h>
#endif
#ident SW_SRC_IDENT(cb_env_var.h 1.5 92/03/02)

/*
 *	Copyright (c) 1989-1992 Sun Microsystems, Inc.  All Rights Reserved.
 *	Sun considers its source code as an unpublished, proprietary
 *	trade secret, and it is available only under strict license
 *	provisions.  This copyright notice is placed here only to protect
 *	Sun in the event the source is deemed a published work.  Dissassembly,
 *	decompilation, or other means of reducing the object code to human
 *	readable form is prohibited by the license agreement under which
 *	this code is provided to the user or company in possession of this
 *	copy.
 *	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *	Government is subject to restrictions as set forth in subparagraph
 *	(c)(1)(ii) of the Rights in Technical Data and Computer Software
 *	clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *	NASA FAR Supplement.
 */


#ifndef cb_env_var_h_INCLUDED
#define cb_env_var_h_INCLUDED

/*
 * This file contains all the macro definition for the environment
 * variable. For each pair of the macro, first one is for backward
 * compatibility and not recommand to use. The second on is the 
 * naming convention agreed by SPARCworks team. 
 */

/*
 * The name of the env var passed from the compiler driver to the frontend
 */
#define SB_OBJECT_FILE_NAME           "SB_OBJECT_FILE_NAME"
#define SUNPRO_SB_OBJECT_FILE_NAME    "SUNPRO_SB_OBJECT_FILE_NAME"

/*
 * Name of the .ex file 
 */
#define	CB_EX_FILENAME_ENV_VAR	      "SUN_SOURCE_BROWSER_EX_FILE"
#define SUNPRO_SB_EX_FILE_NAME        "SUNPRO_SB_EX_FILE_NAME"

/*
 *  Don't delete the .cb file associated with "file"
 */
#define SB_NO_DELETE                  "SB_NO_DELETE"
#define SUNPRO_SB_NO_DELETE           "SUNPRO_SB_NO_DELETE"


/*
 * Maximum compile time 
 */
#define	CB_MAX_COMPILE_TIME_ENV_VAR	"SB_MAX_COMPILE_TIME"
#define SUNPRO_SB_MAX_COMPILE_TIME      "SUNPRO_SB_MAX_COMPILE_TIME"

/*
 * File table size
 */
#define SB_FILE_TABLE_SIZE              "SB_FILE_TABLE_SIZE"
#define SUNPRO_SB_FILE_TABLE_SIZE       "SUNPRO_SB_FILE_TABLE_SIZE"

/*
 * Init file name 
 */
#define	CB_INIT_ENV_VAR			"SUN_SOURCE_BROWSER_INIT_FILE"
#define SUNPRO_SB_INIT_FILE_NAME        "SUNPRO_SB_INIT_FILE_NAME"

/*
 * Sbquery drop core
 */
#define SBQUERY_DROP_CORE               "SBQUERY_DROP_CORE"
#define SUNPRO_SBQUERY_DROP_CORE        "SUNPRO_SBQUERY_DROP_CORE"

/*
 * Show message
 */
#define SB_SAVE_ERROR_MESSAGES           "SAVE_ERROR_MESSAGES"
#define SUNPRO_SB_SAVE_ERROR_MESSAGES    "SUNPRO_SB_SAVE_ERROR_MESSAGES"

/*
 * Hash value debug
 */
#define SB_HASH_VALUE_DEBUG             "SUN_SOURCE_BROWSER_HASH_VALUE_DEBUG"
#define SUNPRO_SB_HASH_VALUE_DEBUG      "SUNPRO_SB_HASH_VALUE_DEBUG"

/*
 * File enter to qr_table
 */
#define SB_MAX_FILES                    "SB_MAX_FILES"
#define SUNPRO_SB_MAX_FILES             "SUNPRO_SB_MAX_FILES"

/*
 * Attempts max
 */
#define ATTEMPTS_MAX_ENV_VAR            "ATTEMPTS_MAX_ENV_VAR"
#define SUNPRO_SB_ATTEMPTS_MAX          "SUNPRO_SB_ATTEMPTS_MAX"

/*
 * Signal send to current process
 */
#define SB_SIMULATE_SIGNAL              "SB_SIMULATE_SIGNAL"
#define SUNPRO_SB_SIMULATE_SIGNAL       "SUNPRO_SB_SIMULATE_SIGNAL"
#endif
