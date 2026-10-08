.DATA

.CODE
ALIGN 16

EXTERN JumpBack17_0 : QWORD
EXTERN summons_Flag : BYTE
EXTERN conditionaljumpB : QWORD

Summons1 PROC     ;Instant Summons
newmemQ:
  cmp byte ptr [summons_Flag],0
  je originalcodeQ
  subss xmm1,xmm0
  comiss xmm1,xmm6
  movss dword ptr [rbx+20h],xmm1
  ;jae conditionB
  jmp [JumpBack17_0]

originalcodeQ:
  subss xmm1,xmm0
  comiss xmm1,xmm6
  movss dword ptr [rbx+20h],xmm1
  jae conditionB
  jmp [JumpBack17_0]

conditionB:
  jmp [conditionaljumpB]

Summons1 ENDP
END