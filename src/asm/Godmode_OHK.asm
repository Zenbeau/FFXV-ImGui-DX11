.data
;stringToCompare db 'Noctis', 0
dmg_Val dd 10000
dmg_Val2 dd 100000

.code
ALIGN 16

EXTERN moduleBase : QWORD
EXTERN JumpBack0 : QWORD
EXTERN JumpBackMaxHealth : QWORD
EXTERN godmodeHealthHookHits : DWORD
EXTERN godmodeMaxHealthHookHits : DWORD
EXTERN godmode_Flag : BYTE
EXTERN ohk_Flag : BYTE
EXTERN damage_Flag : BYTE
EXTERN damage2_Flag : BYTE
;EXTERN player_base : QWORD
;EXTERN enemy_health : QWORD

Godmode_OHK PROC
newmemA:
  cmp qword ptr [rbx+180h],257     ;if it's player jmp to godmode, if it's enemy continue to the next line
  je godmode
  cmp byte ptr [ohk_Flag],0
  jne ohk
  cmp byte ptr [damage2_Flag],0
  jne ultraDmg
  cmp byte ptr [damage_Flag],0
  jne superDmg
  jmp originalcodeA

godmode:
  cmp byte ptr [godmode_Flag], 0
  je originalcodeA
  inc dword ptr [godmodeHealthHookHits]
  mov eax,[rbx+1A4h]     ; move health cap into eax which then later goes into current health
  test eax,eax            ; the game's next branch reads the sign flag
  ;  sub eax,[rdx]        ; remove this or else it'll interfere with infinite health/make it wonky
  mov ecx,[rbx+1A4h]   ; originalCode from 14 bytes long jump

  ;push rax
  ;mov al,stringToCompare
  ;cmp byte ptr [rbx+0D4h],al     ; injection copy
  ;pop rax
  ;jne originalcodeA
  ;mov [player_base],rbx
  jmp [JumpBack0]

superDmg:
  movss xmm12,dword ptr [rbx+1A0h]
  subss xmm12,[dmg_Val]
  movss dword ptr [rbx+1A0h],xmm12
  mov eax,[rbx+1A0h]
  ;sub eax,[rdx]
  mov ecx,[rbx+1A4h]
  jmp [JumpBack0]

ultraDmg:
  movss xmm12,dword ptr [rbx+1A0h]
  subss xmm12,[dmg_Val2]
  movss dword ptr [rbx+1A0h],xmm12
  mov eax,[rbx+1A0h]
  ;sub eax,[rdx]
  mov ecx,[rbx+1A4h]
  jmp [JumpBack0]

ohk:
  ;push rax                  ; injection copy
  ;lea rax,[rbx+1A0h]
  ;mov [enemy_health],rax
  ;pop rax

  mov eax,0
  ;  sub eax,[rdx]        ; no need for this part of the original code
  mov ecx,[rbx+1A4h]   ; originalCode from 14 bytes long jump
  jmp [JumpBack0]

originalcodeA:
	mov eax,[rbx+1A0h]
    sub eax,[rdx]
    mov ecx,[rbx+1A4h]
    jmp [JumpBack0]

Godmode_OHK ENDP

; The stat updater has a distinct path for reducing maximum HP. The original
; infinite-health hook at +1D5A27 never sees that path.
Godmode_MaxHealth PROC
  cmp qword ptr [rbx+180h],257
  jne originalMaxHealth
  cmp byte ptr [godmode_Flag],0
  je originalMaxHealth
  inc dword ptr [godmodeMaxHealthHookHits]
  mov eax,[rbx+1A4h]
  test eax,eax
  mov ecx,[rbx+1A8h]
  jmp [JumpBackMaxHealth]

originalMaxHealth:
  mov eax,[rbx+1A4h]
  sub eax,[rdx]
  mov ecx,[rbx+1A8h]
  jmp [JumpBackMaxHealth]
Godmode_MaxHealth ENDP
END
