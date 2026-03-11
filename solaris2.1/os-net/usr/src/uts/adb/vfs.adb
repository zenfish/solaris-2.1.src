#include <sys/types.h>
#include <sys/vfs.h>

vfs
./"next"16t"vop"16t"vnodecvd"16t"flag"n{vfs_next,X}{vfs_op,p}{vfs_vnodecovered,X}{vfs_flag,X}
+/"bsize"16t"fstype"16t"data"16t"maj"8t"min"n{vfs_bsize,D}{vfs_fstype,D}{vfs_dev,2x}
+/"bcount"16t"nsubmnts"n{vfs_bcount,D}{vfs_nsubmounts,d}
