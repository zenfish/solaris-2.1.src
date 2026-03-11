#ident	"@(#)Text.msg	1.3	92/07/14 SMI"       /* SVr4.0 1.4 */
title="$ARG1"
columns=50
`readfile $INTFBASE/display.msg | message -p`

text="`readfile $ARG2`"
