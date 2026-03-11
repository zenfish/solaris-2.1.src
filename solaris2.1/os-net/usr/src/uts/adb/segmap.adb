#include <sys/param.h>
#include <sys/types.h>
#include <sys/t_lock.h>
#include <vm/seg_map.h>

segmap_data
./"lock (mutex)"
.$<<mutex{OFFSETOK}
+/"sm"16t"free"16t"free_cv"8t"prot"n{smd_sm,X}{smd_free,X}{smd_free_cv,x}{smd_prot,B}
+/"want"16t"hashsz"16t"hash"n{smd_want,B}16t{smd_hashsz,X}{smd_hash}{END}
