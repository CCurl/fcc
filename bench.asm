format ELF executable
;================== code =====================
segment readable executable
;=============================================
start:
	LEA  EBP, [rstk]
	LEA  EDI, [locs]
	MOV  [ARGSP], ESP
	CALL F37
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

F5: ; @a
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, [A]
	MOV  EAX, [EAX]
	JMP  RETfromEBP

F6: ; !a
	CALL RETtoEBP
	MOV  EBX, EAX
	MOV  EAX, [A]
	MOV  [EAX], EBX
	POP  EAX
	JMP  RETfromEBP

F7: ; @a+
	CALL RETtoEBP
	CALL F5 ; @a
	PUSH EAX
	MOV  EAX, [A]
	ADD  EAX, 4
	MOV  [A], EAX
	POP  EAX
	JMP  RETfromEBP

F8: ; !a+
	CALL RETtoEBP
	CALL F6 ; !a
	PUSH EAX
	MOV  EAX, [A]
	ADD  EAX, 4
	MOV  [A], EAX
	POP  EAX
	JMP  RETfromEBP

F9: ; @a-
	CALL RETtoEBP
	CALL F5 ; @a
	PUSH EAX
	MOV  EAX, [A]
	SUB  EAX, 4
	MOV  [A], EAX
	POP  EAX
	JMP  RETfromEBP

F10: ; !a-
	CALL RETtoEBP
	CALL F6 ; !a
	PUSH EAX
	MOV  EAX, [A]
	SUB  EAX, 4
	MOV  [A], EAX
	POP  EAX
	JMP  RETfromEBP

F11: ; c@a
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, [A]
	MOV  AL, [EAX]
	AND  EAX, 0xFF
	JMP  RETfromEBP

F12: ; c!a
	CALL RETtoEBP
	MOV  EBX, EAX
	MOV  EAX, [A]
	MOV  [EAX], BL
	POP  EAX
	JMP  RETfromEBP

F13: ; c@a+
	CALL RETtoEBP
	CALL F11 ; c@a
	INC  [A]
	JMP  RETfromEBP

F14: ; c!a+
	CALL RETtoEBP
	CALL F12 ; c!a
	INC  [A]
	JMP  RETfromEBP

F15: ; c@a-
	CALL RETtoEBP
	CALL F11 ; c@a
	DEC  [A]
	JMP  RETfromEBP

F16: ; c!a-
	CALL RETtoEBP
	CALL F12 ; c!a
	DEC  [A]
	JMP  RETfromEBP

F17: ; +L
	CALL RETtoEBP
	ADD  EDI, 24
	PUSH EAX
	MOV  EAX, [A]
	MOV  EBX, EAX
	LEA  EAX, [EDI+0]
	MOV  [EAX], EBX
	POP  EAX
	JMP  RETfromEBP

F18: ; -L
	CALL RETtoEBP
	PUSH EAX
	LEA  EAX, [EDI+0]
	MOV  EAX, [EAX]
	MOV  [A], EAX
	POP  EAX
	SUB  EDI, 24
	JMP  RETfromEBP

F19: ; 0=
	CALL RETtoEBP
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt20
	PUSH EAX
	MOV  EAX, 0
	JMP  RETfromEBP
Tgt20:
	PUSH EAX
	MOV  EAX, 1
	JMP  RETfromEBP

F21: ; ztype
	CALL RETtoEBP
	CALL F17 ; +L
	MOV  [A], EAX
	POP  EAX
Tgt22:
	CALL F13 ; c@a+
	PUSH EAX
	CALL F19 ; 0=
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt23
	POP  EAX
	CALL F18 ; -L
	JMP  RETfromEBP
Tgt23:
	CALL F3 ; emit
	JMP  Tgt22
	JMP  RETfromEBP

F24: ; Mil
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 1000
	MOV  EBX, EAX
	IMUL EAX, EBX
	POP  EBX
	IMUL EAX, EBX
	JMP  RETfromEBP

F25: ; cr
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 10
	CALL F3 ; emit
	JMP  RETfromEBP

F26: ; space
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 32
	CALL F3 ; emit
	JMP  RETfromEBP

F27: ; negate
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 0
	XCHG EAX, [ESP]
	MOV  EBX, EAX
	POP  EAX
	SUB  EAX, EBX
	JMP  RETfromEBP

F31: ; (.)
	CALL RETtoEBP
	CALL F17 ; +L
	PUSH EAX
	LEA  EAX, [I30] ; #n
	MOV  [A], EAX
	MOV  EAX, 0
	PUSH EAX
	CALL F16 ; c!a-
	CALL F16 ; c!a-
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
	JZ   Tgt32
	PUSH EAX
	MOV  EAX, 1
	MOV  EBX, EAX
	LEA  EAX, [I30] ; #n
	MOV  [EAX], BL
	POP  EAX
	CALL F27 ; negate
Tgt32:
Tgt33:
	MOV  EBX, EAX
	MOV  EAX, [I28]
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
	JZ   Tgt34
	ADD  EAX, 7
Tgt34:
	CALL F16 ; c!a-
	TEST EAX, EAX
	JNZ  Tgt33
	POP  EAX
	PUSH EAX
	LEA  EAX, [I30] ; #n
	MOV  AL, [EAX]
	AND  EAX, 0xFF
	TEST EAX, EAX
	POP  EAX
	JZ   Tgt35
	PUSH EAX
	MOV  EAX, 45
	CALL F16 ; c!a-
Tgt35:
	PUSH EAX
	MOV  EAX, [A]
	INC  EAX
	CALL F21 ; ztype
	CALL F18 ; -L
	JMP  RETfromEBP

F36: ; .
	CALL RETtoEBP
	CALL F31 ; (.)
	CALL F26 ; space
	JMP  RETfromEBP

F37: ; main
	CALL RETtoEBP
	PUSH EAX
	MOV  EAX, 10
	MOV  [I28], EAX
	MOV  EAX, 115
	CALL F3 ; emit
	PUSH EAX
	MOV  EAX, 1000
	CALL F24 ; Mil
	PUSH EAX
	CALL F31 ; (.)
Tgt38:
	DEC  EAX
	JNZ  Tgt38
	MOV  EAX, 101
	CALL F3 ; emit
	CALL F25 ; cr
	PUSH EAX
	LEA  EAX, [S39]
	CALL F21 ; ztype
	CALL F25 ; cr
	CALL F4 ; bye
	JMP  RETfromEBP

;================== data =====================
segment readable writeable

; code: 10000 entries, 239 used
; heap: 5000 bytes, 133 used
; symbols: 1000 entries, 39 used
S39      db "bye", 0
I2       rd   1 ; _em
I28      rd   1 ; base
I29      rd  32 ; buf
I30      rd   1 ; #n
A        rd   1
ARGSP    rd   1
rstk     rd 256
locs     rd 500
