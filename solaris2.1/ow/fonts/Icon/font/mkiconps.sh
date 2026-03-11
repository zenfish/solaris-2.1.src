#! /bin/sh
egrep "^(STARTCHAR|ENCODING)" Icon12.afb>icon.ps
ed - icon.ps<<'EOF'
g/STARTCHAR/j
1,$s'STARTCHAR *\(.*\)ENCODING *\(.*\)'/\1 \2 def'
1i
/icondict 220 dict dup begin
.
$a
end def
% Usage: x y moveto /iconname showicon
/showicon {
	currentfont ( ) dup 0 icondict 5 index get put
	iconfont setfont show setfont pop } def
/iconfont (Icon) findfont 12 scalefont def
.
0r Copyright.ps
w
q
EOF
