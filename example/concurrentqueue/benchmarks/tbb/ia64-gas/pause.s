	.section .text
	.align 16
	.proc  __TBB_machine_pause#
	.global __TBB_machine_pause#
count = r32
__TBB_machine_pause:
        hint.m 0
	add count=-1,count
;;
	cmp.eq p6,p7=0,count
(p7)	br.cond.dpnt __TBB_machine_pause
(p6)   	br.ret.sptk.many b0	
	.endp __TBB_machine_pause#
