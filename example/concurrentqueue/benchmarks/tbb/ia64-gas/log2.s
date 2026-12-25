	.section .text
	.align 16
	.proc  __TBB_machine_lg#
	.global __TBB_machine_lg#
__TBB_machine_lg:
        shr r16=r32,1
;;
        shr r17=r32,2
	or r32=r32,r16
;;
	shr r16=r32,3
	or r32=r32,r17
;;
	shr r17=r32,5
	or r32=r32,r16
;;
	shr r16=r32,8
	or r32=r32,r17
;;
	shr r17=r32,13
	or r32=r32,r16
;;
	shr r16=r32,21
	or r32=r32,r17
;;
	shr r17=r32,34  
	or r32=r32,r16
;;
	shr r16=r32,55
	or r32=r32,r17
;;
	or r32=r32,r16
;;
	popcnt r8=r32
;;
	add r8=-1,r8
   	br.ret.sptk.many b0	
	.endp __TBB_machine_lg#
