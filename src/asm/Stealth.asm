.DATA

.CODE
ALIGN 16

EXTERN JumpBack16 : QWORD
EXTERN stealth_Flag : BYTE
EXTERN moduleAddressD : QWORD

Stealth PROC
newmemP:
  cmp byte ptr [stealth_Flag],0
  je originalcodeP
  ;call [moduleAddressD]
  movzx r9d,r12b
  movaps xmm2,xmm12
  mov rdx,rbx
  jmp [JumpBack16]

originalcodeP:
  call [moduleAddressD]
  movzx r9d,r12b
  movaps xmm2,xmm12
  mov rdx,rbx
  jmp [JumpBack16]

Stealth ENDP
END