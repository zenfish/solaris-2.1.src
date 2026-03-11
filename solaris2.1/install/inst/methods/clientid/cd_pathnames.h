/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)cd_pathnames.h 1.7 92/08/21 SMI"

#ifndef		_cd_pathnames_h
#define		_cd_pathnames_h

/*
 * This header file defines several macros for generating architecture-
 * dependent path names of directories on an installation CD partition.
 *
 * Each macro has the same usage:
 *
 *	<macro>(output, mount, inst_arch, imp_arch, os_prod, os_version, psr);
 *	char	output[PATH_MAX];	/ * Output of sprintf * /
 *	char	*mount;			/ * Mount point for CD * /
 *	char	*inst_arch;		/ * Inst set architecture (sparc) * /
 *	char	*imp_arch;		/ * Implementation arch (sun4c) * /
 *	char	*os_prod;		/ * OS product name (Solaris) * /
 *	char	*os_version;		/ * Version string (2.1) * /
 *	char	*psr;			/ * Either NULL or PSR level * /
 *
 * Note that all elements must have been translated to lower case before
 * they are used in the macros.
 *
 * The defined macros are:
 *
 *	CD_ROOTPATH
 *	CD_USRPATH
 *	CD_BOOTPATH
 */

/*
 * The "psr" argument to these macros is goofy. We allow either a string,
 * NULL or "" in the field. If the field is non-null, we tack on "_PSR_<psr>"
 * Not a pretty sight. Note that the compiler complains if you use "NULL"
 * as the psr field, but allows "(char *)NULL".
 */


/*
 * ROOTPATH
 */
#define	CD_ROOTPATH(out, mount, inst, imp, os, ver, psr) \
	(void)sprintf(out, "%s/export/exec/kvm/%s.%s.%s_%s%s%s", \
		mount, inst, imp, os, ver, \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : "_PSR_", \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : psr)

#define OLD_CD_ROOTPATH(out, mount, inst, imp, os, ver, psr) \
	(void)sprintf(out, "%s/export/exec/kvm/%s.%s.%s.%s%s%s", \
		mount, inst, imp, os, ver, \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : "_PSR_", \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : psr)


/*
 * USRPATH uses instruction set architecture but not implementation
 */
#define	CD_USRPATH(out, mount, inst, imp, os, ver, psr) \
	(void)sprintf(out, "%s/export/exec/%s.%s_%s%s%s", \
		mount, inst, os, ver, \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : "_PSR_", \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : psr)

#define OLD_CD_USRPATH(out, mount, inst, imp, os, ver, psr) \
	(void)sprintf(out, "%s/export/exec/%s.%s.%s%s%s", \
		mount, inst, os, ver, \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : "_PSR_", \
		(((psr) == NULL) || (*(psr) == '\0')) ? "" : psr)
 

/*
 * BOOTPATH is the name of the architecture-appropriate boot program.
 */
#define	CD_BOOTPATH(out, mount, inst, imp, os, ver, psr) \
	CD_USRPATH((out), (mount), (inst), (imp), (os), (ver), (psr)), \
	(void)strcat(out, "/lib/fs/nfs/inetboot")

#define	OLD_CD_BOOTPATH(out, mount, inst, imp, os, ver, psr) \
	OLD_CD_USRPATH((out), (mount), (inst), (imp), (os), (ver), (psr)), \
	(void)strcat(out, "/lib/fs/nfs/inetboot")

#endif		/* ! _cd_pathnames_h */
