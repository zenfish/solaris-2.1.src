#! /bin/sh

#	Copyright (c) 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)nm.sh	6.1"
#ident	"@(#)nm:common/nm.sh	1.3"
#shell script to do "nm -ep/nm -g"

PFX=SGS
WHERE=BIN

PROGNAME=$0
OPTS="epg?"
USAGE="Usage: $PROGNAME -$OPTS file.o <file.o>"
STB_GLOBAL=1
STB_WEAK=2
STT_FUNC=2
SHN_UNDEF=0

set -- `getopt $OPTS $*`
if [ $? != 0 ]
then
	echo $USAGE
	exit 1
fi

for opt in $*
do
	case $opt in
	-g)	shift
		;;
	-e)	shift
		;;
	-p)	shift
		;;
	--)	shift
		break
		;;
	\?)	echo $USAGE
		exit 2
		;;
	esac
done

if [ $# -lt 1 ]
then
	echo "$USAGE"
	echo $*
	exit 3
fi

printf()
{
	x="\"$1\""
	shift
	for i
	do
		x="$x,\"$i\""
	done
	awk "BEGIN { printf $x; exit }"
}

for file
do
	echo "$file:"
	${WHERE}/${PFX}dump -t $file | grep "^\[[0-9]" | while read a value b type bind c shndx name
	do
		case ${bind} in 
		${STB_GLOBAL})

			case $shndx in
			${SHN_UNDEF})
				printf "\t U %s\n" $name
				;;
			*)
				case ${type} in
				${STT_FUNC})
					printf "%08x T %s\n" $value $name
					;;
				*)
					printf "%08x D %s\n" $value $name
					#echo "$value D $name"
					;;
				esac
			esac
			;;
		*)
			;;
		esac
	done
done

