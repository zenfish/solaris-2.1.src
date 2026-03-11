#ident	"@(#)maxcol.awk	1.3	92/07/14 SMI"       /* SVr4.0 1.1 */

BEGIN {
	maxcol = 0
}

maxcol < length { maxcol = length }

END {print maxcol}
