.DATA

.CODE
ALIGN 16

EXTERN moduleAddressA : QWORD
EXTERN JumpBack2 : QWORD

AntiDebug_Patch PROC
    jmp [moduleAddressA]
    jmp [JumpBack2]

AntiDebug_Patch ENDP
END