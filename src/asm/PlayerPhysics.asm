.DATA

.CODE
ALIGN 16

EXTERN movement_Flag : BYTE
EXTERN JumpBack3 : QWORD
EXTERN physics_Base : QWORD
EXTERN speed1_Freeze : BYTE
EXTERN speed_Value : DWORD
EXTERN movementInputAllowed : BYTE
EXTERN speed1OverrideBase : QWORD
EXTERN speed1OriginalValue : DWORD
EXTERN speed1AppliedValue : DWORD

playerPhysics PROC
newmemC:
  push rax
  cmp dword ptr [rcx+134h],1
  jne restoreRaxC
  cmp byte ptr [movement_Flag],0
  je restoreOverrideC
  mov [physics_Base],rcx
  cmp byte ptr [movementInputAllowed],0
  je restoreOverrideC
  cmp byte ptr [speed1_Freeze],1
  jne restoreOverrideC
  cmp qword ptr [speed1OverrideBase],rcx
  je applyOverrideC
  mov eax,[rcx+088h]
  mov [speed1OriginalValue],eax
  mov [speed1OverrideBase],rcx
applyOverrideC:
  mov eax,[speed_Value]
  mov [speed1AppliedValue],eax
  mov [rcx+088h],eax
  jmp restoreRaxC
restoreOverrideC:
  cmp qword ptr [speed1OverrideBase],rcx
  jne restoreRaxC
  mov eax,[speed1AppliedValue]
  cmp dword ptr [rcx+088h],eax
  jne clearOverrideC
  mov eax,[speed1OriginalValue]
  mov [rcx+088h],eax
clearOverrideC:
  mov qword ptr [speed1OverrideBase],0
restoreRaxC:
  pop rax
  
originalcodeC:
  movaps xmm3,[rcx+080h]
  movaps xmm1,xmm4
  mulps xmm3,[r8]
  jmp [JumpBack3]

playerPhysics ENDP
END