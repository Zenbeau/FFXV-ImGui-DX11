.DATA

.CODE
ALIGN 16

EXTERN JumpBack7 : QWORD
EXTERN tech_Flag : BYTE

MaxTech PROC
newmemG:
  cmp byte ptr [tech_Flag],0
  je originalcodeG
  movss xmm0,dword ptr [rcx+000057C4h]
  minss xmm0,xmm1
  movss xmm0,dword ptr [rcx+57C4h]
  movss dword ptr [rcx+000057C0h],xmm0
  jmp [JumpBack7]
    
originalcodeG:
  movss xmm0,dword ptr [rcx+000057C4h]
  minss xmm0,xmm1
  movss dword ptr [rcx+000057C0h],xmm0
  jmp [JumpBack7]

MaxTech ENDP
END