/*      @(#)errmsg.h 1.27 92/08/31 SMI      */

/*
* Copyright (c) 1990 by Sun Microsystems, Inc.
*/



#define DLXERR_OPEN	"Unable to open %s. Check device for existence and/or permission.\n"

#define DLXERR_OPEN_DEVICE	"Unable to open %s. Check device for existence and/or permission: "

#define DLXERR_PIXEL_MODE_AT	"Pixel Access Mode error at x=%d y=%d, bank=%d, exp=0x%x,obs=0x%x, xor=0x%x. Suspect faulty HFB.\n"

#define DLXERR_BYTE_MODE_AT	"Byte/Stencil Access Mode error at x=%d y=%d, exp=0x%x,obs=0x%x, xor=0x%x. Suspect faulty HFB.\n"

#define DLXERR_DIRECT_PORT	"Direct Port Error: "

#define DLXERR_HDL_EXEC		"Failed with error code %d: %s\n"

#define DLXERR_OPEN_HDL_FILE	"Can't open display list file %s. Suspect incomplete or incorrect software installation. Files may also have been corrupted because file system ran out of space in /tmp. Appr. 1.5MB in /tmp is required.\n"

#define DLXERR_READ_HDL_FILE	"Can't read display list file %s. Suspect incomplete or incorrect software installation. Files may also have been corrupted because file system ran out of space in /tmp. Appr. 1.5MB in /tmp is required.\n"

#define DLXERR_CONNECT		"Communication with Graphics Engine failed. Suspect incomplete or incorrect software installation. Front-End Firmware may also be dead.\n"

#define DLXERR_SYSTEM_INITIALIZATION	"System initialization failed. Suspect incomplete or incorrect software installation. Front-End Firmware may also be dead.\n"

#define DLXERR_FOUND_IN	"Error(s) found in "

#define DLXERR_RED	"RED "

#define DLXERR_GREEN	"GREEN "

#define DLXERR_BLUE	"BLUE "

#define DLXERR_COMPONENTS	"component(s).\n"

#define DLXERR_TAR	"tar: %s\n"

#define DLXERR_VFORK	"vfork: %s\n"

#define DLXERR_TAR_NEVER_FINISHED	"'tar' never finished. System software problem.\n"

#define DLXERR_REDUCE_RED	"Can't reduce result image, RED component.  Suspect incomplete or incorrect software installation.\n"

#define DLXERR_REDUCE_GREEN	"Can't reduce result image, GREEN component.  Suspect incomplete or incorrect software installation.\n"

#define DLXERR_REDUCE_BLUE	"Can't reduce result image, BLUE component.  Suspect incomplete or incorrect software installation.\n"

#define DLXERR_BACKGRND_PROCCESS_HANGS	"Background process wouldn't die. System error.\n"

#define DLXERR_INTEGRATION_TEST_FAILED	"failed with %d error(s).\n"

#define DLXERR_HDL_FILE_TOO_BIG "Display list file is too big for the remaining VM! hdl_size=0x%X, vm_size=0x%X\n"

#define DLXERR_UNKNOWN_CTX_ATTRIBUTE "Unknown Context Attribute!.\n"

#define DLXERR_OPEN_FILE_TO_DUMP "Can't open %s to dump frame buffer.\n"

#define DLXERR_ACCELERATOR_PORT_DRAWING_TO_DB "Arbitration Test: Accelerator port drawing in double buffer mode, "

#define DLXERR_ARBITRATION_FAILED "Arbitration test failed.\n"

#define DLXERR_VIDEO_MEMORY_FAILED "Direct Port Video Memory test failed.\n"

#define DLXERR_FE_TIMEOUT "Front End (Firmware) not responding. This may indicate that the Firmware has died. Try to run gtconfig.\n"

#define DLXERR_USER_TEST_ABORTED "The execution of display list is aborted.\n"

#define DLXERR_HK_OPEN_FAILED "hk_open failed. GT system is either not initialized or not connected.\n"

#define DLXERR_HK_DISCONNECT_FAILED "hk_disconnect failed. System software error.\n"

#define DLXERR_HK_MUNMAP_FAILED "hk_munmap failed. System software error.\n"

#define DLXERR_ERROR_CONDITION "HGPFE firmware has detected an error in the display list.  Error code = %d : %s\n"

#define DLXERR_UNKNOWN_TRAP_INSTRUCTION "Got XCPU interrupt, but user_mcb_ptr->trap_instruction = 0x%X, expect 0x%X. System software error.\n"

#define DLXERR_NOT_TRAP_INSTRUCTION "Got XCPU interrupt, but it's not a trap instruction, error code = %d : %s. This may indicate that the Firmware has died. Try to run gtconfig.\n"

#define DLXERR_ERR_INSTRUCTION "At FE firmware program counter 0x%x, expected display list instruction 0x%x, observed 0x%x.\n"

