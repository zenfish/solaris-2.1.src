#ifndef lint
static char rcsid[] = "@(#)globs.c 1.5 92/05/27";
#endif

#include <stdio.h>
#include "install.h"

char *progname;
char *export_dir;

struct default_val defaults[] = {
    "root",		"dev/MAKEDEV",			REQUIRED,	ROOT,
    "usr",		"etc/getty",			REQUIRED,	USR,
    "kvm",		"pstat",			REQUIRED,	KVM,
    "install",		"etc/install/add_client",	REQUIRED,	USR,
    "networking",	"etc/ping",			DESIRABLE,	USR,
    "system_v",		"5bin/df",			DESIRABLE,	USR,
    "sys",		"sys/conf.common/RELEASE",	DESIRABLE,	KVM,
    "sunview_users",	"bin/sunview1/cmdtool",		COMMON,		USR,
    "sunview_demo",	"src/sun/sunview1/Makefile",	OPTIONAL,	USR,
    "text",		"bin/nroff",			OPTIONAL,	USR,
    "demo",		"demo/CDROM/player.c",		OPTIONAL,	USR,
    "openwindows_users","openwin/bin/openwin",		COMMON,		USR,
    "openwindows_demo",	"openwin/demo/NeWSico",		COMMON,		USR,
    "openwindows_fonts","openwin/lib/fonts/10x20.fb",	COMMON,		USR,
    "user_diag",	"diag/fpurel",			OPTIONAL,	USR,
    "manual",		"man/man1/ls.1v",		OPTIONAL,	SHARE,
    "tli",		"lib/libnsl.a",			DESIRABLE,	USR,
    "rfs",		"etc/mount_rfs",		DESIRABLE,	USR,
    "debugging",	"lib/libc_p.a",			DESIRABLE,	USR,
    "sunview_programmers","lib/libsuntool.a",		OPTIONAL,	USR,
    "shlib_custom",	"lib/shlib.etc/Makefile",	OPTIONAL,	USR,
    "graphics",		"bin/tek",			OPTIONAL,	USR,
    "uucp",		"bin/uucp",			OPTIONAL,	USR,
    "games",		"games/hack",			OPTIONAL,	USR,
    "versatec",		"bin/vplot",			OPTIONAL,	USR,
    "security",		"etc/audit",			OPTIONAL,	USR,
    "openwindows_programmers", "openwin/lib/libX11.a",	OPTIONAL,	USR,
    NULL,		NULL,				0,		NULL	
};
