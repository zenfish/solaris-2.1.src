/**
 * Name:
 *       vglib_common.h
 *
 * Description:
 *    declarations for all functions in libvgcom.a
 **/
#ifndef _vglib_common_h
#define _vglib_common_h
#include "vglib.h"

char  *vglib_result_string();
char  *vglib_imgtype_string();
char  *vglib_color_string();
char  *vglib_curpat_string();
vglib_result vglib_cie2rgb();	

vglib_result vglib_data_read();
vglib_result vglib_clut_read();
vglib_result vglib_data_write();
vglib_result vglib_img_seg_data();
vglib_result vglib_img_data_reorg();

vglib_result vglib_dec_bsh();
vglib_result vglib_dec_clut();
vglib_result vglib_dec_dyuv();
vglib_result vglib_dec_rgbmodel();
vglib_result vglib_dec_yuvmodel();
vglib_result vglib_enc_bsh();
vglib_result vglib_enc_clut();
vglib_result vglib_enc_dyuv();
vglib_result vglib_enc_rgbmodel();
vglib_result vglib_dec_yuvmodel();
#endif
