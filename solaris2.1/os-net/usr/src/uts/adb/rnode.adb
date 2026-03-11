#include <rpc/types.h>
#include <sys/time.h>
#include <sys/t_lock.h>
#include <sys/vfs.h>
#include <nfs/nfs.h>
#include <sys/vnode.h>
#include <nfs/rnode.h>

rnode
./"freef"16t"freeb"16t"hash"n{r_freef,X}{r_freeb,X}{r_hash,X}n
+$<<vnode{OFFSETOK}
+/"rwlock"
.$<<rwlock{OFFSETOK}
+/"statelock"
.$<<mutex{OFFSETOK}
+/"fh"n16x
+/"nextr"16t"flags"8t"error"n{r_nextr,X}{r_flags,x}{r_error,d}n
+/"cred"16t"unlcred"n{r_cred,X}{r_unlcred,X}n
+/"unlname"16t"unldvp"16t"size"n{r_unlname,X}{r_unldvp,X}{r_size,X}n"attr"
+$<<vattr{OFFSETOK}
+/"attrtime.sec"16t"attrtime.usec"n{r_attrtime,2X}n
+/"iocnt"8t"opencnt"n{r_iocnt,x}{r_opencnt,X}{END}
