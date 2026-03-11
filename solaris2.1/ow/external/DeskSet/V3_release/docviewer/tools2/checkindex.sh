#! /bin/sh
#
# CHECKSEARCH:
#	Check the search index for a Docudisc book or collection. 
#
#	Specifically checks:
#		Index files	- basic attributes
#				- file permissions
#				- no extra files
#
#		IDs in index	- checks that IDs in the index are valid
#				in the book database.
#
#		Documents	- lists the IDs in the book database and
#				warns of those objects which do not appear
#				in index.
#
#		Zones		- Zone 67 (scoping keywords)
#				- Zone 97 (author)
#
#		Terms 		- does some simple-minded checking for bad
#				terms.
#
# Input:	$1	name of book or collection
# Environment: BOOKINFO must point to the bookinfo file to use
# Flags:	-v		verbose mode
# 		-q		quiet mode; only errors and warnings
# Output:
#
# Notes:  uses getopt, basename and dirname so requires sysV optional sw 
#

USAGE="[-qv] <book>"

#
# Common utilities
#
Error()		{ echo "$prog: error: $*"; }
Warning()	{ echo "$prog: warning: $*"; }
Status()	{ echo "===== $prog: $*"; }
Usage()		{ echo "usage: $prog: $USAGE"; }
CheckBookInfo()	{ [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()	{ Error "environment variable BOOKINFO not set"; exit 1; }

prog=`basename $0`
CheckBookInfo

TEMP_DIR=/usr/tmp

# List of files to check: checksearch will check for files named
#	<COLLECTION>.<suffix> where suffix is one of the words in SUFFIX
#	and for <file> where file is a word in S_FILES
#
SUFFIXES="cat cfg cix dct ref"		# suffixes for index files
S_FILES="fultext.ftc Keys"		# other index files
			# should "fultext.msg" be included to allow debugging?

# List of file titles to skip when checking that all documents 
# 	are in the index.
#
INDEX_SKIP="Cover|Contents|Credits|Figures|References|Tables|Index"

# List of valid authors
#
AUTHORS="DOCUDISC"

# Valid title format
#
#TITLE_FORMAT='".*".*""'
TITLE_FORMAT='".*(.*)"'

# Temporary files
#
INDEXLIST=$TEMP_DIR/index.dump.$$
IDLIST=$TEMP_DIR/id.dump.$$


# Get the flags
#
while getopts qv ARG; do
	case $ARG in
		q)	#quiet mode
			QUIET=TRUE
			;;
		v)	#verbose mode
			VERBOSE=TRUE
			;;
		\?)     # unexpected option
			Usage; exit 1
			;;
	esac
done

# Shift all options off the end
shift `expr $OPTIND - 1 `

[ "$1" ] ||
{
	Usage
	exit 1
}

BOOK=$1

# make sure we can find our tools: ftcout and bookinfo
#
[ -x "`which ftcout`" -a  -x "`which bookinfo`" -a  -x "`which docinfo`" ] ||
	Warning "may not find ftcout, bookinfo, docinfo"

# get started
#
[ "$QUIET" ] ||
{
	Status Checking search index for: $BOOK
	Status BOOKINFO set to: $BOOKINFO
}

# Get search path for the book
#
SEARCHPATH=`bookinfo -fsearchpath $BOOK` ||
{
        Error "can't find book info for $BOOK" 
	exit 1
}

[ ${SEARCHPATH:-""} = "" ]  &&
{
        Error "no search index specified for $BOOK" 
	exit 1
}

COLLECTION=`basename $SEARCHPATH`
SEARCHPATH=`dirname $SEARCHPATH`

[ "$QUIET" ] ||
{
	Status Collection name is: $COLLECTION
	Status Path to search index is: $SEARCHPATH
}


# Index Files: check their attributes, permissions and look for extras
#
[ "$QUIET" ] ||
	Status checking search index files

# First, check for $COLLECTION.<suffix> files
#
set -- $SUFFIXES
while [ $1 ] ; do
        checkfile $SEARCHPATH/$COLLECTION.$1 ||
       	    Error "search index file missing/unreadable/zero: $COLLECTION.$1" 
		# NOTE: permission checking skipped
        shift 1
done

# Then, check for <file> files
#
set -- $S_FILES
while [ $1 ] ; do
        checkfile $SEARCHPATH/$1 ||
       	    Error "search index file missing/unreadable/zero: $1" 
		# NOTE: permission checking skipped
        shift 1
done

# Look for extra files - build list of good files from SUFFIXES and S_FILES
#  and look for files that don't match.
#
GOOD=`echo " $SUFFIXES"| tr ' ' \| | sed "s/\|/\|$COLLECTION./g"`
GOOD=$GOOD"|"`echo $S_FILES | sed "s/ /\|/g"`

for EXTRA in `ls $SEARCHPATH | egrep -v $GOOD ` ; do
	Error "extra file in search directory: $EXTRA" 
done


# IDs in index	- checks that IDs in the index are valid bookdb IDs
#
[ "$QUIET" ] ||
	Status checking document IDs in index 

