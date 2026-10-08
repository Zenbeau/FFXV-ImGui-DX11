.DATA

.CODE
ALIGN 16

EXTERN JumpBack11 : QWORD
EXTERN fuel_Flag : BYTE
EXTERN fuel : DWORD

InfFuel PROC
newmemK:
  cmp byte ptr [fuel_Flag],0
  je originalcodeK
  subss xmm1,xmm6
  maxss xmm1,xmm0
  movss xmm1,[fuel]
  movss dword ptr [rbx+04],xmm1
  mov rcx,rbx
  jmp [JumpBack11]
   
originalcodeK:
  subss xmm1,xmm6
  maxss xmm1,xmm0
  movss dword ptr [rbx+04],xmm1
  mov rcx,rbx
  jmp [JumpBack11]

InfFuel ENDP
END