#define DLXERR_DPC_OUT_OF_RANGE "The HGPFE pgrogram counter value 0x%x is out of VM range.  The HGPFE firmware maybe fetching instruction from bogus memory area.\n"

#define DLXERR_LDM_FAILED "LDM error: %s Suspect faulty HGPFE.\n"

#define DLXERR_SU_SHARED_RAM "SU Shared RAM error: %s Suspect faulty HGPRP.\n"

#define DLXERR_RENDERING_PIPELINE "Rendering Pipeline error: %s Suspect faulty HGPRP.\n"

#define DLXERR_VIDEO_MEM_I860_IMAGE_A "Image plane A error: %s Suspect faulty HFB.\n"

#define DLXERR_VIDEO_MEM_I860_IMAGE_B "Image plane B error: %s Suspect faulty HFB.\n"

#define DLXERR_VIDEO_MEM_I860_DEPTH "Depth plane error: %s Suspect faulty HFB.\n"

#define DLXERR_VIDEO_MEM_I860_WID "WID plane error: %s Suspect faulty HFB.\n"

#define DLXERR_VIDEO_MEM_I860_CURSOR "Cursor plane error: %s Suspect faulty HFB.\n"

#define DLXERR_VIDEO_MEM_I860_FCS_A "Fast Clear Plane A error: %s Suspect faulty HFB.\n"

#define DLXERR_VIDEO_MEM_I860_FCS_B "Fast Clear Plane B error: %s Suspect faulty HFB.\n"

#define DLXERR_PICK_MISSES "Pick Detect misses: %d lines and/or %d triangles inside the pickbox and/or %d lines and triangles outside the pickbox.\n"

#define DLXERR_PICK_ECHO "Pick Echo failed: %s"

#define DLXERR_FB_GETMONITOR "Failed to get monitor mode: %s. Software error.\n"

#define DLXERR_FB_SETMONITOR "Failed to set monitor mode to %d : %s. Software error.\n"

#define DLXERR_FB_SETDIAGMODE "Failed to set diagnostic mode: %s. Software error.\n"

#define DLXERR_WLUT "WLUT Test: %s Suspect faulty HFB.\n"

#define DLXERR_CLUT "CLUT Test: %s Suspect faulty HFB.\n"

#define MEMORY_ERROR "Memory error."

#define HARDWARE_TIMEOUT "Hardware timeout."

#define CHECKSUMS_DONT_MATCH "Checksums don't match."

#define UNKNOWN_ERROR "Unknown error."

#define GTTEST_DATA_MISSING "Data file %s missing in the current test directory and in /usr/diag/sundiag.\n"

#define DLXERR_TAR_KILLED "Tar died due to signal %d.\n"

#define DLXERR_TAR_ERROR "TAR failed. Note: A space of appr. 1.5MB in /tmp is required for the test to run correctly.\n"

#define USER_ABORT_MESSAGE "Ctrl-C detected. Test aborted.\n"

#define GRAB_POINTER_FAILED "XGrabPointer failed: %s  Software error.\n"

#define ERROR_CREATE_RASTER "Create_Raster failed for device %s. Check device for existence and/or permissions.\n"

#define ERROR_CREATE_CHILD_RASTER "Create_Raster failed for type RAS_CHILD.\n"

#define ERROR_MALLOC_FAILED "Malloc failed.\n"

#define DLXERR_UNIQUE_WID "Failed to allocate unique WID for 24-bit plane.  Suspect incomplete or incorrect software installation.\n"

#define DLXERR_WIDFREE "Error in freeing WID.  Software error.\n"

#define DLXERR_CLUTPOST "Error in posting Color LUTs.  Software error.\n"

#define DLXERR_CLUT_TEST "CLUT #%d, index %d, color %s, expected 0x%02X, received 0x%02X."

#define DLXERR_CLUT "CLUT Test: %s Suspect faulty HFB.\n"

#define DLXERR_CLUTREAD "Error in reading Color LUTs.\n"

#define DLXERR_SETGAMMA "Error setting Gamma.  Run gtconfig.\n"

#define DLXERR_GETGAMMA "Error reading Gamma.  Run gtconfig.\n"

#define DLXERR_GETWPART "Error reading WID plane split.  Run gtconfig.\n"

#define DLXERR_5HWWIDS "This program requires the default setting of 5 HW and 5 SW WID Planes.  Run gtconfig.\n"

#define DLXERR_WID_ENV "This program requires the default setting of 5 HW and 5 SW WID Planes.  Enter \"unsetenv XNEWS_WID_PLANES\" and try again.\n"

#define DLXERR_CREATE_CT "Error creating color translation object.\n"
#define DLXERR_CREATE_CONTEXT "Error creating context object.\n"
#define DLXERR_CREATE_PATH "Error creating path object.\n"
