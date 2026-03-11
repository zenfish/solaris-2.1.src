#!/bin/sh

USAGE="[file ...]"


#
# Common utilities
#
Error()		{ echo "$prog: error: $*"; }
Warning()	{ echo "$prog: warning: $*"; }
Status()	{ echo "===== $prog: $*"; }
Usage()		{ echo "usage: $prog: $USAGE"; }
CheckBookInfo()	{ [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()	{ Error "environment variable BOOKINFO not set"; exit 1; }


#
# PostScript title, clip box comments
#
TITLE="%%Title:"
CLIP="%%DisplayBox:"

#
# Clipping coordinates.
#
# XXX these are particular to Docudisc 1.0
# XXX and should not be hardwired like this
#
CLIPCOORDS="45 27 576 600"


prog=`basename $0`
[ $# -ge 1 ]  ||  { Usage ; exit 1; }


CheckPSFile()
{
	FILE=$1

	test -f $FILE					||
	{
		Error "PostScript file not found: $FILE"
		return 1;
	}

	test -s $FILE					||
	{
		Error "zero length PostScript file: $FILE"
		return 1;
	}

	[ "`stat -f '%s' $FILE`" -ge 8192 ]		||
	{
		Warning "PostScript file size < 8 Kb: $FILE"
		return 1;
	}

	head -1 $FILE | grep  '^%!PS-Adobe-2.1' > /dev/null	||
	{
		Error "not a valid PostScript file: $FILE"
		return 1;
	}

	tail -5 $FILE | grep '^%%EOF' > /dev/null		||
	{
		Error "corrupt PostScript file: $FILE"
		return 1;
	}

	#
	# Make sure the number of %%Page: comments correspond with the
	# figure in the %%Pages: comment
	#
	# But first check that there is only one %%Pages: comment;
	# and just in case, take the first one.
	#
	pagescom=`egrep -c '^%%Pages:[       ]*[0-9].*$' $FILE`

	[ $pagescom -eq 0 ] &&
	{
		Error "no %%Pages: comment in $FILE"
		return 1;
	}

	[ $pagescom -gt 1 ] &&
	{
		Warning "extra %%Pages: comments in $FILE - $pagescom comments"
	}

	expected=`egrep '^%%Pages:[       ]*[0-9].*$' $FILE | \
		head -1 | awk '{ print $2 }'`
	actual=`egrep -c '^%%Page:[     ]*[0-9].*$' $FILE`

	test "X$actual" != "X"				||
	{
		Error "no %Page: comments in $FILE"
		return 1;
	}

	test $expected -eq $actual			||
	{
		Error "%%Pages inconsistency in $FILE ..." \
			"expected \"$expected\" got \"$actual\""
		return 1;
	}

	#
	# Check clipping coordinates
	#
	head -20 $FILE | grep $CLIP > /dev/null			||
	{
		Warning "missing $CLIP: $FILE"
		return 1;
	}

#	clip="`head -20 $FILE | grep $CLIP`"
#	[ "$clip" = "" ] &&
#	{
#		Warning "missing $CLIP: $FILE"
#		return 1;
#	}
#	echo "$clip" | grep "$CLIPCOORDS"		||
#	{
#		Warning "bad $CLIP: $FILE (expected $CLIPCOORDS, got $clip)"
#		return 1;
#	}

	#
	# Check Title comment
	#
	head -20 $FILE | grep "$TITLE" > /dev/null		||
	{
		Warning "missing $TITLE: $FILE"
		return 1;
	}

	return 0
}


for file in $*
do
	CheckPSFile $file
done

exit 0
