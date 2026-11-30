// Test file for the Linux version

// Output a single character to stdout
// NOS: the char, TOS, addr to store the char
// EAX = 4: syscall number (write)
// EBX = 1: stdout
// ECX = address of buffer with chars to output
// EDX is the number of chars to write
: outChar ( c a-- ) code
	pop ebx
	mov [eax], bl
	mov edx, 1
	mov ecx, eax
	mov ebx, 1
	mov eax, 4
	int 0x80
	pop eax
end-code
;

var _em
: emit  ( c-- ) _em outChar ;

: bye code
	mov eax, 1
	xor ebx, ebx
	int 0x80
end-code
;

: c@a   a@ c@ ;				: c!a   a@ c! ;
: c@a+  c@a  a+ ;			: c!a+  c!a  a+ ;
: c@a-  c@a  a- ;			: c!a-  c!a  a- ;

: 0= if 0 exit then 1 ;
: ztype ( a-- ) a!
	begin
		c@a+ dup 0= 
		if drop exit then
		emit
	again ;

: cr 10 emit ;
: space 32 emit ;
: negate 0 swap - ;

var base
var buf 32 allot
var #n
: (.) ( n -- )
	#n a! 0 dup c!a- c!a-
	dup 0 < if 1 #n c! negate then
	begin
		base @ /mod swap '0' + 
		dup '9' > if 7 + then
		c!a- dup
	while drop
	#n c@ if '-' c!a- then
	a@ 1+ ztype ;

: . (.) space ;
: Mil ( n--m ) 1000 dup * * ;

: main
	10 base !
    1000 Mil dup (.) begin 1- dup while
	cr s" bye" ztype cr bye ;
