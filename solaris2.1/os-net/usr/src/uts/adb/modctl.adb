#include "sys/modctl.h"
modctl
.>m
{*mod_modname,<m}>f
./"Module name "s
<m/"next"16t"prev"16t"id"16t"mp"n{mod_next,X}{mod_prev,X}{mod_id,D}{mod_mp,X}
+/"thread"16t"modinfo"16t"linkage"n{mod_inprogress_thread,X}{mod_modinfo,X}{mod_linkage,X}
+/"filename"16t"module name"16t"busy"16tn{mod_filename,X}{mod_modname,2X}
+/"stub hold"16t"state"n{mod_stub,2X}
+/"requisites"16t"dependents"16t"loadcnt"n{mod_requisites,X}{mod_dependents,X}{mod_loadcnt,D}{END}
