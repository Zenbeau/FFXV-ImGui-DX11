.DATA

.CODE
ALIGN 16

EXTERN JumpBack13 : QWORD
EXTERN speed2_Flag : BYTE
EXTERN pCoords : QWORD

getPlayerCoords PROC
newmemM:
  cmp byte ptr [speed2_Flag],0
  je originalcodeM
  cmp dword ptr [rcx+134h],1
  jne originalcodeM
  mov [pCoords],rcx    ;injection copy

originalcodeM:
  addps xmm4,xmm0
  addps xmm4,[rcx+30h]
  movaps [r8],xmm4
  movdqa [rcx+10h],xmm4
  jmp [JumpBack13]

getPlayerCoords ENDP
END