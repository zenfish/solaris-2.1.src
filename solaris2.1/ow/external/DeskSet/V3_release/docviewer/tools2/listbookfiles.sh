#!/bin/sh

#
# List all PS files referenced by a book
#

USAGE="[bookid]"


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
[ $# -eq 1 ]  ||  { Usage ; exit 1; }
BOOK=$1
CheckBookInfo


#
# Get PS files referenced in 'view' links.
# We get PostScript file name by stripping it out of the
# view link: (view = view:filename:pageno).
#
ListViewLinkPSFiles()
{
	bookdump $BOOK				| \
		xargs docinfo -fview		| \
		awk -F: '{print $2}'		| \
		sort | uniq			| \
		sed -e "s,^,$DOCPATH/$BOOK/,g"
}


#
# Get PS files referenced in 'print' links.
# We get PostScript file name by stripping it out of the
# print link: (print = print:filename:pageno).
#
ListPrintLinkPSFiles()
{
	bookdump $BOOK				| \
		xargs docinfo -fprint		| \
		grep 'print:'			| \
		awk -F: '{print $2}'		| \
		sort | uniq			| \
		sed -e "s,^,$DOCPATH/$BOOK/,g"
}


#
# Get PS files listed in files referenced in 'printfile' links.
# We get PostScript file name by stripping it out of the
# print link: (print = print:filename:pageno).
#
ListPrintFileLinkPSFiles()
{
	bookdump $BOOK				| \
		xargs docinfo -fprint		| \
		grep 'printfile:'		| \
		awk -F: '{print $2}'		| \
		sort | uniq			| \
		sed -e "s,^,$DOCPATH/$BOOK/,g"	| \
		xargs cat			| \
		grep -v '^#'			| \
		sort | uniq			| \
		sed -e "s,^,$DOCPATH/$BOOK/,g"
}



#
# Make sure document directory exists
#
checkdocdir $BOOK || exit 1

DOCPATH=`bookinfo -fpspath $BOOK`




#
# Check the PostScript files referenced in the 'view' and 'print' links,
# and indirectly in 'printfile' links of each document in book.
#
{ ListViewLinkPSFiles; ListPrintLinkPSFiles; ListPrintFileLinkPSFiles ; } \
	| sort | uniq


exit 0
