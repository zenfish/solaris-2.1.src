
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)GtCode.h 1.7 92/10/23"

#ifndef _GTCODE
#define _GTCODE

#include "hk_public.h"

// Instruction word definitions for primary opcode

// The instructions are in approximately the same order as found
// in the document: Hawk Instruction Set 1.4


#define XGLI_DLX_OP(OP)   ((unsigned int)(OP) << HK_OP_POS)
#define XGLI_DLX_OP_SO(OP, SUB)   \
      ((OP) << HK_OP_POS) | ((SUB)<<HK_SO_POS)

// Addressing modes: common between
//    Data manipulation instructions
//    Set attribute instructions
//    update lookup table instructions

#define XGLI_DLX_AM_IMMEDIATE   (HK_AM_IMMEDIATE<<HK_AM_POS)
#define XGLI_DLX_AM_ABSOLUTE    (HK_AM_ABSOLUTE<<HK_AM_POS)
#define XGLI_DLX_AM_R2_INDIRECT (HK_AM_R2_INDIRECT<<HK_AM_POS)
#define XGLI_DLX_AM_R3_INDIRECT (HK_AM_R3_INDIRECT<<HK_AM_POS)
#define XGLI_DLX_AM_R4_INDIRECT (HK_AM_R4_INDIRECT<<HK_AM_POS)
#define XGLI_DLX_AM_R5_INDIRECT (HK_AM_R5_INDIRECT<<HK_AM_POS)
#define XGLI_DLX_AM_R6_INDIRECT (HK_AM_R6_INDIRECT<<HK_AM_POS)
#define XGLI_DLX_AM_R7_INDIRECT (HK_AM_R7_INDIRECT<<HK_AM_POS)

// Hawk data manipulation instructions

//     3      2    2 1 1 1 1
//     1      4    1 9 8 6 5              0
//    +--------+--+---+---+----------------+
//    | op     |--|reg|am |       n        |
//    +--------+--+---+---+----------------+

// where:
//    op is the primary opcode
//    reg is the destination register (source for a store instruction).
//    am is the addressing mode (or 2nd register for arithmetic instructions)
//    n is the count or offset for the command


// Destination Register
#define XGLI_DLX_REG_R0 (HK_RISC_R0<<HK_REG_POS)
#define XGLI_DLX_REG_R1 (HK_RISC_R1<<HK_REG_POS)
#define XGLI_DLX_REG_R2 (HK_RISC_R2<<HK_REG_POS)
#define XGLI_DLX_REG_R3 (HK_RISC_R3<<HK_REG_POS)
#define XGLI_DLX_REG_R4 (HK_RISC_R4<<HK_REG_POS)
#define XGLI_DLX_REG_R5 (HK_RISC_R5<<HK_REG_POS)
#define XGLI_DLX_REG_R6 (HK_RISC_R6<<HK_REG_POS)
#define XGLI_DLX_REG_R7 (HK_RISC_R7<<HK_REG_POS)

// Source Register
#define XGLI_DLX_SRC_R0 (HK_RISC_R0<<HK_AM_POS)
#define XGLI_DLX_SRC_R1 (HK_RISC_R1<<HK_AM_POS)
#define XGLI_DLX_SRC_R2 (HK_RISC_R2<<HK_AM_POS)
#define XGLI_DLX_SRC_R3 (HK_RISC_R3<<HK_AM_POS)
#define XGLI_DLX_SRC_R4 (HK_RISC_R4<<HK_AM_POS)
#define XGLI_DLX_SRC_R5 (HK_RISC_R5<<HK_AM_POS)
#define XGLI_DLX_SRC_R6 (HK_RISC_R6<<HK_AM_POS)
#define XGLI_DLX_SRC_R7 (HK_RISC_R7<<HK_AM_POS)

