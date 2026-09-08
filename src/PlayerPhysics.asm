.DATA

.CODE
ALIGN 16

EXTERN movement_Flag : BYTE
EXTERN JumpBack3 : QWORD
EXTERN physics_Base : QWORD
EXTERN speed1_Freeze : BYTE
EXTERN speed_Value : DWORD

playerPhysics PROC
newmemC:
  cmp byte ptr [movement_Flag],0
  je originalcodeC

  cmp dword ptr [rcx+134h],1
  jne originalcodeC
  mov [physics_Base],rcx

  test rcx,rcx
  jz originalcodeC

  cmp byte ptr [speed1_Freeze],1
  jne originalcodeC
  
  mov eax,[speed_Value]
  mov [rcx+088h],eax
  
originalcodeC:
  movaps xmm3,[rcx+080h]
  movaps xmm1,xmm4
  mulps xmm3,[r8]
  jmp [JumpBack3]

playerPhysics ENDP
END