#
# Create a list of all documents in index
#
ftcout $SEARCHPATH/$COLLECTION                  |
        grep "^f 65"                            |
        sed -e 's/.*</</g' -e 's/";$//g'        |
	sort | uniq > $INDEXLIST

#
# Create a list of all ids in collection
#
listbooks $COLLECTION				|
	xargs -n1 bookdump			|
	sort | uniq > $IDLIST


#
# Diff the index list and id list
# to find invalid document ids in the index.
#
diff $INDEXLIST $IDLIST				|
	grep '^< '				|
	sed -e 's/^< //g'			|
	while read docid ; do
		Error invalid id in index: $docid
	done
		


#
# Diff the index list and id list
# to find documents in the collection that were not indexed.
# If a document does not have a 'view' method, or if its title
# is one of those in $INDEX_SKIP, ignore it.
#
diff $INDEXLIST $IDLIST				|
	grep '^> '				|
	sed -e 's/^> //g'			|
	while read docid
	do
		NAME="`docinfo -f view $docid`"
		NAME="`echo $NAME | awk -F: '{ print $2 }'`"
		NAME="`echo $NAME | egrep -i -v $INDEX_SKIP`"
		[ -n "$NAME" ] &&
		{
			TITLE="`docinfo -f title $docid`"
			Error "document not indexed: $docid ($TITLE)"
		}
	done

#
# Clean up
#
rm $INDEXLIST $IDLIST

# Zones...
# 	Zone 67 - this zone contains keywords for scoping.  The only legal
#	values are the keywords in the file $SEARCHPATH/Keys, and each of the
#	keywords must appear in some of the records.
#
[ "$QUIET" ] ||
	Status checking index zone 67 \(scoping keywords\)

FULPATH=$SEARCHPATH
export FULPATH

MASTER_KEYS=`grep -v "(Header Line)" $SEARCHPATH/Keys |sort|awk '{ print $1 }'`
SEARCH_KEYS=`ftiprt -z'67:67' $COLLECTION |  awk '{ print $5 }' | sort `

[ "$MASTER_KEYS" != "$SEARCH_KEYS" ] &&
{
#	Find the key(s) in error
	set -- $MASTER_KEYS
	while [ $1 ] ; do
	    [ `echo $SEARCH_KEYS | grep $1` ] ||
		Error "Scoping key has no associated documents: $1" 
	    shift
	done 

	set -- $SEARCH_KEYS
	while [ $1 ] ; do
	    [ `echo $MASTER_KEYS | grep $1` ] ||
		Error "Scoping zone (f 67) has an extraneous key: $1" 
	    shift
	done
}

# 	Check that there are no duplicate instances of zone 67 by checking
#	that the number of documents reported for a particular value is
#	the number of records with that value.
#
ftiprt -z'67:67' $COLLECTION |  
    while read SKIP DOCS RECORDS ZONE VALUE ; do
	[ $DOCS != $RECORDS ] &&
	    Error "inconsistent number of records for scoping keyword: $VALUE: $DOCS documents, $RECORDS records" 
    done

# 	Zone 97 - this zone contains author strings.  Valid authors are
#	defined by AUTHOR
#
[ "$QUIET" ] ||
	Status checking index zone 97 \(author\)

SEARCH_AUTHORS=`ftiprt -z'97:97' $COLLECTION |  awk '{ print $5 }' | sort `

[ "$AUTHORS" != "$SEARCH_AUTHORS" ] &&
{
#	Find the key(s) in error
	set -- $AUTHORS
	while [ $1 ]; do
	    [ `echo $SEARCH_AUTHORS | grep $1` ] ||
		Warning "Author $1 has no associated documents" 
	    shift
	done 

	set -- $SEARCH_AUTHORS
	while [ $1 ] ; do
	    [ `echo $AUTHORS | grep $1` ] ||
		Error "Author zone (f 97) has a nonstandard value: $1" 
	    shift
	done
}

# 	Check that there are no duplicate instances of zone 97 
#
ftiprt -z'97:97' $COLLECTION |  
    while read SKIP DOCS RECORDS ZONE VALUE ; do
	[ $DOCS != $RECORDS ] &&
	    Error "inconsistent number of records for author: $VALUE: $DOCS documents, $RECORDS records" 
    done


[ "$REMOVED"] &&
{	# Don't perform this check - it doesn't work
#
# 	Zone 66 - this zone contains title strings.  Titles need to be
#	in the format '<section_title> "<book_title>"'
#
[ "$QUIET" ] ||
	Status checking index zone 66 \(title\)

ftcout $SEARCHPATH/$COLLECTION            |
        egrep "^f 65|^f 66"               | 
	paste -d"#" - - 		|
 	sed -e 's/.*</</g' -e 's/";#f 66 */ /g' -e 's/;$//'|
	grep -v $TITLE_FORMAT				|
	while read ID TITLE ; do
		Warning "$ID has a non-standard title: $TITLE" 
	done

#
}	# end of REMOVED section

# Terms...
 
[ "$QUIET" ] ||
	Status Done.

exit 0
