/* @(#)M% 1.1 88/10/26 */
#ifndef _vglib_server_h
#define _vglib_server_h
#include <nmw/vglib.h>

typedef struct {
    char  *device_name;
    u_long server_id;		/* default server id */
    u_int base_address;		/* default base address for graphics board */
    bool_t supports_interlace;	/* does the board support interlace? */
    bool_t supports_altbase;	/* can board be configured at alternate addr?*/
    vglib_dev_flags flags;	/* default initialization flags */
} vglib_interface;

void vglib_server();
#endif  /* _vglib_server_h */








