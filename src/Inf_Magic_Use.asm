.DATA

.CODE
ALIGN 16

EXTERN JumpBack9 : QWORD
EXTERN magic_Flag : BYTE

InfMagicUse PROC
newmemI:
  cmp byte ptr [magic_Flag],0
  je originalcodeI
  mov [rdi+28h],eax
  mov eax,[rsp+38h]
  mov [rdi+2Ch],eax
  mov ebx,99
  mov [rdi+04],ebx  ;magic use
  mov esi,ebx
  jmp [JumpBack9]
   
originalcodeI:
  mov [rdi+28h],eax
  mov eax,[rsp+38h]
  mov [rdi+2Ch],eax
  mov [rdi+04],ebx
  mov esi,ebx
  jmp [JumpBack9]

InfMagicUse ENDP
END