.DATA

.CODE
ALIGN 16

EXTERN JumpBack17_2 : QWORD
EXTERN summons_Flag : BYTE
EXTERN summonID : QWORD

Summons3 PROC     ;Invoke Specific Summon
newmemS:
  cmp byte ptr [summons_Flag],0
  je originalcodeS
  mov edx,dword ptr [summonID]
  cmp dword ptr [rcx+64h],00
  mov edi,edx
  mov rbx,rcx
  mov byte ptr [rcx+3C0h],00
  jmp [JumpBack17_2]

originalcodeS:
  cmp dword ptr [rcx+64h],00
  mov edi,edx
  mov rbx,rcx
  mov byte ptr [rcx+000003C0h],00
  jmp [JumpBack17_2]

Summons3 ENDP
END