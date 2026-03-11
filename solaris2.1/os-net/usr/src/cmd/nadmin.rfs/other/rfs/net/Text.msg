#ident	"@(#)Text.msg	1.3	92/07/14 SMI"       /* SVr4.0 1.2 */
###############################################################################
#    Module Name:  Text.display
#    Description:  
#     Lists Netwks supporting RFS  
#	(get netspecs of transport providers supporting RFS - dname -n
#	 get description/comment from /etc/netconfig
#
###############################################################################
title="Sets Network Support for Remote File Sharing"
columns=60

`readfile $INTFBASE/display.msg | message -p`

text="
`readfile $ARG1`"
