/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PRIMDATA_H
#define _XGLI_PRIMDATA_H

#pragma ident	"@(#)PrimData.h 1.33	92/10/23 SMI"	/* SOURCE	*/


//
// PrimData.h:
//
//	This header defines the internal point-list class.  This class is
//	made up of an array of geometry information, each being called a
//	"level".  As the geometry is processed through the pipeline, a new
//	level is specified for each stage.  In this manner all of the data
//	for each stage is always available, thus lighting can be done in MC
//	even after a point list has been transformed by referring back to
//	a previous level.
//

#include <xgl/xgl.h>
#include "xgli/utils.h"

#ifdef _EXAMPLES
//--------------------------------------------------------------------------
// Examples
//
//	Most ports will probably want to do 1, or 2, but 3 will still
//	work if the port is willing to take the performance hit in return
//	for more information.
//

// 1. Device that can DMA at LI-1 (E&S)
//	Can check pt_lists[0].pt_type to see what info is there.

li1_multi_polyline(PrimData  *pd)
{
    Xgli_api_data*        api_data;
    Xgli_api_point_data*  p;

    //
    // get handle for API info
    //
    api_data = pd->getApiData();
    p = &api_data->point_data;

    //
    // Send down the point lists
    //
    for (i = 0; i < p->num_pt_lists; i++)
	SEND_TO_HW(p->pt_lists[i].pts.f3d,
				 p->pt_size*p->pt_lists[i].num_pts);
}


// 2. Device that copies data to HW at LI-1 (like the GS, or GX)
//	See above for pt type handling

li1_multi_polyline(PrimData  *pd)
{
    Xgli_api_data*    api_data;
    Xgli_api_point_data*  p;

    //
    // get handle for API info
    //
    api_data = pd->getApiData();
    p = &api_data->point_data;

    for (i = 0; i < p->num_pt_lists; i++) {

	//
	// Hook up pointers to each data field - we can make macros to make
	// this cleaner.
	//
	gptr = (Xgl_pt_f3d*) ((char*) p->pt_lists[i].pts.f3d + p->geom_offset);
	cptr = (Xgl_color*) ((char*) p->pt_lists[i].pts.f3d + p->color_offset);

	//
	// Loop through each pt list
	//
	for (j = 0; j < p->pt_lists[i].num_pts; j++) {
	    SEND_TO_HW(gptr->x, gptr->y, gptr->z);
	    SEND_TO_HW(cptr->rgb.r, cptr->rgb.g, cptr->rgb.b);

	    //
	    // Bump pointers to next point.
	    //
	    XGLI_INCR(gptr, Xgl_pt_f3d*, p->pt_size);
	    XGLI_INCR(cptr, Xgl_color*, p->pt_size);
	}
    }
}


//
// 3. Device that wants to know all the base/offset info for each point list,
//	or wants to use multiple levels (SWP)
//

li1_multi_polyline(PrimData  *pd)
{
    Xgli_api_data*    api_data;
    Xgli_point_list*  ipl;
    Xgli_point_list*  opl;
    XglLevel*	      ld;
    XglLevel*	      out_ld;

    //
    // Inquire about the input level
    //
    ld = pd->getCurrentLevelData();
    ipl = ld->getPointLists();
    npl = ld->getNumPointLists();

    //
    // Set up an output level
    //
    pd->newLevel();
    out_ld = pd->getCurrentLevelData();
    opl = malloc(XGLI_BUNCH_OF_SPACE);
    out_ld->setPointLists(opl);
    
    for (i = 0; i < npl; i++, ipl++) {
	xform(ipl, opl);
	clip(ipl, opl);
	draw(opl);
    }

    free(opl);
}


// 4. Device that is ported to LI-2 (Xlib)
//	Once the Xgli_point_list has been extracted from the XglLevel class
//	it can be passed to a C function if the port so requires.
//
//	This case just handles solid colored lines - the exercize for extending
//	it to handle colors is left to the reader.

li1_multi_polyline(PrimData  *pd)
{
    Xgli_api_data*    api_data;
    Xgli_point_list*  ipl;
    XglLevel*	      ld;

    //
    // Inquire about the input level
    //
    ld = pd->getCurrentLevelData();
    ipl = ld->getPointLists();
    npl = ld->getNumPointLists();

    for (i = 0; i < npl; i++, ipl++) {

	//
	// Set up pointers to the 1st and 2nd pts in the list (assume
	// that SWP (LI-1) has gotten rid of degenerate cases)
	//
	step = ipl->geom_ptr.step_size;
	p1 = p2 = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
	XGLI_INCR(p2, Xgl_pt_f3d*, step);

	for (j = 1; j < ipl->num_points; j++) {
	    draw_vector(p1->x, p1->y, p1->z,   p2->x, p2->y, p2->z);
	    p1 = p2;
	    XGLI_INCR(p2, Xgl_pt_f3d*, step);
	}
    }
}

