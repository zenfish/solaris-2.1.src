#ident	"@(#)startfailed.t	1.4	92/07/22 SMI"
#	       /* SVr4.0 1.2 */

title="Start printer services task"

altslks=true

row=15
columns=55

begrow=distinct
begcol=distinct

text="

    A failure has occurred while attempting to
    start the printer service.

`readfile $error`

    Press CANCEL to quit.
"

name=CANCEL
button=14
action=CLOSE `getfrm`
