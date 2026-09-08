.data

.code
ALIGN 16

EXTERN choc_Flag : BYTE
EXTERN JumpBack1 : QWORD
EXTERN choc_Base : QWORD
EXTERN choc_Freeze : BYTE
EXTERN val_Stamina : DWORD
EXTERN val_Trot : DWORD
EXTERN val_Sprint : DWORD
EXTERN val_Jump : DWORD

Chocobo_Base PROC
newmemB:
  cmp byte ptr [choc_Flag],0
  je originalcodeB
  
  mov [choc_Base],rbx    ;injection copy
  
  test rbx,rbx
  jz originalcodeB

  cmp byte ptr [choc_Freeze],1
  jne originalcodeB
  
  mov eax,[val_Stamina]
  mov [rbx+0CCh],eax
  
  mov eax,[val_Trot]
  mov [rbx+2Ch],eax

  mov eax,[val_Sprint]
  mov [rbx+30h],eax

  mov eax,[val_Jump]
  mov [rbx+40h],eax

originalcodeB:
  movss xmm7, dword ptr [rbx+000000CCh]
  movss xmm1, dword ptr [rdi+00000248h]
  jmp [JumpBack1]

Chocobo_Base ENDP
END