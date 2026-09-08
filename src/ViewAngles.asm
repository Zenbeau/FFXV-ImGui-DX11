.DATA

.CODE
ALIGN 16

EXTERN moduleBase : QWORD
EXTERN JumpBack12 : QWORD
EXTERN speed2_Flag : BYTE
EXTERN viewAngles : QWORD

getViewAngles PROC
newmemL:
  cmp byte ptr [speed2_Flag],0
  je originalcodeL
  mov [viewAngles],rcx    ;injection copy. rcx+0 is yaw.
   
originalcodeL:
  ; Original code:mulss xmm0,[ffxv_s.exe+3085B80]
  push rax
  mov rax,[moduleBase]
  mulss xmm0,dword ptr [rax + 3085B80h]
  pop rax
  subss xmm3,xmm0
  movss dword ptr [rcx+04],xmm3
  jmp [JumpBack12]

getViewAngles ENDP
END