#!/bin/sh

# script to filter the I18N message file before installing it.

awk '
BEGIN {
	number = 1
}

/^domain/ {
	print $0
	continue
}

/^#/ {
#	if (comments != "")
#		comments = comments "\n" $0
#	else
#		comments = $0
#	continue
	print $0
}

/^msgid/ {
	msgid = $0
	continue
}

/^msgstr/ {
	if (msg_str[msgid] != "")
		printf("# DUP MSGID: %s\n", msgid)
	else
		printf("%s\n%s\n", msgid, $0)
	msg_str[msgid] = $0
	comments = ""
}	
' $*
