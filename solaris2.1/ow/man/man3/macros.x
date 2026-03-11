.	\" macros for printing X11 Intrinsics man pages
.	\"
.	\" adapted from MIT macros - john litt April/May 90
.	\" things I whacked begin with "J" which is unused in -man
.	\"
.	\" added .TH from Sun -man 
.	\" @(#)macros.x 1.2 91/07/22
.	\"
.de JL
.ie t .ft L
.el  .ft B
..
.de JR
.ft R
..
.de JS
.JL
.nf
..
.de JE
.JR
.fi
..
.\	" - renamed from Pn - jl
.	\" - changed bold to listing and italic to bold
.de Jn
.ie t \\$1\fL\^\\$2\^\fR\\$3
.el \\$1\fB\^\\$2\^\fP\\$3
..
.	\" - renamed from PN - jl
.	\" - changed bold to listing and italic to bold
.de JN
.ie t \fL\^\\$1\^\fR\\$2
.el \fB\^\\$1\^\fP\\$2
..
.	\" - DS and De seem to be missing something
.	\"  and in any case produce illegible shrunken output
.	\"  [e.g.   n(PS not defined ?? ]
.	\"  so I 'm booting them - jl
.	\"  replaced in text by .JS and .JE
.	\".de Ds
.	\".nf
.	\".\\$1D \\$2 \\$1
.	\".ft 1
.	\"ps \\n(PS
.	\" note these next 2 lines were already commented out
.	\".\".if \\n(VS>=40 .vs \\n(VSu
.	\".\".if \\n(VS<=39 .vs \\n(VSp
.	\"..
.	\".de De
.	\".ce 0
.	\"if \\n(BD .DF
.	\".nr BD 0
.	\".in \\n(OIu
.	\".if \\n(TM .ls 2
.	\".sp \\n(DDu
.	\".fi
.	\"..
.de FD
.LP
.KS
.TA .5i 3i
.ta .5i 3i
.nf
..
.de FN
.fi
.KE
.LP
..
.de IN		\" send an index entry to the stderr
.tm \\n%:\\$1:\\$2:\\$3
..
.de C{
.KS
.nf
.D
.\"
.\"	choose appropriate monospace font
.\"	the imagen conditional, 480,
.\"	may be changed to L if LB is too
.\"	heavy for your eyes...
.\"
.ie "\\*(.T"480" .ft L
.el .ie "\\*(.T"300" .ft L
.el .ie "\\*(.T"202" .ft PO
.el .ie "\\*(.T"aps" .ft CW
.el .ft R
.ps \\n(PS
.ie \\n(VS>40 .vs \\n(VSu
.el .vs \\n(VSp
..
.de C}
.DE
.R
..
.de NT
.ne 7
.ds NO Note
.if \\n(.$>$1 .if !'\\$2'C' .ds NO \\$2
.if \\n(.$ .if !'\\$1'C' .ds NO \\$1
.ie n .sp
.el .sp 10p
.TB
.ce
\\*(NO
.ie n .sp
.el .sp 5p
.if '\\$1'C' .ce 99
.if '\\$2'C' .ce 99
.in +5n
.ll -5n
.R
..
.		\" Note End -- doug kraft 3/85
.de NE
.ce 0
.in -5n
.ll +5n
.ie n .sp
.el .sp 10p
..
.\	" - end MIT stuff
.\	"
.\	"
.\"
.\"	special macros for MIT X window system intrinsics man pages
.\"
.de TH
.PD
.DT
.if n .nr IN .5i
.if t .nr IN .5i
.ll 6.5i
.nr LL \\n(.l
.ds ]H \\$1\|(\|\\$2\|)
.ds ]D MISC. REFERENCE MANUAL PAGES
.if '\\$2'1' .ds ]D USER COMMANDS 
.if '\\$2'1C' .ds ]D USER COMMANDS
.if '\\$2'1G' .ds ]D USER COMMANDS
.if '\\$2'1S' .ds ]D USER COMMANDS
.if '\\$2'1V' .ds ]D USER COMMANDS 
.if '\\$2'2' .ds ]D SYSTEM CALLS
.if '\\$2'2V' .ds ]D SYSTEM CALLS
.if '\\$2'3' .ds ]D C LIBRARY FUNCTIONS
.if '\\$2'3C' .ds ]D COMPATIBILITY FUNCTIONS
.if '\\$2'3F' .ds ]D FORTRAN LIBRARY ROUTINES
.if '\\$2'3K' .ds ]D KERNEL VM LIBRARY FUNCTIONS
.if '\\$2'3L' .ds ]D LIGHTWEIGHT PROCESSES LIBRARY
.if '\\$2'3M' .ds ]D MATHEMATICAL LIBRARY
.if '\\$2'3N' .ds ]D NETWORK FUNCTIONS
.if '\\$2'3R' .ds ]D RPC SERVICES LIBRARY
.if '\\$2'3S' .ds ]D STANDARD I/O FUNCTIONS
.if '\\$2'3V' .ds ]D C LIBRARY FUNCTIONS
.if '\\$2'3Xt' .ds ]D Xt Intrinsics
.if '\\$2'4' .ds ]D DEVICES AND NETWORK INTERFACES
.if '\\$2'4F' .ds ]D PROTOCOL FAMILIES
.if '\\$2'4I' .ds ]D DEVICES AND NETWORK INTERFACES
.if '\\$2'4M' .ds ]D DEVICES AND NETWORK INTERFACES
.if '\\$2'4N' .ds ]D DEVICES AND NETWORK INTERFACES
.if '\\$2'4P' .ds ]D PROTOCOLS
.if '\\$2'4S' .ds ]D DEVICES AND NETWORK INTERFACES
.if '\\$2'4V' .ds ]D DEVICES AND NETWORK INTERFACES
.if '\\$2'5' .ds ]D FILE FORMATS
.if '\\$2'5V' .ds ]D FILE FORMATS
.if '\\$2'6' .ds ]D GAMES AND DEMOS
.if '\\$2'7' .ds ]D ENVIRONMENTS, TABLES, AND TROFF MACROS
.if '\\$2'7V' .ds ]D ENVIRONMENTS, TABLES, AND TROFF MACROS
.if '\\$2'8' .ds ]D MAINTENANCE COMMANDS
.if '\\$2'8C' .ds ]D MAINTENANCE COMMANDS
.if '\\$2'8S' .ds ]D MAINTENANCE COMMANDS
.if '\\$2'8V' .ds ]D MAINTENANCE COMMANDS
.if '\\$2'L' .ds ]D LOCAL COMMANDS
.if !\\$4 .ds ]W \\$4
.if !\\$5 .ds ]D \\$5
.wh 0 }H
.if t .wh -1i }F
.if n .wh -1.167i }F
.em }M
.if !\\n(nl .if !\\nP .nr P 1
.if !\\n(nl .if \\nP .pn \\nP
.if \\nX .if \\nP>=\\nX \{\
.ds PN \\nP
.pn 1
.af % a
.nr X 0 \}
.if !\\n(nl .if \\nP .nr P 0
.if  \\nC .if \\n(nl .bp
.if  !\\nC .if \\n(nl .bp 1
.ds ]L Last change: \\$3
.}E
.DT
.nr )I .5i
.nr )R 0
.  \".if n .na
.mk ka
.if !'\\n(ka'-1' .bp
.if \\nF .tm .CE MAN-PAGE 1 \\$1(\\$2) \\n%
..
.	\" - EOF
