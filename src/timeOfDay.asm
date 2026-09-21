.DATA

.CODE
ALIGN 16

EXTERN JumpBack21 : QWORD
EXTERN time_Flag : BYTE
EXTERN conditionaljumpG : QWORD
EXTERN time_Base : QWORD

TimeOfDay PROC
newmemW:
  pushf
  cmp byte ptr [time_Flag],0
  je originalcodeW
  popf
  cvttss2si rax,xmm0
  mov [rbx+20h],rax
  jne conditionG
  mov [time_Base],rbx
  add [rbx],rax
  jmp [JumpBack21]
  
originalcodeW:
  popf
  cvttss2si rax,xmm0
  mov [rbx+20h],rax
  jne conditionG
  add [rbx],rax
  jmp [JumpBack21]

conditionG:
  jmp [conditionaljumpG]

TimeOfDay ENDP
END
