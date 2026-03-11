#! /bin/sh
egrep "^(STARTCHAR|ENCODING)" olcursor.bdf>cursor.ps
ed - cursor.ps<<'EOF'
g/STARTCHAR/j
1,$s'STARTCHAR *\(.*\)ENCODING *\(.*\)'/\1 \2 def'
1i
/cursordict CURSORDICT_SIZE dict def
cursordict begin
.
$a
end
% Usage: x y moveto /cursorname showicon
/showcursor {
	currentfont ( ) dup 0 cursordict 5 index get put
	cursorfont setfont show setfont pop } def
/cursorfont (OLCursor) findfont 12 scalefont def
.
0r Copyright.ps
w
q
EOF

cursordict_size=`awk '$1=="CHARS" {print $2}' olcursor.bdf`
ed - cursor.ps << EOF
/CURSORDICT_SIZE/s//$cursordict_size/
w
q
EOF
