.DATA

.CODE
ALIGN 16

EXTERN JumpBack21 : QWORD
EXTERN time_Flag : BYTE
EXTERN conditionaljumpG : QWORD
EXTERN time_Base : QWORD
EXTERN ProcessMonsterSpawnOnGameThread : PROC

TimeOfDay PROC
newmemW:
  pushfq
  push rax
  push rcx
  push rdx
  push r8
  push r9
  push r10
  push r11
  sub rsp,80h
  movdqu xmmword ptr [rsp+20h],xmm0
  movdqu xmmword ptr [rsp+30h],xmm1
  movdqu xmmword ptr [rsp+40h],xmm2
  movdqu xmmword ptr [rsp+50h],xmm3
  movdqu xmmword ptr [rsp+60h],xmm4
  movdqu xmmword ptr [rsp+70h],xmm5
  call ProcessMonsterSpawnOnGameThread
  movdqu xmm0,xmmword ptr [rsp+20h]
  movdqu xmm1,xmmword ptr [rsp+30h]
  movdqu xmm2,xmmword ptr [rsp+40h]
  movdqu xmm3,xmmword ptr [rsp+50h]
  movdqu xmm4,xmmword ptr [rsp+60h]
  movdqu xmm5,xmmword ptr [rsp+70h]
  add rsp,80h
  pop r11
  pop r10
  pop r9
  pop r8
  pop rdx
  pop rcx
  pop rax
  popfq
  pushf
  cmp byte ptr [time_Flag],0
  je originalcodeW
  popf
  cvttss2si rax,xmm0
  mov [rbx+20h],rax
  jne conditionG
  mov [time_Base],rbx
  add [rbx],rax
  jmp [JumpBack21]
  
originalcodeW:
  popf
  cvttss2si rax,xmm0
  mov [rbx+20h],rax
  jne conditionG
  add [rbx],rax
  jmp [JumpBack21]

conditionG:
  jmp [conditionaljumpG]

TimeOfDay ENDP
END
