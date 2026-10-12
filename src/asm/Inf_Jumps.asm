.DATA

.CODE
ALIGN 16

EXTERN JumpBack20 : QWORD
EXTERN jumps_Flag : BYTE
EXTERN movementInputAllowed : BYTE

InfiniteJumps PROC
newmemV:
  cmp byte ptr [movementInputAllowed],0
  je originalcodeV
  cmp byte ptr [jumps_Flag],0
  je originalcodeV
  cmp dword ptr [rdi+3C4h],256
  jne originalcodeV
  mov ax,1000
  
originalcodeV:
  mov [rdi+00000128h],ax
  movzx eax,byte ptr [rdx+2Ah]
  mov [rdi+0000012Ah],al
  jmp [JumpBack20]

InfiniteJumps ENDP
END