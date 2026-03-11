/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)genassym.c	1.59	92/09/22 SMI"

#ifndef	_GENASSYM
#define	_GENASSYM
#endif

#define	SIZES	1

#include <sys/param.h>
#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/avintr.h>
#include <sys/cpuvar.h>
#include <sys/proc.h>
#include <sys/pte.h>
#include <sys/vmmeter.h>
#include <sys/dditypes.h>
#include <sys/devops.h>
#include <sys/ddi_impldefs.h>

#include <vm/as.h>
#include <vm/hat_srmmu.h>

#include <sys/stream.h>
#include <sys/strsubr.h>

#include <sys/file.h>

/*
 * Hopefully the structure of this file should be fairly
 * easy to figure out.  Basically if you want the offset
 * into a structure use DEFOFF.  If you have a pointer to
 * a structure use DEFOFFP instead.  And DEFSIZ is for
 * the size of a structure.  If you need to add something
 * look at the existing code and it should be obvious.
 */


/*
 * Given a structure or pointer to a structure "type" calculate
 * the offset of "field."
 */

#define	OFFSET(type, field)	((int)(&((type *)0)->field))
#define	OFFSETP(type, field)	((int)(&((type)0)->field))

/*
 * The macros to do the printf, uses the above macros.  "defname"
 * is how you want the constant to appear in an assembly file.
 * "type" and "field" are the structure type (or pointer to) and
 * a field of the structure.
 */

#ifdef __STDC__

/*
 * For ANSI C we don't quote macro arguments, but instead
 * use the new nifty #arg feature.
 */

