.DATA

.CODE
ALIGN 16

EXTERN JumpBack8 : QWORD
EXTERN elements_Flag : BYTE
EXTERN element : DWORD

InfElements PROC
newmemH:
  cmp byte ptr [elements_Flag],0
  je originalcodeH
  movss xmm6,[element]
   
originalcodeH:
  movss dword ptr [rbx+rsi*4+00005770h],xmm6
  subss xmm6,xmm1
  lea rcx,[rbx+00005E78h]
  jmp [JumpBack8]

InfElements ENDP
END