#endif

//---------------------------------------------------------------------------

//
// Geometry processing flags:
// [used to set processFlags in XglPrimData]
//
//	These flags determine which operations are done in the software
//	pipeline.  If a flag is turned off (set to 0) then that stage is
//	not done.  (Bits 1 and 2 are for face distinguishing)
//
#define XGLI_PROCESS_FLAG_FACE_DIST	0x100
#define XGLI_PROCESS_FLAG_FRONT_FACING	0x01
#define XGLI_PROCESS_FLAG_BACK_FACING	0x02
#define XGLI_PROCESS_FLAG_BOTH_FACING	0x03
#define XGLI_FACE_DIST_MASK		0x03

#define XGLI_PROCESS_FLAG_VIEW_CLIP	0x04
#define XGLI_PROCESS_FLAG_MODEL_CLIP	0x08
#define XGLI_PROCESS_FLAG_FACE_CULL	0x10
#define XGLI_PROCESS_FLAG_TRANSFORM	0x20
#define XGLI_PROCESS_FLAG_LIGHTING	0x40
#define XGLI_PROCESS_FLAG_SIL_EDGE	0x80
#define XGLI_PROCESS_FLAG_ALL		0xff

#define XGLI_CLOSE_FLAG			0x200

//
// Rendering flags (flags defined on a per-XglLevel basis):
// [used to set renderFlags in XglLevel]
//
//	These flags are to specify rendering characteristics that
//	may change depending on the PrimData level that is currently
//	being used.
//
#define XGLI_RENDER_FLAG_TRI_RESTART		0x00
#define XGLI_RENDER_FLAG_TRI_STRIP		0x01
#define XGLI_RENDER_FLAG_TRI_STAR		0x02
#define XGLI_RENDER_FLAG_USE_VTX_FLAGS		0x03
#define XGLI_RENDER_FLAG_TRI_MASK		0x03

#define XGLI_RENDER_FLAG_EDGES_ON		0x04
#define XGLI_RENDER_FLAG_IS_PLANAR		0x08

#define XGLI_RENDER_FLAG_FN_CONSISTENT_MASK	0x30
#define XGLI_RENDER_FLAG_FN_NOT_CONSISTENT	0x00
#define XGLI_RENDER_FLAG_FN_CONSISTENT		0x10
#define XGLI_RENDER_FLAG_FN_CONSISTENT_CW	0x20
#define XGLI_RENDER_FLAG_FN_CONSISTENT_CCW	0x30

#define XGLI_RENDER_FLAG_ALL_MASKS \
     (XGLI_RENDER_FLAG_TRI_MASK | XGLI_RENDER_FLAG_EDGES_ON | \
      XGLI_RENDER_FLAG_IS_PLANAR | XGLI_RENDER_FLAG_FN_CONSISTENT_MASK)


//
// Data presense flags.  If a given field has been supplied, either by the
// API, or internally, the apropriate flag will be set in the Xgli_point_list
// pt_type field.  This is only set for the XglLevel data, not the API data
// structures.
//

#define XGLI_GEOM_PRESENT		0x01
#define XGLI_COLOR_PRESENT		0x02
#define XGLI_NORMALS_PRESENT		0x04
#define XGLI_FLAGS_PRESENT		0x08
#define XGLI_DATA_PRESENT		0x10

#define XGLI_BACK_FACING		0x01
#define XGLI_FRONT_FACING		0x02
#define XGLI_MIXED_FACING		(XGLI_BACK_FACING|XGLI_FRONT_FACING)

//
// Define structs for the pure API data - these are the values that are
//	set when PrimData is first initialized and represent the minimum
//	useful info that a device needs.
//

#define XGLI_MAX_LEVELS		5
#define XGLI_MAX_SAVES		15

//
// Point information (xyz, color, normal, etc.)
//
struct Xgli_api_point_data {
    Xgl_pt_type   pt_type;		// last used point type
    Xgl_usgn32    num_pt_lists;		// num pl from the function call
    Xgl_usgn32    total_pts;		// total # of pts in all lists (not
					// set by default).
    Xgl_pt_list  *pt_lists;		// original pt lists
    Xgl_usgn32    pt_size;		// size of each pt, not including the
					// data mapping values beyond the first
					// one.  If the point type includes
					// data, then the real point size is:
					// pt_size +
					// (pt_lists[i].num_data_vals-1) *
					// sizeof(float)
    Xgl_usgn32    geom_offset;		// offset of x,y(,z)(,w)
    Xgl_usgn32    color_offset;		// offset of color field
    Xgl_usgn32    normal_offset;	// offset of normal field
    Xgl_usgn32    flag_offset;		// offset of flags
    Xgl_usgn32    data_offset;		// offset of data values
    Xgl_boolean   close_flag;		// close a polyline?
};

