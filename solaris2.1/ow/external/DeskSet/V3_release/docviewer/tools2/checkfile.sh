#!/bin/sh

#
# Check file permissions, ownership, type, size, etc.
#


Usage()
{
	cat << _EOF_
Usage: $prog	-o owner		(e.g. root)
			-g group		(e.g. bin)
			-p permissions		(e.g. 755)
			-t [filetype]		file type: one of [bcdfFls]*
			-z			is non-zero size
			-s			is stripped (binaries only)
			[file...]

	[* b=block, c=char, d=dir, f=reg. file, F=fifo, l=symlink, s=socket ]
_EOF_
}


#
# Common utilities
#
Error()		{ echo "$prog: error: $*"; }
Warning()	{ echo "$prog: warning: $*"; }
Status()	{ echo "===== $prog: $*"; }
CheckBookInfo()	{ [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()	{ Error "environment variable BOOKINFO not set"; exit 1; }


prog=`basename $0`


#
# Per-file attributes.
# These are set in 'CheckFileExists'
# and used in lots of other places.
#
PERM=
OWNER=
GROUP=
SIZE=
TYPE=


#
# See if file exists.
# Get attributes (permission, owner, etc.)
#
# Usage:	GetFileAttrs [filename]
# Returns:	0 if file exists, else 1
#
GetFileAttrs()
{
	[ -r $1 ] || return 1

	stuff="`stat -f '%p %U %G %s %F' $1`"
	[ $? -ne 0 ] && return 1

	PERM=` echo "$stuff" | awk '{ print $1 }'`
	OWNER=`echo "$stuff" | awk '{ print $2 }'`
	GROUP=`echo "$stuff" | awk '{ print $3 }'`
	SIZE=` echo "$stuff" | awk '{ print $4 }'`
	TYPE=` echo "$stuff" | awk '{ print $5 }'`

	#
	# Hack, hack.
	# Permissions come out as 5 or 6 digit octal numbers.
	# Strip off all but the last three digits.
	#
	if [ $PERM -ge 100000 ]
	then
		PERM=`echo $PERM | sed -e 's/^...//g'`
	else
		PERM=`echo $PERM | sed -e 's/^..//g'`
	fi

	#
	# More hacking.
	# File types come out as S_IFREG, etc.
	# Convert to our file type designators (bcdfFls).
	#
	case $TYPE in
	S_IFREG)	TYPE=f;;
	S_IFDIR)	TYPE=d;;
	S_IFCHR)	TYPE=c;;
	S_IFBLK)	TYPE=b;;
	S_IFLNK)	TYPE=l;;
	S_IFSOCK)	TYPE=s;;
	S_IFIFO)	TYPE=F;;
	*)		TYPE=X;;
	esac

	return 0
}


#
# Check file ownership
#
# Usage:	CheckOwner [owner] [filename]
# Returns:	0 if owners match, else 1
#
CheckOwner()
{
	[ $OWNER = $1 ] && return 0
	return 1
}


#
# Check file group
#
# Usage:	CheckGroup [group] [filename]
# Returns:	0 if groups match, else 1
#
CheckGroup()
{
	[ $GROUP = $1 ] && return 0
	return 1
}


#
# Check file permissions
#
# Usage:	CheckPerm [perm] [filename]
# Returns:	0 if permissions match, else 1
#
CheckPerm()
{
	[ $PERM = $1 ] && return 0
	return 1
}


#
# Check file type.
#
# Usage:	CheckFileType [dfls] [filename]
# Returns:	0 if file is the correct type, else 1
#
CheckFileType()
{
	[ $TYPE = $1 ] && return 0
	return 1
}


#
# Check if file is non-zero length
#
# Usage:	CheckIsNonZero [filename]
# Returns:	0 if file is non-zero length, else 1
#
CheckIsNonZero()
{
	[ $SIZE -gt 0 ] && return 0
	return 1
}


#
# Check if binary file has been stripped
#
# Usage:	CheckIsStripped [filename]
# Returns:	0 if file has been stripped or is not a binary, else 1
#
CheckIsStripped()
{
	file $1 |& grep -s "not stripped"  &&  return 1
	return 0
}



#
# Process command line args.
#
while getopts g:o:p:st:z c
do
	case $c in
	o)	owner=$OPTARG;;
	g)	group=$OPTARG;;
	p)	perm=$OPTARG;;
	t)	type=$OPTARG;;
	z)	isnonzero=true;;
	s)	isstripped=true;;
	\?)	Usage
		exit 1;;
	esac
done
shift `expr $OPTIND - 1`
[ $# -ge 1 ] || { Usage; exit 1; }
file=$1


Checkfile()
{
	file=$1

	GetFileAttrs $file			||
	{ Error "file does not exist: $file"; return 1; }

	if [ ${owner:-notset} != notset ]
	then
		CheckOwner $owner $file			||
		{ Error "owner should be $owner: $file"; }
	fi

	if [ "${group:-notset}" != "notset" ]
	then
		CheckGroup $group $file			||
		{ Error "group should be $group: $file"; }
	fi

	if [ "${perm:-notset}" != "notset" ]
	then
		CheckPerm $perm $file			||
		{ Error "permissions should be $perm: $file"; }
	fi

	if [ "${type:-notset}" != "notset" ]
	then
		CheckFileType $type $file		||
		{ Error "file is the wrong type: $file"; }
	fi

	if [ "${isnonzero:-notset}" != "notset" ]
	then
		CheckIsNonZero $file			||
		{ Error "file is empty: $file"; }
	fi

	if [ "${isstripped:-notset}" != "notset" ]
	then
		CheckIsStripped $file			||
		{ Error "file is not stripped: $file"; }
	fi

	return 0;
}

if [ $# -eq 1 ]
then
	Checkfile $file || exit 1
else
	for file in $*
	do
		Checkfile $file
	done
fi


exit 0
