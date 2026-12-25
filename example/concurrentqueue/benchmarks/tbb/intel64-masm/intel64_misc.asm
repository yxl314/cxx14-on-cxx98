.code
	ALIGN 8
	PUBLIC __TBB_get_cpu_ctl_env
__TBB_get_cpu_ctl_env:
    stmxcsr [rcx]
    fstcw   [rcx+4]
	ret
.code
	ALIGN 8
	PUBLIC __TBB_set_cpu_ctl_env
__TBB_set_cpu_ctl_env:
    ldmxcsr [rcx]
    fldcw   [rcx+4]
	ret
end
