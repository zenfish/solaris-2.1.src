#include <sys/types.h>
#include <sys/dditypes.h>
#include <sys/ddidmareq.h>
#include <sys/ddi_impldefs.h>

dev_info
.>t
{*devi_name,<t}/"name:"8ts
<t/"parent"16t"child"16t"sibling"n{devi_parent,X}{devi_child,X}{devi_sibling,X}
+/"nodeid"16t"instance"16t"ops"n{devi_nodeid,X}{devi_instance,X}{devi_ops,p}
+/"pdata"16t"ddata"16t"drvprop"n{devi_parent_data,X}{devi_driver_data,X}{devi_drv_prop_ptr,X}
+/"sysprop"16t"minor"n{devi_sys_prop_ptr,X}{devi_minor,X}{END}
