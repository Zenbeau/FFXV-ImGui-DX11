.DATA

.CODE
ALIGN 16

EXTERN JumpBack18 : QWORD
EXTERN fld_Flag : BYTE
EXTERN conditionaljumpD : QWORD

InfFishingLineDurability PROC
newmemT:
  pushf
  cmp byte ptr [fld_Flag],0
  je originalcodeT
  popf
  jna conditionD
  movss xmm0,dword ptr [rbx+000000F0h]
  minss xmm0,xmm1
  movss xmm0,dword ptr [rbx+0F0h]
  jmp [JumpBack18]

originalcodeT:
  popf
  jna conditionD
  movss xmm0,dword ptr [rbx+000000F0h]
  minss xmm0,xmm1
  jmp [JumpBack18]

conditionD:
  jmp [conditionaljumpD]

InfFishingLineDurability ENDP
END