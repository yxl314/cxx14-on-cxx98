.686
.model flat,c
.code
        ALIGN 4
        PUBLIC c __TBB_machine_try_lock_elided
__TBB_machine_try_lock_elided:
        mov ecx, 4[esp]
        xor eax, eax
        mov al, 1
        BYTE 0F2H
        xchg al, byte ptr [ecx]
        xor  al, 1
        ret
.code
        ALIGN 4
        PUBLIC c __TBB_machine_unlock_elided
__TBB_machine_unlock_elided:
        mov ecx, 4[esp]
        BYTE 0F3H
        mov byte ptr [ecx], 0
        ret
.code 
	ALIGN 4
	PUBLIC c __TBB_machine_begin_transaction
__TBB_machine_begin_transaction:
        mov  eax, -1
        BYTE 0C7H
        BYTE 0F8H
        BYTE 000H
        BYTE 000H
        BYTE 000H
        BYTE 000H
        ret
.code 
	ALIGN 4
	PUBLIC c __TBB_machine_end_transaction
__TBB_machine_end_transaction:
        BYTE 00FH
        BYTE 001H
        BYTE 0D5H
        ret
.code 
	ALIGN 4
	PUBLIC c __TBB_machine_transaction_conflict_abort
__TBB_machine_transaction_conflict_abort:
        BYTE 0C6H
        BYTE 0F8H
        BYTE 0FFH
        ret
.code 
        ALIGN 4
	PUBLIC c __TBB_machine_is_in_transaction
__TBB_machine_is_in_transaction:
        xor eax, eax
        BYTE 00FH
        BYTE 001H
        BYTE 0D6H
        JZ   rset
        MOV  al,1
rset:
        RET
end
