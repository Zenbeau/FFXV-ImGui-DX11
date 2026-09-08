.DATA
easyFish_Val dd 0.0f

.CODE
ALIGN 16

EXTERN JumpBack19 : QWORD
EXTERN easyFish_Flag : BYTE
EXTERN conditionaljumpE : QWORD

EasyFishing PROC
newmemU:
  pushf
  cmp byte ptr [easyFish_Flag],0
  je originalcodeU
  popf
  jna conditionE
  movss xmm0,dword ptr [rax+00000398h]
  minss xmm0,xmm1
  movss xmm0,[easyFish_Val]
  jmp [JumpBack19]

originalcodeU:
  popf
  jna conditionE
  movss xmm0,dword ptr [rax+00000398h]
  minss xmm0,xmm1
  jmp [JumpBack19]

conditionE:
  jmp [conditionaljumpE]

EasyFishing ENDP
END