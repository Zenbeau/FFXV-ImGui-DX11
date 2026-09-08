.DATA

.CODE
ALIGN 16

EXTERN JumpBack10 : QWORD
EXTERN cooldown_Flag : BYTE
EXTERN cooldown : DWORD

No_MagicCooldown PROC
newmemJ:
  cmp byte ptr [cooldown_Flag],0
  je originalcodeJ
  minss xmm1,dword ptr [rbx+08]
  comiss xmm1,dword ptr [rbx+08]
  movss xmm1,[cooldown]
  movss dword ptr [rbx+04],xmm1
  jmp [JumpBack10]

originalcodeJ:
  minss xmm1,dword ptr [rbx+08]
  comiss xmm1,dword ptr [rbx+08]
  movss dword ptr [rbx+04],xmm1
  jmp [JumpBack10]

No_MagicCooldown ENDP
END