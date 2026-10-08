.data

.code
ALIGN 16

EXTERN JumpBack6 : QWORD
EXTERN MaxExp_Flag : BYTE
EXTERN exp_Flag : BYTE
EXTERN exp_multiplier : QWORD

EXP_Multi PROC
newmemF:
  cmp byte ptr [MaxExp_Flag],0
  jne MaxEXP
  cmp byte ptr [exp_Flag],0
  jne multiplier
  jmp originalcodeF
  
MaxEXP:
  mov rbx,9999999
  add [rsi+00000698h],rbx
  mov ebp,ebx
  mov rcx,[r13+00]
  sub ebp,[rsp+00000088h]
  jmp [JumpBack6]

multiplier:
  imul rbp,[exp_multiplier]
  mov rbx,rbp
  add [rsi+00000698h],rbx
  mov ebp,ebx
  mov rcx,[r13+00]
  sub ebp,[rsp+00000088h]
  jmp [JumpBack6]
  
originalcodeF:
  mov [rsi+00000698h],ebx
  mov ebp,ebx
  mov rcx,[r13+00]
  sub ebp,[rsp+00000088h]
  jmp [JumpBack6]

EXP_Multi ENDP
END