//
// Facet Data (color, normal)
//
struct Xgli_api_facet_data {
    Xgl_facet_type   facet_type;	// last used facet type
    Xgl_facet_list  *facet_list;	// facet list from API
    Xgl_usgn32       facet_size;	// size of each facet info
    Xgl_usgn32       color_offset;	// offset for color info
    Xgl_usgn32       normal_offset;	// offset for normal info
};

//
// API data - aglommeration of the above together with pgon class flags, and
//     bounding box from the function call.
//
struct Xgli_api_data {
    Xgli_api_point_data  point_data;	// Data from the Xgl_pt_list(s)
    Xgli_api_facet_data  facet_data;	// Data from the facet list
    Xgl_facet_flags      flags;		// Pgon classification flags
    Xgl_tlist_flags      tlist_flags;	// Tri-list flags
    Xgl_bbox            *bbox;		// Global point bounding box
};


//
// Just like XglPointer, except no methods.
// NB: if a port wishes to point the base_ptr to some malloc'ed memory,
//	then it is their responsibility to free it when it is finished.
//
struct Xgli_pointer {
    void       *base_ptr;	// base (starting) pointer
    void       *current_ptr;	// working (temp) pointer
    Xgl_usgn32  step_size;	// # of bytes to bump pointer by
};


//
// Xgli_point_list is essentially an Xgl_pt_list with the "pts" field expanded.
//	We could even put in a pointer to the original pt_list, but that
//	wouldn't make sense past level0.  Easier to copy it out (only 2 ints).
//
struct Xgli_point_list {
    Xgl_usgn32     orig_num_points;	// # of points in list
    Xgl_usgn32     current_num_points;	// temp counter
    Xgl_bbox      *bbox;		// bounding box
    Xgl_usgn32     num_data_vals;	// # of data mapping values at each vtx
    Xgl_usgn32     pt_type;		// what info is present
    Xgl_usgn32     ptn_first;		// start of line pattern
    Xgl_usgn32     ptn_last;		// end of line pattern
    Xgli_pointer   geom_ptr;		// base/step for x,y(,z)(,w)
    Xgli_pointer   color_ptr;		//  "    "    "  vertex colors
    Xgli_pointer   alt_color_ptr;       //  "    "    "  alt colors
    Xgli_pointer   edge_color_ptr;      //  "    "    "  Edge colors
    Xgli_pointer   normal_ptr;		//  "    "    "  vertex normals
    Xgli_pointer   flag_ptr;		//  "    "    "  flags
    Xgli_pointer   data_ptr;		//  "	 "    "  data mapping values
};


struct Xgli_facet_list {
    Xgl_facet_type facet_type;		// What info is present
    Xgl_usgn32     orig_num_facets;	// # of facets
    Xgl_usgn32     current_num_facets;	// temp counter
    Xgli_pointer   color_ptr;		// base/step for colors
    Xgli_pointer   normal_ptr;		//  "    "    "  normals
    void*          fflags;	       // Pointer to set of pts to front/back
                                    // Xgli_surf_attr/Xgli_surf_attr_3d structs 
};


//
// XglLevel:
//	This class contains all the point structures for each "level" of the
//	rendering pipeline.  This class is initialized from a member function
//	in XglPrimData that is called the forst time this information is
//	inquired.
//	The information contained herein includes the point and facet lists,
//	the total # of points in all of the point lists, and some initialization
//	and malloc flags.
//

class XglPrimData;

class XglLevel {
  friend
    XglPrimData;
  private:
    Xgl_usgn32		numPointLists;
    Xgl_usgn32		totalPoints;	// total pts in all the lists
    Xgli_point_list*	pointLists;	// this guy will have some memory
					// malloc'ed for it the first time.
					// The 2nd time, the memory will
					// still be there, so we can reuse
					// it if new "numPointLists" is <=
					// the old one.
    Xgli_facet_list	facetList;
    Xgl_usgn32		allocated;	// how many point lists are allocated
    Xgl_boolean		initialized;	// have the above been initialized?
    Xgl_usgn32		renderFlags;	// render flags
    void*		faceAttrs;	// front/back/mixed facing

  public:

    //
    //  The initLevel method takes API data structures and calculates all
    //  of the base pointers and step sizes for a level that has not been
    //  previously initialized.
    //
    void		initLevel(Xgl_usgn32, Xgl_pt_list*, Xgl_facet_list*);

    inline
    Xgl_boolean		isInitialized()    { return(initialized); }
    inline
    void		setInitialized(Xgl_boolean f)  { initialized = f; }

    inline
    Xgli_point_list*	getPointLists()    { return(pointLists); }
    inline
    Xgli_facet_list*	getFacetList()     { return(&facetList); }
    inline
    Xgl_usgn32		getNumPointLists() { return(numPointLists); }

