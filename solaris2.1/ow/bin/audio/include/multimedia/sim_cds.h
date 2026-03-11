/*	@(#)sim_cds.h 2.4 89/05/16 SMI	*/
/* Copyright (c) 1988 by Sun Microsystems, Inc. */

/*
 * CD/I Simulator Hardware descriptions
 */

/* CDS_VER must be defined to be the board design rev level */
typedef struct {
	unsigned int
		dfifo	:32,		/* 0 */
			:32,		/* 4 */
			:32,		/* 8 */
			:32,		/* c */
		sfifo	:32,		/* 10 */
			:32,		/* 14 */
		qfifo	:32,		/* 18 */
			:32,		/* 1c */
			:32;		/* 20 */
	union {
		unsigned long
			reg;		/* 24 */
		struct {
			unsigned int
				sw_reset:1,			/* 31 */
				kmode:1,			/* 30 */
				status_sel:1,			/* 29 */
				cr_valid:1,			/* 28 */

				idle_data:1,			/* 27 */
				not_mute:1,			/* 26 */
				not_attenuate:1,		/* 25 */
				frequency:2,			/* 24-23 */
#define					FREQ_44_1	0
#define					FREQ_32_0	1
#define					FREQ_37_8	2
#define					FREQ_48_0	3
				input_port:2,			/* 22-21 */
#define					IN_RCA_LEFT	0
#define					IN_RCA_RIGHT	1
#define					IN_OPTICAL_LEFT	2
#define					IN_OPTICAL_RIGHT 3
#define					IN_LOOPBACK	4	/* done in SW */
				bypass_enable:1,		/* 20 */
				bypass_input_select:2,		/* 19-18 */
					/* Same as IN_... */

				di_enable_data:1,		/* 17 */
				di_enable_sub:1,		/* 16 */

				di_mono_mode:1,			/* 15 */
				di_intr_enable:1,		/* 14 */
				clear_overrun_on_subcodes_in:1,	/* 13 */
				clear_overrun_on_data_in:1,	/* 12 */

				do_enable_data:1,		/* 11 */
				do_enable_sub:1,		/* 10 */
				do_mono_mode:1,			/* 9 */
				do_intr_enable:1,		/* 8 */

				do_clear_underrun:1,		/* 7 */
				do_clear_sub_underrun:1,	/* 6 */
				do_clear_q_underrun:1,		/* 5 */
				loopback_test:1,		/* 4 */

				crc_error:1,			/* 3 */
				subout_select:1,		/* 2 */
#define					SUBOUT_Q_FIFO	0
#define					SUBOUT_SC_FIFO	1
				:2;				/* 1, 0 */
		} field;
	}	creg;				/* 24 */

	unsigned int
		:32;		/* 28 */

	union {
		unsigned long
			reg;
		struct {
			unsigned int
			/* GENERAL SIGNALS */
				do_intr:1,		/* 31 */
				di_intr:1,		/* 30 */
				di_status:2,		/* 29-28 */
					/* If creg.field.status_sel == 0 */
#define					DIS0_NOCOPY_CD		0
#define					DIS0_NOCOPY_DAT		3
					/* If creg.field.status_sel == 1 */
#define					DIS1_LOCKED_44_1	0
#define					DIS1_LOCKED_48_0	1
#define					DIS1_LOCKED_32_0	3
				di_deemphasis:1,	/* 27 */
				/* NB:	di_error is not latched,
				 *	therefore, it is worthless.
				 */
				di_error:1,		/* 26 */
			/* DIGITAL IN DATA */
				data_out_ready:1,	/* 25 */
				di_afe_data:1,		/* 24 */
				di_hf_data:1,		/* 24 */
				overrun_data:1,		/* 22 */
			/* DIGITAL IN SUBCODES */
				sub_output_ready:1,	/* 21 */
				di_afe_sub:1,		/* 20 */
				di_hf_sub:1,		/* 19 */
				overrun_sub:1,		/* 18 */
			/* DIGITAL OUT DATA */
				data_ir:1,		/* 17 */
				do_afe_data:1,		/* 16 */
				do_hf_data:1,		/* 15 */
				underrun_data:1,	/* 14 */
			/* DIGITAL OUT  Q SUBCODES */
				q_ir:1,			/* 13 */
				do_afe_q:1,		/* 12 */
				do_hf_q:1,		/* 11 */
				underrun_q:1,		/* 10 */
			/* DIGITAL OUT SUBCODES */
				sub_ir:1,		/* 9 */
				do_afe_sub:1,		/* 8 */
				do_hf_sub:1,		/* 7 */
				underrun_sub:1,		/* 6 */
				:6;
		} read;
		struct {
			unsigned int
			/* GENERAL SIGNALS */
				:1,			/* 31 */
				:1,			/* 30 */
				:2,			/* 29-28 */
				:1,			/* 27 */
				:1,			/* 26 */
				in:4,			/* 25-22 IN DATA */
				sub_in:4,		/* 21-18 IN SUBCODES */
				out:4,			/* 17-14 OUT DATA */
				q_out:4,		/* 13-10 OUT Q S.C. */
				sub_out:4,		/* 9-6 OUT S.C. */
				:6;
		} fifo;
		struct {
			unsigned int
				:31,			/* 31-1 */
				unix_interrupt:1;	/* 0 */
		} write;
	} sreg;			/* 2c */
		unsigned int
				:32,	/* 30 */
				:32,	/* 34 */
				:32;	/* 38 */
	union {
		unsigned long
			reg;	/* 3c */
		struct {
			unsigned int
				level:3,	/* 31-29 */
				vector:8,	/* 28-21 */
				:21;		/* 20-0 */
		} field;
	} ivreg;	/* 3c */
} cds_regs_t;

#define bit(x)	(1 << (x))
