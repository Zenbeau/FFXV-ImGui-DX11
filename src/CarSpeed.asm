.DATA

.CODE
ALIGN 16

EXTERN JumpBack14 : QWORD
EXTERN car_Flag : BYTE
EXTERN superCar : QWORD

CarSpeed PROC
newmemN:
  cmp byte ptr [car_Flag],0
  je originalcodeN
  cmp dword ptr [rcx+30h],65542
  jne originalcodeN
  mov [superCar],rcx    ;injection copy

originalcodeN:
  mov eax,[rcx+0000014Ch]
  mov [rdx],eax
  mov eax,[rcx+00000150h]
  jmp [JumpBack14]

CarSpeed ENDP
END