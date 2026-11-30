format ELF executable
;================== code =====================
segment readable executable
;=============================================
start:
	LEA  EBP, [rstk]
	LEA  EDI, [locs]
	MOV  [ARGSP], ESP
	CALL F29
	JMP  F4
;---------------------------------------------
RETtoEBP: ; Move the return addr to the [EBP] stack
	POP  ESI ; NB: ESI is destroyed
	ADD  EBP, 4
	POP  DWORD [EBP]
	PUSH ESI
	RET
;---------------------------------------------
RETfromEBP: ; Perform a return from the [EBP] stack
	PUSH DWORD [EBP]
	SUB  EBP, 4
	RET

F1: ; outChar
	CALL RETtoEBP
; code
pop ebx
mov [eax], bl
mov edx, 1
mov ecx, eax
mov ebx, 1
mov eax, 4
int 0x80
pop eax
; end-code
	JMP  RETfromEBP

F3: ; emit
	CALL RETtoEBP
	PUSH EAX
	LEA  EAX, [I2] ; _em
	CALL F1 ; outChar
	JMP  RETfromEBP

F4: ; bye
	CALL RETtoEBP
; code
mov eax, 1
xor ebx, ebx
int 0x80
; end-code
	JMP  RETfromEBP

F5: ; c@a
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, [A]
	MOV  AL, [EAX]
	AND  EAX, 0xFF
	JMP  RETfromEBP

F6: ; c!a
	CALL RETtoEBP
	MOV  EBX, EAX
	MOV  EAX, [A]
	MOV  [EAX], BL
	POP  EAX
	JMP  RETfromEBP

F7: ; c@a+
	CALL RETtoEBP
	CALL F5 ; c@a
	INC  [A]
	JMP  RETfromEBP

F8: ; c!a+
	CALL RETtoEBP
	CALL F6 ; c!a
	INC  [A]
	JMP  RETfromEBP

F9: ; c@a-
	CALL RETtoEBP
	CALL F5 ; c@a
	DEC  [A]
	JMP  RETfromEBP

F10: ; c!a-
	CALL RETtoEBP
	CALL F6 ; c!a
	DEC  [A]
	JMP  RETfromEBP

F11: ; 0=
	CALL RETtoEBP
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt12
	PUSH EAX
	MOV  EAX, 0
	JMP  RETfromEBP
Tgt12:
	PUSH EAX
	MOV  EAX, 1
	JMP  RETfromEBP

F13: ; ztype
	CALL RETtoEBP
	MOV  [A], EAX
	POP  EAX
Tgt14:
	CALL F7 ; c@a+
	PUSH EAX
	CALL F11 ; 0=
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt15
	POP  EAX
	JMP  RETfromEBP
Tgt15:
	CALL F3 ; emit
	JMP  Tgt14
	JMP  RETfromEBP

F16: ; cr
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 10
	CALL F3 ; emit
	JMP  RETfromEBP

F17: ; space
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 32
	CALL F3 ; emit
	JMP  RETfromEBP

F18: ; negate
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 0
	XCHG EAX, [ESP]
	MOV  EBX, EAX
	POP  EAX
	SUB  EAX, EBX
	JMP  RETfromEBP

F22: ; (.)
	CALL RETtoEBP
	PUSH EAX
	LEA  EAX, [I21] ; #n
	MOV  [A], EAX
	MOV  EAX, 0
	PUSH EAX
	CALL F10 ; c!a-
	CALL F10 ; c!a-
	PUSH EAX
	MOV  EBX, EAX
	MOV  EAX, 0
	CMP  EBX, EAX
	MOV  EAX, 0
	JGE  @F
	DEC  EAX
@@:
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt23
	PUSH EAX
	MOV  EAX, 1
	MOV  EBX, EAX
	LEA  EAX, [I21] ; #n
	MOV  [EAX], BL
	POP  EAX
	CALL F18 ; negate
Tgt23:
Tgt24:
	MOV  EBX, EAX
	MOV  EAX, [I19]
	XCHG EAX, EBX
	CDQ
	IDIV EBX
	PUSH EDX
	XCHG EAX, [ESP]
	ADD  EAX, 48
	PUSH EAX
	MOV  EBX, EAX
	MOV  EAX, 57
	CMP  EBX, EAX
	MOV  EAX, 0
	JLE  @F
	DEC  EAX
@@:
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt25
	ADD  EAX, 7
Tgt25:
	CALL F10 ; c!a-
	TEST EAX, EAX
	JNZ  Tgt24
	POP  EAX
	PUSH EAX
	LEA  EAX, [I21] ; #n
	MOV  AL, [EAX]
	AND  EAX, 0xFF
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt26
	PUSH EAX
	MOV  EAX, 45
	CALL F10 ; c!a-
Tgt26:
	PUSH EAX
	MOV  EAX, [A]
	INC  EAX
	CALL F13 ; ztype
	JMP  RETfromEBP

F27: ; .
	CALL RETtoEBP
	CALL F22 ; (.)
	CALL F17 ; space
	JMP  RETfromEBP

F28: ; Mil
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 1000
	MOV  EBX, EAX
	IMUL EAX, EBX
	POP  EBX
	IMUL EAX, EBX
	JMP  RETfromEBP

F29: ; main
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 10
	MOV  [I19], EAX
	MOV  EAX, 1000
	CALL F28 ; Mil
	PUSH EAX
	CALL F22 ; (.)
Tgt30:
	DEC  EAX
	JNZ  Tgt30
	CALL F16 ; cr
	PUSH EAX
	LEA  EAX, [S31]
	CALL F13 ; ztype
	CALL F16 ; cr
	CALL F4 ; bye
	JMP  RETfromEBP

;================== data =====================
segment readable writeable

; code: 10000 entries, 170 used
; heap: 5000 bytes, 133 used
; symbols: 1000 entries, 31 used
S31      db "bye", 0
I2       rd   1 ; _em
I19      rd   1 ; base
I20      rd  32 ; buf
I21      rd   1 ; #n
A        rd   1
ARGSP    rd   1
rstk     rd 256
locs     rd 500
