#! /bin/sh
egrep "^(STARTCHAR|ENCODING)" NeWSCursor12.afb>cursor.ps
ed - cursor.ps<<'EOF'
g/STARTCHAR/j
1,$s'STARTCHAR *\(.*\)ENCODING *\(.*\)'/\1 \2 def'
1i
/cursordict 35 dict def
cursordict begin
.
$a
end
% Usage: x y moveto /cursorname showicon
/showcursor {
	currentfont ( ) dup 0 cursordict 5 index get put
	cursorfont setfont show setfont pop } def
/cursorfont (NeWSCursor) findfont 12 scalefont def
.
0r Copyright.ps
w
q
EOT
