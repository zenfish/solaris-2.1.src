#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/tiuser.h>
#include <rpc/types.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <nfs/nfs_clnt.h>

mntinfo
./"lock"
.$<<mutex{OFFSETOK}
+/"knetconfig"n{mi_knetconfig,X}n"addr"
+$<<netbuf{OFFSETOK}
+/"syncaddr"
.$<<netbuf{OFFSETOK}
+/"rootvp"16t"flags"16t"tsize"16t"stsize"n{mi_rootvp,X}X{OFFSETOK}{mi_tsize,X}{mi_stsize,X}
+/"bsize"16t"mntno"16t"timeo"16t"retrans"n{mi_bsize,X}{mi_mntno,X}{mi_timeo,D}{mi_retrans,X}
+/"hostname"n{mi_hostname,32C}
+/"netname"16t"netnamelen"16t"authflavor"16t"acregmin"n{mi_netname,X}{mi_netnamelen,D}{mi_authflavor,D}{mi_acregmin,U}
+/"acregmax"16t"acdirmin"16t"acdirmax"n{mi_acregmax,U}{mi_acdirmin,U}{mi_acdirmax,U}n"mi_timers"
+$<<rpctimer{OFFSETOK}
+$<<rpctimer{OFFSETOK}
+$<<rpctimer{OFFSETOK}
+$<<rpctimer{OFFSETOK}
+/"curread"16t"curwrite"16t"async_reqs"n{mi_curread,X}{mi_curwrite,X}{mi_async_reqs,X}
+/"async_tail"16t"async_req_cv"n{mi_async_tail,X}{mi_async_reqs_cv,x}
+/"rthreads"16t"flag"8t"flag_cv"n{mi_rthreads,x}16t{mi_flag,x}{mi_flag_cv,x}n"async_lock"
+$<<mutex{OFFSETOK}
+/"mi_pathconf"n{mi_pathconf,X}{END}