// Data manipulation instructions
#define XGLI_DLX_OP_LD    XGLI_DLX_OP(HK_OP_LD)
#define XGLI_DLX_OP_LDU   XGLI_DLX_OP(HK_OP_LDU)
#define XGLI_DLX_OP_ST    XGLI_DLX_OP(HK_OP_ST)
#define XGLI_DLX_OP_STU   XGLI_DLX_OP(HK_OP_STU)
#define XGLI_DLX_OP_LDSTU XGLI_DLX_OP(HK_OP_LDSTU)
#define XGLI_DLX_OP_MOVE  XGLI_DLX_OP(HK_OP_MOVE)
#define XGLI_DLX_OP_JMPL  XGLI_DLX_OP(HK_OP_JMPL)
#define XGLI_DLX_OP_JMPR  XGLI_DLX_OP(HK_OP_JMPR)
#define XGLI_DLX_OP_BLEG  XGLI_DLX_OP(HK_OP_BLEG)
#define XGLI_DLX_OP_SLEEP XGLI_DLX_OP(HK_OP_SLEEP)

#define XGLI_DLX_OP_WCLR  XGLI_DLX_OP(HK_OP_WINDOW_CLEAR)
#define XGLI_DLX_OP_WBND  XGLI_DLX_OP(HK_OP_WINDOW_BOUNDARY)
#define XGLI_DLX_OP_WAIT  XGLI_DLX_OP(HK_OP_WAIT)
#define XGLI_DLX_OP_FLUSHPIPE  XGLI_DLX_OP(HK_OP_FLUSH_RENDERING_PIPE)
#define XGLI_DLX_OP_NOPD  XGLI_DLX_OP(HK_OP_NOPD)

#define XGLI_DLX_OP_LMT   XGLI_DLX_OP(HK_LOAD_LMT)
#define XGLI_DLX_OP_GMT   XGLI_DLX_OP(HK_LOAD_GMT)

// Hawk geometry instructions

//     3      2 2      1 1
//     1      4 3      6 5                0
//    +--------+--------+----------------+
//    | op     | flags  |  vertex_count  |
//    +--------+--------+----------------+

// where:
//    op is the primary opcode
//    flags is an optional geometry flags parameter
//    vertex_count is the number of vertices that follow


#define XGLI_DLX_OP_POLYLINE       XGLI_DLX_OP(HK_OP_POLYLINE)
#define XGLI_DLX_OP_POLYMARKER     XGLI_DLX_OP(HK_OP_POLYMARKER)
#define XGLI_DLX_OP_TRIANGLE_LIST  XGLI_DLX_OP(HK_OP_TRIANGLE_LIST)
#define XGLI_DLX_OP_POLYEDGE       XGLI_DLX_OP(HK_OP_POLYEDGE)
#define XGLI_DLX_OP_RTEXT          XGLI_DLX_OP(HK_OP_RTEXT)

// Hawk set attribute instructions

//     3   2 2      1 1 1 1
//     1   7 6      9 8 6 5              0
//    +-----+--------+---+----------------+
//    |  op |  attr  |am |     offset     |
//    +-----+--------+---+----------------+

// where:
//    op is the primary opcode (HK_OP_SET_ATTR_*)
//         Note: op is 8 bits normally.
//    attr is the secondary opcode (the attribute to set)
//    am is the addressing mode
//    offset is the offset for register indirect addressing


#define XGLI_DLX_OP_SET_ATTR(attr)  \
    XGLI_DLX_OP(HK_OP_SET_ATTR_I)|XGLI_DLX_AM_IMMEDIATE | attr << HK_ATTR_POS

// Hawk update lookup table instructions

//     3      2 22     1 1 1
//     1      4 32     8 6 5              0
//    +--------+--+---+---+----------------+
//    |  op    |so|---|am |     offset     |
//    +--------+--+---+---+----------------+

// where:
//    op is the primary opcode (HK_OP_UPDATE_LUT)
//    so is the sub-opcode
//    am is the addressing mode
//    offset is the offset for register indirect addressing


#endif // _GTCODE
