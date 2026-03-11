/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)infofile.h 1.5 91/12/23 SMI"

#ifndef		_infofile_h
#define		_infofile_h

/*
 * This header file defines all of the keywords associated with the files
 * in the softinfo and archinfo directories.
 *
 * Each file in these directories consists of lines of the form
 * 
 *	KEYWORD=value
 *
 * The complete list of valid entries is:
 *
 *	OS=<product_id>
 *	VERSION=<product_version>
 *	INST_ARCH=<inst_set_arch>
 *	IMP_ARCH=<imp_arch>
 *	ROOT=<root_spec>
 *	USR_PATH=<inst_set_arch>.<imp_arch>:<path>
 *	KVM_PATH=<inst_set_arch>.<imp_arch>:<path>
 *	SHARE_PATH=<inst_set_arch>.<imp_arch>:<path>
 *	SPOOLED_ROOT=<inst_set_arch>.<imp_arch>:<path>
 *	...
 *
 * The ROOT= line can be repeated. It also comes in two flavors, one in
 * the archinfo files, the other in the softinfo files. In an archinfo file,
 * the form is:
 *
 *	ROOT=<pkg_id>,<size>,(<arch>)<version>
 *
 * In a softinfo file, the form is:
 *
 *	ROOT=<inst_set_arch>.<imp_arch>:<pkg_id>,<size>,<version>
 *
 * Each keyword is placed in a define string whose name follows the form
 * "INFO_*_STR". Each define also has a unique translation value associated
 * with it of the form "INFO_*_ID". For example, the ROOT keyword string
 * is defined in INFO_ROOT_STR, and its unique identifier value is in
 * INFO_ROOT_ID
 *
 * The *_ID values are intended to be used to create lookup tables for passing
 * to field_lookup(). See field_parse.h.
 */
#define	ARCHINFO_DATABASE	"archinfo"
#define	SOFTINFO_DATABASE	"softinfo"

#define	INFO_DELIMITER		'='
#define	INFO_NFIELDS		2	/* x=y means 2 fields to parse */
#define	INFO_FLD_KEYWORD	0	/* Left side is keyword */
#define	INFO_FLD_VALUE		1	/* Right side is value */
#define	INFO_KEYWORD_MAXLEN	80	/* Keywords are shorter than this */

#define	INFO_OS_STR		"OS"
#define	INFO_OS_ID		0

#define	INFO_VERSION_STR	"VERSION"
#define	INFO_VERSION_ID		1

#define	INFO_INST_ARCH_STR	"INST_ARCH"
#define	INFO_INST_ARCH_ID	2

#define	INFO_IMP_ARCH_STR	"IMP_ARCH"
#define	INFO_IMP_ARCH_ID	3

#define	INFO_ROOT_STR		"ROOT"
#define	INFO_ROOT_ID		4

#define	INFO_USR_PATH_STR	"USR_PATH"
#define	INFO_USR_PATH_ID	5

#define	INFO_KVM_PATH_STR	"KVM_PATH"
#define	INFO_KVM_PATH_ID	6

#define	INFO_SHARE_PATH_STR	"SHARE_PATH"
#define	INFO_SHARE_PATH_ID	7

#define	INFO_SPOOLED_ROOT_STR	"SPOOLED_ROOT"
#define	INFO_SPOOLED_ROOT_ID	8

#define	INFO_MAX_ID		8	/* Largest INFO_*_ID value */

#if	0
/*
 * The ROOT= line has a complicated structure. It can be in one of two forms:
 *
 *	ROOT=<pkg>,<size>,(<arch>)<version>
 *
 * or the <arch> field can be omitted:
 *
 *	ROOT=<pkg>,<size>,<version>
 *
 * The following two strings can be used as pattern matching arguments to
 * the "wildcard" routine to decide which is which. Note that the second is
 * a superset of the first, so the correct way to use these is to try the
 * first one, and if it fails, then try the second, which should succeed if
 * it is a well-formed ROOT specification. Apparently, the contents of the
 * version field is largely unconstrained. The only limit placed on it is that
 * it will not begin with a left parenthesis.
 */
#define	INFO_ROOT_ARCH_PAT	"?*,?*,(?*)?*"
#define	INFO_ROOT_NOARCH_PAT	"?*,?*,?*"

#define	INFO_ROOT_DELIMITER	','
#endif

/*
 * Finally, an sprintf macro that can be used to format a line for inclusion
 * in a softinfo file. Normal usage is:
 *
 *	char		buf[PATH_MAX];
 *	INFO_ENTRY(buf, INFO_KVM_PATH_STR, "/export/kvm");
 *
 * which will result in buf containing:
 *
 *	KVM_PATH=/export/kvm
 *
 * followed by a newline.
 */
#define	INFO_ENTRY(buf, key, value) \
	sprintf(buf, "%s%c%s\n", key, INFO_DELIMITER, value)

/*
 * Both the instuction set architecture and the implementation set architecture
 * can be wildcarded by using the string "all" in the field. Compare against
 * these two define constants.
 */
#define		INST_SET_ARCH_ANY	"all"
#define		IMP_ARCH_ANY		"all"


/*
 * Several defines unique to the softinfo files. Most complex lines start
 * with an architecture spec followed by a colon. After the colon is either
 * a path name or a series of comma-separated fields.
 */
#define	SOFTINFO_DIRECTORY		"/var/sadm/softinfo"
#define	SOFTINFO_ENTRY_MATCH		"?*.?*:*"
#define	SOFTINFO_ENTRY_DELIMITER	':'
#define	SOFTINFO_ARCH_DELIMITER		'.'
#define	SOFTINFO_ROOT_MATCH		"?*.?*:?*,?*,?*"
#define	SOFTINFO_ROOT_DELIMITER		','

/*
 * A macro to generate the name of a softinfo file, given the 5 items that
 * specify a product: Product, version, instruction set, implementation, and
 * PSR level. Typical usage:
 *
 *	SOFTINFO_PATH(output, inst_arch, imp_arch, os_prod, os_version, psr)
 *	char		output[PATH_MAX];
 *
 * Note that the softinfo path name only uses the os and version info.
 */
#define	SOFTINFO_PATH(out, inst, imp, os, ver, psr) \
	(void)sprintf(out, "%s/%s_%s", SOFTINFO_DIRECTORY, os, ver)

#endif		/* ! _infofile_h */
