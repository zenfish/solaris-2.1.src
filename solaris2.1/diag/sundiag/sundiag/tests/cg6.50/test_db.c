#include <stdio.h>
#include <shapes.h>
#include <sh_CMAP.h>
#include <sh_RAS.h>
#include <stdio.h>
#include <sys/select.h>
#include "fbio.h"
#include <sys/fcntl.h>
#include <sys/filio.h>
#include "sdrtns.h"

test_db(ctx,ras)
CONTEXT ctx;
RASTER ras;
{
	CMAP cmap;
 	int dblflag=FALSE;
	int i, tmpfd;
	int visible_buffer;
	RASTER cg6_ras1, cg6_ras2;
	extern flip_buffer(), write_buff_0(), write_buff_1();
	struct cg6_info cinfo;

	func_name = "test_db";
	TRACE_IN
	cg6_ras1 = Get_Context(ctx, CTX_RASTER);
	dblflag = Get_Raster(ras, RAS_SCR_HAS_HDB);
	/*printf("dblflag: %d\n",dblflag);*/
	if (dblflag!=1) return(0); 
	  dbuf(ctx,ras);
	  write_buff_1();
	  display_buff_1();
	  /*test_fb(ctx);*/
	  write_buff_0();
	  display_buff_0();
	  test_polygon(ctx, ras);
	  test_fb(ctx);
	for(i=0;i<10;i++) {
	   flip_buffer();
	}
	  write_buff_0();
	TRACE_OUT
}
