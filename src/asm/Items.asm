.data

.code
ALIGN 16

EXTERN items_Flag : BYTE
EXTERN JumpBack4 : QWORD
EXTERN conditionaljumpF : QWORD

Item_Usage PROC
newmemD:
  cmp byte ptr [items_Flag],0
  je originalcodeD
  ;mov [rsi+04],ecx
  mov ebx,eax
  test eax,eax
  jle conditionF
  mov r8b,01
  mov edx,edi  
  jmp [JumpBack4]

originalcodeD:
  mov [rsi+04],ecx
  mov ebx,eax
  test eax,eax
  jle conditionF
  mov r8b,01
  mov edx,edi  
  jmp [JumpBack4]

conditionF:
  jmp [conditionaljumpF]

Item_Usage ENDP
END