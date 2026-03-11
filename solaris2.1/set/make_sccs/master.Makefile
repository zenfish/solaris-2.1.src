#
# master.Makefile SMI
#
.KEEP_STATE:
AUX = .make.state .nse_depinfo
XSTR = strings

# For SunOS 4.0 systems, define the cpp symbol SUN_OS_4.
CPPFLAGS-3.4 = -DSUN_OS_3 -DSUN_OS_3_4
CPPFLAGS-3.5 = -DSUN_OS_3 -DSUN_OS_3_5
CPPFLAGS-Sys4-3.2 = -DSUN_OS_SYS4_3.2 
CPPFLAGS-4.0 = -DSUN_OS_4
CPPFLAGS-4.0.2 = -DSUN_OS_4
CPPFLAGS-4.0.3 = -DSUN_OS_4
CPPFLAGS-4.1 = -DSUN_OS_4
CPPFLAGS-4.0RRBETA2 = ${CPPFLAGS-4.0}
CPPFLAGS-5.0 = -DSUN_OS_4 -DSUN_OS_5
CPPFLAGS += -I${NSEPATH}/include ${CPPFLAGS-${TARGET_RELEASE}} -DINTER

LINTFLAGS-3.4 = -buxz
LINTFLAGS-3.5 = -buxz
LINTFLAGS-Sys4-3.2 = -buxz
LINTFLAGS-4.0 = -buxz
LINTFLAGS-4.0.2 = -buxz
LINTFLAGS-4.0.3 = -buxz
LINTFLAGS-4.1 = -buxz
LINTFLAGS-4.0RRBETA2 = ${LINTFLAGS-4.0}
LINTFLAGS-5.0 = -buxz
LINTFLAGS = ${LINTFLAGS-${TARGET_RELEASE}}

#For 4.0 releases,shared library can be turned off by setting the environment
# variable NOSHLIB to `YES'.  Building libraries with xstr is keyed off a
# macro DOXSTR different from the macro DOSHLIB controlling shared libraries,
# but is currently set if and only if DOSHLIB is set.
NOSHLIB- = YES
NOSHLIB-YES = NO
#  This makefile is sent to customers who might be using other releases than
#  the developers.  Don't remove entries on the basis of their not being used by 
#  developers.
SHLIB-3.2 = NO
SHLIB-3.5 = NO
SHLIB-3.4 = NO
SHLIB-Sys4-3.2 = NO
SHLIB-4.0 = ${NOSHLIB-${NOSHLIB}}
SHLIB-4.0.2 = ${NOSHLIB-${NOSHLIB}}
SHLIB-4.0.3 = ${NOSHLIB-${NOSHLIB}}
SHLIB-4.1 = ${NOSHLIB-${NOSHLIB}}
SHLIB-5.0 = ${NOSHLIB-${NOSHLIB}}
DOSHLIB = ${SHLIB-${TARGET_RELEASE}}
DOXSTR = ${DOSHLIB}

OPTS = -O
CFLAGS = ${OPTS${DBX}} ${DBX}
PERSONAL-sbopt = -sb
CFLAGS += $(PERSONAL-$(USER))

CPP_ARCH-sun2 = -DSUN2
CPP_ARCH-sun3 = -DSUN3
CPP_ARCH-sun4 = -DSUN4
CPP_ARCH-sun386 = -DSUN386
CPP_ARCH = ${CPP_ARCH${TARGET_ARCH}}

TARG_RELEASE-3.4 = 3.4
TARG_RELEASE-3.5 = 3.4
TARG_RELEASE-Sys4-3.2 = 3.4
TARG_RELEASE-4.0 = 4.0
TARG_RELEASE-4.0.2 = 4.0
TARG_RELEASE-4.0.3 = 4.0
TARG_RELEASE-4.1 = 4.0
TARG_RELEASE-4.0RRBETA2 = 4.0
TARG_RELEASE-5.0 = 5.0
TARG_RELEASE = ${TARG_RELEASE-${TARGET_RELEASE}}

.SCCS_GET:

#  define copyright.o file which needs to be loaded in the build of all 
#  executables.  There should be a target for the copyright file in the 
#  Makefiles which build executables. The .c and .o postfixes are placed
#  on the file name later.
COPYRIGHT = ${NSEPATH}/copyright
