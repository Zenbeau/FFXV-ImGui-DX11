.DATA
float_Val dd 10000.0f

.CODE
ALIGN 16

EXTERN JumpBack17_1 : QWORD
EXTERN summons_Flag : BYTE
EXTERN conditionaljumpC : QWORD
EXTERN moduleAddressE : QWORD

Summons2 PROC     ;Ignore Summons Limit
newmemR:
  cmp byte ptr [summons_Flag],0
  je originalcodeR
  comiss xmm6,dword ptr [rbx+2Ch]
  movss xmm0,[float_Val]
  movss dword ptr [rbx+2Ch],xmm0
  jb conditionC
  mov rcx,rbx
  call [moduleAddressE]
  jmp [JumpBack17_1]

originalcodeR:
  comiss xmm6,dword ptr [rbx+2Ch]
  jb conditionC
  mov rcx,rbx
  call [moduleAddressE]
  jmp [JumpBack17_1]

conditionC:
  jmp [conditionaljumpC]

Summons2 ENDP
END