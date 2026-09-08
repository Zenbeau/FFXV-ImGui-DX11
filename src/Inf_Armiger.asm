.DATA

.CODE
ALIGN 16

EXTERN JumpBack15 : QWORD
EXTERN armiger_Flag : BYTE
EXTERN armiger_Base : QWORD
EXTERN conditionaljumpA : QWORD

InfArmiger PROC
newmemO:
  cmp byte ptr [armiger_Flag],0
  je originalcodeO
  jb conditionA
  movss xmm0,dword ptr [rcx+000057B8h]
  minss xmm0,xmm1
  movss xmm0,dword ptr [rcx+57B8h]    ; puts Armiger cap into xmm0, which then goes into Armiger current value (next instruction)
  mov [armiger_Base],rcx      ; injection copy
  jmp [JumpBack15]

originalcodeO:
  jb conditionA
  movss xmm0,dword ptr [rcx+000057B8h]
  minss xmm0,xmm1
  mov [armiger_Base],rcx      ; injection copy
  jmp [JumpBack15]

conditionA:
  jmp [conditionaljumpA]

InfArmiger ENDP
END