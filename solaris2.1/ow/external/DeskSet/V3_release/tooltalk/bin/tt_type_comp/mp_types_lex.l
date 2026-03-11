%{
#include <stdlib.h>
#include "mp_types_gram.h"
#include "mp_types_table.h"
extern "C" {
int input(void);
void output(int);
void unput(int);
}
%}

%%

otype				{ return OTYPE; }
inherit				{ return INHERIT; }
from				{ return FROM; }
ptype				{ return PTYPE; }
per_file			{ return PER_FILE; }
per_session			{ return PER_SESSION; }
start				{ return START; }
observe				{ return OBSERVE; }
handle				{ return HANDLE; }
file				{ return FILE_SCOPE; }
session				{ return SESSION; }
file_in_session                 { return FILE_IN_SESSION; }
request				{ return REQUEST; }
notification			{ return NOTIFICATION; }
void				{ return VOID; }
in				{ return IN; }
out				{ return OUT; }
inout				{ return INOUT; }
queue				{ return QUEUE; }
opnum				{ return OPNUM; }
":"				{ return COLON; }
";"				{ return SEMICOLON; }
"{"				{ return LCURL; }
"}"				{ return RCURL; }
"=>"				{ return INFER; }
"("				{ return LPAREN; }
")"				{ return RPAREN; }
","				{ return COMMA; }
"="				{ return EQUAL; }

[a-zA-Z][-_a-zA-Z0-9]*		{ return TT_IDENTIFIER; }
\"[^"]*\" 			{ return TT_STRING; }
[0-9]+				{ return TT_NUMBER; }

[ \t\n]	;

%%
