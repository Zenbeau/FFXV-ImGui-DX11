.DATA

.CODE
ALIGN 16

EXTERN JumpBack5 : QWORD
EXTERN money_base : QWORD
EXTERN moduleAddressC : QWORD

Money PROC
newmemE:
  mov [money_base],rcx
    
originalcodeE:
  jmp moduleAddressC
  int 3 
  int 3 
  int 3 
  int 3 
  int 3 
  int 3 
  int 3 
  int 3 
  int 3 
  jmp [JumpBack5]

Money ENDP
END