    inline
    void		setPointLists(Xgli_point_list* p) { pointLists = p; }
    inline
    void		setFacetList(Xgli_facet_list* f) { facetList = *f; }
    inline
    void		setNumPointLists(Xgl_usgn32 n) { numPointLists = n; }
    inline
    void		incrementNumPointLists() { numPointLists++; }
    inline
    Xgl_usgn32		getRenderFlags() { return(renderFlags); }
    inline
    void		setRenderFlags(Xgl_usgn32 f) { renderFlags |= f; }
    inline
    void		unsetRenderFlags(Xgl_usgn32 f) { renderFlags &= ~f; }
    inline
    void*		getFaceAttrs() { return(faceAttrs); }
    inline
    void		setFaceAttrs(void* attrs) { faceAttrs = attrs; }
    inline
    Xgl_usgn32		getNumAllocated() { return(allocated); }

    //
    //  The constructor for the levels just sets some flags to 0
    //  The destructor should free malloc'ed stuff.
    //
    XglLevel();
};


class XglPrimData {
  public:
    inline
    Xgli_api_data*      getApiData() { return(&apiData); }

    inline
    const  Xgli_api_data*  getConstApiData() const { return(&apiData); }

    void		freeApiMem();

    //
    // These methods initialize the apiData data structure when PrimData
    // is about to be used for a new point list.
    //
    void		setApiData(Xgl_usgn32, Xgl_facet_flags,
					Xgl_tlist_flags, Xgl_bbox*,
					Xgl_pt_list*, Xgl_facet_list*);
    // shortcut routines (inlineable) for above
    inline
    Xgl_pt_type		getPointType(){return apiData.point_data.pt_type;}
    inline
    Xgl_facet_type	getFacetType(){return apiData.facet_data.facet_type;}
    inline
    void		setFlags(Xgl_facet_flags fl){apiData.flags = fl;}
    inline 
    void		setBbox(Xgl_bbox* bbox){apiData.bbox = bbox;}
    inline 
    void		setNumPl(Xgl_usgn32 npl){
			    apiData.point_data.num_pt_lists = npl;
			}
    inline 
    void		setPtLists(Xgl_pt_list* pl){
			    apiData.point_data.pt_lists = pl;
			}
    inline
    void		setFacetList(Xgl_facet_list*  fl){
			    apiData.facet_data.facet_list = fl;
			}
    inline		
    void		initL0(){
			    levelData[0].initialized = FALSE;
			    currentLevel = 0;
			    lnumSp = 0;
			}

    void		setTotalApiPts(Xgl_usgn32, Xgl_pt_list*);

    //
    // These methods check the initialized flag for level 0 and calculate
    // all of the ptrs/offsets the first time they are called.
    //
    XglLevel*		getLevelData(Xgl_usgn32);
    XglLevel*		getCurrentLevelData();

    //
    // Just get the current level - don't initialize it.
    //
    inline
    XglLevel*		getCurrentLevel() { return(&levelData[currentLevel]); }

    //
    // newLevel increments the value of currentLevel, and optionally copies
    // all the info from the previous level.
    //
    void		newLevel(Xgl_boolean);

    //
    // decrement the current level number
    //
    void		decrementLevel() { currentLevel--; }

    //
    // The process flags indicate which processing steps need to be done
    // (lighting, clipping, etc.) If a flag is 0, then that step is skipped.
    //
    inline
    Xgl_usgn32		getProcessFlags() { return(processFlags); }
    inline
    void		setProcessFlags(Xgl_usgn32 f) { processFlags |= f; }
    inline
    void		unsetProcessFlags(Xgl_usgn32 f) { processFlags &= ~f; }

    //
    // Push/pop operators for saving/restoring level numbers.  This is used
    // by routines that are multiplexed many times and wish to save and
    // restore the context in which they were called.  These operations are
    // nestable up to XGLI_MAX_SAVES times.
    // TODO: "restore" should free any malloc'ed data in the levels that are
    // being popped.
    //
    void		saveLevel();
    void		restoreLevel();

    //
    // The constructor for PrimData just initializes some flags to 0 to
    // indicate that it needs initializing later.  The destructor free's
    // malloc'ed memory.
    //
    XglPrimData();
    ~XglPrimData();

  private:
    Xgli_api_data	apiData;
    Xgl_usgn32		currentLevel;
    XglLevel		levelData[XGLI_MAX_LEVELS];
    Xgl_usgn32		processFlags;
    Xgl_usgn32		lnumSp;
    Xgl_usgn32		savedLnum[XGLI_MAX_SAVES];
    Xgl_boolean		restoreFirst[XGLI_MAX_SAVES];
};


#endif  /* _XGLI_PRIMDATA_H */