#define	DEFSIZ(defname, type) \
	printf("#define\t%s 0x%x\n", #defname, sizeof (type));

#define	DEFOFF(defname, type, field) \
	printf("#define\t%s 0x%x\n", #defname, OFFSET(type, field));

#define	DEFOFFP(defname, type, field) \
	printf("#define\t%s 0x%x\n", #defname, OFFSETP(type, field));

#else	/* __STDC__ */

#define	DEFSIZ(defname, type) \
	printf("#define\t%s 0x%x\n", "defname", sizeof (type));

#define	DEFOFF(defname, type, field) \
	printf("#define\t%s 0x%x\n", "defname", OFFSET(type, field));

#define	DEFOFFP(defname, type, field) \
	printf("#define\t%s 0x%x\n", "defname", OFFSETP(type, field));

#endif	/* __STDC__ */


main()
{
	DEFSIZ(AUTOVECSIZE, struct autovec);
	DEFOFF(AV_INTARG, struct autovec, av_intarg);
	DEFOFF(AV_MUTEX, struct autovec, av_mutex);
	DEFOFF(AV_VECTOR, struct autovec, av_vector);

	DEFOFF(A_HAT, struct as, a_hat);

	DEFOFF(CPU_BASE_SPL,		struct cpu, cpu_base_spl);
	DEFOFF(CPU_FLAGS,		struct cpu, cpu_flags);
	DEFOFF(CPU_FPU,			struct cpu, cpu_fpu);
	DEFOFF(CPU_ID,			struct cpu, cpu_id);
	DEFOFF(CPU_IDLE_THREAD,		struct cpu, cpu_idle_thread);
	DEFOFF(CPU_INTR_ACTV,		struct cpu, cpu_intr_actv);
	DEFOFF(CPU_INTR_STACK,		struct cpu, cpu_intr_stack);
	DEFOFF(CPU_INTR_THREAD,		struct cpu, cpu_intr_thread);
	DEFOFF(CPU_LWP,			struct cpu, cpu_lwp);
	DEFOFF(CPU_ON_INTR,		struct cpu, cpu_on_intr);
	DEFOFF(CPU_THREAD,		struct cpu, cpu_thread);
	DEFOFF(CPU_STATS,		struct cpu, cpu_stat);
	DEFOFF(CPU_SYSINFO_INTR,	struct cpu, cpu_stat.cpu_sysinfo.intr);
	DEFOFF(CPU_KPRUNRUN,		struct cpu, cpu_kprunrun);
	DEFOFF(CPU_SYNCFLT_STATUS,	struct cpu, cpu_m.syncflt_status);
	DEFOFF(CPU_SYNCFLT_ADDR,	struct cpu, cpu_m.syncflt_addr);
	DEFOFF(CPU_PROFILING,	struct cpu, cpu_profiling);

	DEFOFF(CPU_TRACE,		struct cpu, cpu_trace);
	DEFOFF(CPU_TRACE_START,		struct cpu, cpu_trace.tbuf_start);
	DEFOFF(CPU_TRACE_END,		struct cpu, cpu_trace.tbuf_end);
	DEFOFF(CPU_TRACE_WRAP,		struct cpu, cpu_trace.tbuf_wrap);
	DEFOFF(CPU_TRACE_HEAD,		struct cpu, cpu_trace.tbuf_head);
	DEFOFF(CPU_TRACE_TAIL,		struct cpu, cpu_trace.tbuf_tail);
	DEFOFF(CPU_TRACE_REAL_MAP,	struct cpu, cpu_trace.real_event_map);
	DEFOFF(CPU_TRACE_EVENT_MAP,	struct cpu, cpu_trace.event_map);
	DEFOFF(CPU_TRACE_HRTIME,	struct cpu, cpu_trace.last_hrtime_lo32);

	DEFSIZ(TRACE_KTHREAD_ID_SIZE,	struct vt_kthread_id);
	DEFOFF(TRACE_KTHREAD_ID_HEAD,	struct vt_kthread_id, head);
	DEFOFF(TRACE_KTHREAD_ID_TID,	struct vt_kthread_id, tid);
	DEFOFF(TRACE_KTHREAD_ID_PID,	struct vt_kthread_id, pid);

	DEFSIZ(TRACE_ETIME_SIZE,	struct vt_elapsed_time);
	DEFOFF(TRACE_ETIME_HEAD,	struct vt_elapsed_time, head);
	DEFOFF(TRACE_ETIME_TIME,	struct vt_elapsed_time, time);

	DEFOFF(KERNEL_HIGHPC,	struct kern_profiling,	kernel_highpc);
	DEFOFF(KERNEL_LOWPC,	struct kern_profiling,	kernel_lowpc);
	DEFOFF(KERNEL_TEXTSIZE,	struct kern_profiling,	kernel_textsize);
	DEFOFF(MODULE_HIGHPC,	struct kern_profiling,	module_highpc);
	DEFOFF(MODULE_LOWPC,	struct kern_profiling,	module_lowpc);
	DEFOFF(MODULE_TEXTSIZE,	struct kern_profiling,	module_textsize);
	DEFOFF(PROFILING,	struct kern_profiling,	profiling);
	DEFOFF(PROF_FROMS,	struct kern_profiling,	froms);
	DEFOFF(PROF_KCOUNT,	struct kern_profiling,	kcount);
	DEFOFF(PROF_LOCK,	struct kern_profiling,	profiling_lock);
	DEFOFF(PROF_TOLIMIT,	struct kern_profiling,	tolimit);
	DEFOFF(PROF_TOS,	struct kern_profiling,	tos);
	DEFOFF(PROFILE_REG0,	struct kern_profiling,  reg0);

	DEFOFF(C_NUM, struct ctx, c_num);

	DEFOFF(DEVI_DEV_OPS,	struct dev_info, devi_ops);
	DEFOFF(DEVI_BUS_OPS,	struct dev_ops, devo_bus_ops);
	DEFOFF(OPS_MAP,		struct bus_ops, bus_dma_map);
	DEFOFF(OPS_MCTL,	struct bus_ops, bus_dma_ctl);
	DEFOFF(OPS_CTL,		struct bus_ops, bus_ctl);

	DEFOFF(FPU_FSR, struct fpu, fpu_fsr);

	printf("#define\tFREE_THREAD 0x%x\n", TS_FREE);

	DEFSIZ(KL1PT_SIZE, union ptpe);
	DEFSIZ(KL2PT_SIZE, union ptpe);

	/*
	 * locore.s uses N_NKL2PTS rather than NKL2PTS
	 * see sun4d/sys/machparam.h
	 */
	printf("#define\t%s\n",
		"N_NKL2PTS ((0xFFFFFFFF - KERNELBASE + 1) / L2PTSIZE)");

	DEFOFFP(LWP_AR0,	klwp_id_t, lwp_ar0);
	DEFOFFP(LWP_AST,	klwp_id_t, lwp_ast);
	DEFOFFP(LWP_STATE,	klwp_id_t, lwp_state);
	DEFOFFP(LWP_THREAD,	klwp_id_t, lwp_thread);
	DEFOFFP(LWP_ACCT_USER,	klwp_id_t, lwp_mstate.ms_acct[LMS_USER]);
	DEFOFFP(LWP_MS_PREV,	klwp_id_t, lwp_mstate.ms_prev);
	DEFOFFP(LWP_ACCT_SYSTEM, klwp_id_t, lwp_mstate.ms_acct[LMS_SYSTEM]);
	DEFOFFP(LWP_STATE_START, klwp_id_t, lwp_mstate.ms_state_start);

	printf("#define\tLWP_SYS 0x%x\n", LWP_SYS);
	printf("#define\tLWP_USER 0x%x\n", LWP_USER);

	DEFOFF(L_PC, label_t, val[0]);
	DEFOFF(L_SP, label_t, val[1]);

	printf("#define\tONPROC_THREAD 0x%x\n", TS_ONPROC);

	DEFOFFP(PCB_FLAGS,	klwp_id_t, lwp_pcb.pcb_flags);
	DEFOFFP(PCB_FPU_FSR,	klwp_id_t, lwp_pcb.pcb_fpu.fpu_fsr);
	DEFOFFP(PCB_FPU_Q,	klwp_id_t, lwp_pcb.pcb_fpu_q[0]);
	DEFOFFP(PCB_FPU_QCNT,	klwp_id_t, lwp_pcb.pcb_fpu.fpu_qcnt);
	DEFOFFP(PCB_SPBUF,	klwp_id_t, lwp_pcb.pcb_spbuf[0]);
	DEFOFFP(PCB_UWM,	klwp_id_t, lwp_pcb.pcb_uwm);
	DEFOFFP(PCB_WBCNT,	klwp_id_t, lwp_pcb.pcb_wbcnt);
	DEFOFFP(PCB_WBUF,	klwp_id_t, lwp_pcb.pcb_wbuf[0]);

	printf("#define\tPSR_PIL_BIT %d\n", bit(PSR_PIL));

	DEFOFF(M_LOCK,		struct adaptive_mutex, m_lock);
	DEFOFF(M_TYPE,		struct adaptive_mutex, m_type);
	DEFOFF(M_WAITERS,	struct adaptive_mutex, m_waiters);
	DEFOFF(M_SPINLOCK,	struct spin_mutex, m_spinlock);
	DEFOFF(M_OWNER,		struct adaptive_mutex2, m_owner_lock);

	DEFSIZ(USER_SIZE, struct user);
	DEFOFF(U_COMM,		struct user, u_comm[0]); /* process name */

	DEFSIZ(PROC_SIZE, struct proc);
	DEFOFF(P_AS,		struct proc, p_as);
	DEFOFF(P_FLAG,		struct proc, p_flag);
	DEFOFF(P_PIDP,		struct proc, p_pidp);
	DEFOFF(P_USER,		struct proc, p_user);

	DEFOFF(PID_PIDID,	struct pid, pid_id);

	DEFSIZ(REGSIZE, struct regs);
	printf("#define\tSLOAD 0x%x\n", SLOAD);
	printf("#define\tS_READ 0x%x\n", (int)S_READ);
	printf("#define\tS_WRITE 0x%x\n", (int)S_WRITE);
	printf("#define\tS_OTHER 0x%x\n", (int)S_OTHER);
	printf("#define\tT0STKSZ 0x%x\n", DEFAULTSTKSZ);
	printf("#define\tTS_ZOMB 0x%x\n", TS_ZOMB);

	DEFOFF(SRMMU_HAT, struct hat, hat_data[0]);
	DEFOFF(SRMMU_CTX, struct srmmu, srmmu_ctx);
	DEFOFF(SRMMU_CPUSRAN, struct srmmu, srmmu_cpusran);

	DEFSIZ(THREAD_SIZE, kthread_t);
	DEFOFFP(T_CPU,		kthread_id_t, t_cpu);
	DEFOFFP(T_CTX,		kthread_id_t, t_ctx);
	DEFOFFP(T_DISPSKIP,	kthread_id_t, t_dispskip);
	DEFOFFP(T_DONTSWAP,	kthread_id_t, t_dontswap);
	DEFOFFP(T_FLAGS,	kthread_id_t, t_flag);
	DEFOFFP(T_INTR,		kthread_id_t, t_intr);
	DEFOFFP(T_LINK,		kthread_id_t, t_link);
	DEFOFFP(T_LOCK,		kthread_id_t, t_lock);
	DEFOFFP(T_LOFAULT,	kthread_id_t, t_lofault);
	DEFOFFP(T_LWP,		kthread_id_t, t_lwp);
	DEFOFFP(T_MMUCTX,	kthread_id_t, t_mmuctx);
	DEFOFFP(T_MSTATE,	kthread_id_t, t_mstate);
	DEFOFFP(T_ONFAULT,	kthread_id_t, t_onfault);
	DEFOFFP(T_PC,		kthread_id_t, t_pcb.val[0]);
	DEFOFFP(T_PRI,		kthread_id_t, t_pri);
	DEFOFFP(T_PROCP,	kthread_id_t, t_procp);
	DEFOFFP(T_SP,		kthread_id_t, t_pcb.val[1]);
	DEFOFFP(T_STACK,	kthread_id_t, t_stk);
	DEFOFFP(T_STATE,	kthread_id_t, t_state);
	DEFOFFP(T_TID,		kthread_id_t, t_tid);

	/*
	 * The assembler files that need these should just include
	 * the header files in which they are defined, however
	 * those header files aren't ready to be included in
	 * assembler files (no #ifndef _ASM around C stuff).
	 */
	printf("#define\tCPU_EXISTS 0x%x\n", CPU_EXISTS);
	printf("#define\tT_INTR_THREAD %d\n", T_INTR_THREAD);

	DEFOFF(SD_LOCK,		struct stdata, sd_lock);
	DEFOFF(Q_FLAG,		queue_t, q_flag);
	DEFOFF(Q_NEXT,		queue_t, q_next);
	DEFOFF(Q_STREAM,	queue_t, q_stream);
	DEFOFF(Q_SYNCQ,		queue_t, q_syncq);
	DEFOFF(Q_QINFO,		queue_t, q_qinfo);
	DEFOFF(QI_PUTP,		struct qinit, qi_putp);
	DEFOFF(SQ_FLAGS,	syncq_t, sq_flags);
	DEFOFF(SQ_COUNT,	syncq_t, sq_count);
	DEFOFF(SQ_LOCK,		syncq_t, sq_lock);
	DEFOFF(SQ_WAIT,		syncq_t, sq_wait);
	DEFOFF(SQ_SAVE,		syncq_t, sq_save);

	printf("#define\tQUNSAFE 0x%x\n", QUNSAFE);

	printf("#define\tSQ_EXCL 0x%x\n", SQ_EXCL);
	printf("#define\tSQ_BLOCKED 0x%x\n", SQ_BLOCKED);
	printf("#define\tSQ_FROZEN 0x%x\n", SQ_FROZEN);
	printf("#define\tSQ_WRITER 0x%x\n", SQ_WRITER);
	printf("#define\tSQ_QUEUED 0x%x\n", SQ_QUEUED);
	printf("#define\tSQ_WANTWAKEUP 0x%x\n", SQ_WANTWAKEUP);
	printf("#define\tSQ_HOT 0x%x\n", SQ_HOT);
	printf("#define\tSQ_UNSAFE 0x%x\n", SQ_UNSAFE);
	printf("#define\tSQ_TYPEMASK 0x%x\n", SQ_TYPEMASK);
	printf("#define\tSQ_GOAWAY 0x%x\n", SQ_GOAWAY);
	printf("#define\tSQ_STAYAWAY 0x%x\n", SQ_STAYAWAY);

	printf("#define\tFKIOCTL\t0x%x\n", FKIOCTL);

/*
 * Gross hack... Although genassym is a user program and hence exit has one
 * parameter, it is compiled with the kernel headers and the _KERNEL define
 * so ANSI-C thinks it should have two!
 */
	exit(0, 0);
}

bit(mask)
	register long mask;
{
	register int i;

	for (i = 0; i < sizeof (int) * NBBY; i++) {
		if (mask & 1)
			return (i);
		mask >>= 1;
	}
}
