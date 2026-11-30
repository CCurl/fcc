# FCC Documentation (Forth Compiler written in C)

FCC is a minimal and pedagogical Forth compiler written in a single C file that generates assembly code for the FASM assembler. It supports a Forth-like syntax and serves as both a learning tool for compiler construction and a functional compiler for programs.

## File Structure

- **Author**: Chris Curl
- **License**: MIT License (c) 2025
- **Language**: C
- **Target**: 32-bit x86 Assembly (FASM format)

## Files

- **fcc.c**: The Forth compiler source code
- **fcl**: The Forth compiler for Linux (built by `make` in the repo root)

## Architecture

The compiler follows a streamlined three-phase approach:
1. **IRL Generation** - Parse source and generate Intermediate Representation Language (IRL)
2. **Iterative Optimization** - Repeatedly perform peephole optimizations until no changes
3. **Code Generation** - Output Linux (ELF) assembly code

## Building the FCC compiler

### Linux
- There is a Makefile.
- The build uses `-m32`, so 32-bit C libraries must be installed.
- `make` creates a program named `fcl`.
- `fcl` is the Forth Compiler for Linux.

## Building a program using the FCL compiler
- Run `fcl`.
- The program takes a single parameter, the name of a source file.
- The program writes the generated source to stdout.
- Any errors detected are written to stderr.
- Redirect the output into a file (e.g. - `fcl pgm.fth > pgm.asm`).
- Assemble that file with `fasm` (e.g. - `fasm pgm.asm pgm`), make it executable (`chmod +x pgm`), and run it (`./pgm`).

### Examples:
- See the `makefile` for the `test` target.

### Constants and Configuration

```c
#define LOCS_SZ    500    // Size of local storage array
#define SYMS_SZ   1000    // Maximum number of symbols
#define HEAP_SZ   5000    // Maximum number of characters in the HEAP
#define CODE_SZ  10000    // Maximum number of IRL instructions
```

### Key Data Structures

#### Symbol Table Entry (`SYM_T`)
```c
typedef struct { 
    char type;          // 'I'=Integer, 'F'=Function, 'S'=String, 'T'=Target
    char name[23];      // Symbol name
    char asmName[8];    // Generated assembly name
    int sz;             // Size in DWORDs (variables)
    char *str;          // String pointer
} SYM_T;
```

## Core Components

### 1. Lexical Analysis

#### Token Processing
- **`next_ch()`** - Advances to next character, handles line reading and EOF
- **`next_line()`** - Reads next line from input file
- **`next_token()`** - Extracts next token, handles comments (`//`) and numbers

#### Number Recognition
- **`checkNumber(char *w, int base)`** - Parses numbers in multiple bases:
  - Binary: `%1010` (prefix `%`)
  - Decimal: `#123` or `123` (prefix `#` or none)
  - Hexadecimal: `$FF` (prefix `$`)
  - Character literals: `'Y'` (single quotes)
  - Negative numbers put the `-` after the base prefix: `-5`, `#-5`, `$-FF`, `%-101`. (`-$FF` is an error.)

### 2. Symbol Management
- **`findSymbol(char *name, char type)`** - Locates symbol by name and type
- **`addSymbol(char *name, char type)`** - Adds new symbol to table

### 3. Intermediate Representation Language (IRL)

#### IRL Opcodes
The compiler uses an internal instruction set:

**Stack Operations:**
- `PUSHA`, `POPA` - Push/pop accumulator
- `SWAP`, `SP4` - Stack manipulation
- `POPB` - Pop to second register

**Memory Operations:**
- `STORE`, `FETCH` - 32-bit memory store/load
- `CSTORE`, `CFETCH` - 8-bit (byte) memory store/load
- `LOADSTR` - Load string address

**Arithmetic:**
- `ADD`, `SUB`, `MULT`, `DIVIDE` - Basic arithmetic
- `DIVMOD` - Division with both quotient and remainder
- `LT`, `GT`, `EQ`, `NEQ` - Comparisons
- `AND`, `OR`, `XOR` - Bitwise operations

**Control Flow:**
- `TESTA` - Test accumulator against zero
- `JMP`, `JMPZ`, `JMPNZ` - Conditional/unconditional jumps
- `TARGET` - Jump target labels
- `DEF`, `CALL`, `RETURN` - Function definition and calls


**Register and Pointer Operations:**
- `MOVAB`, `MOVAC`, `MOVAD` - Copy accumulator to EBX, ECX, EDX
- `ADDEDI`, `SUBEDI` - Add/subtract constant to EDI (pointer arithmetic)
- `EDIOFF` - Load EDI+offset into EAX
- `SYS` - System call interrupt

**A-Register Operations:**
- `AFET`, `ASTO` - Fetch from/store to A register variable
- `AINC`, `ADEC` - Increment/decrement A register variable

**Special:**
- `LIT` - Literal values
- `PLEQ` - Plus-store operation (`+!`)
- `INCTOS`, `DECTOS` - Increment/decrement top of stack
- `CODE` - Embed straight FASM code into assembly file

### 4. Parser and Code Generator

#### Language Constructs

**Variables:**
```forth
var myVar           // Declare variable (default size 1 DWORD)
var buf 100 allot   // Declare variable with size 100 DWORDs
```

**Functions:**
```forth
: myFunc            // Function definition
  42 myVar !        // Store 42 in myVar
;                   // End function
```

**Control Structures:**
```forth
condition if        // Conditional execution
  // code
then

begin               // Loop start
  // code
  condition
until               // Jump back to begin while condition is false
```

```forth
begin               // Loop start
  // code
  condition
while               // Jump back to begin while condition is nonzero (not ANSI Forth)
```

```forth
begin               // Loop start
  // code
again               // Infinite loop (leave with exit)
```

A `while` consumes the `begin` label, so `begin ... while ... again` is not valid.

**Stack Operations:**
```forth
42                  // Push literal
dup                 // Duplicate TOS
drop                // Remove TOS
swap                // Swap TOS and NOS
over                // Copy second to top
```

**Memory Operations:**
```forth
@                   // Fetch 32-bit value from address
!                   // Store 32-bit value to address
c@                  // Fetch 8-bit (byte) value from address  
c!                  // Store 8-bit (byte) value to address
+!                  // Add to memory location
1+ 1-               // Increment/decrement TOS
```

**Register, Locals, and System Operations:**
```forth
->reg1              // Copy TOS to EAX (no-op, EAX is TOS)
->reg2              // Move TOS to EBX (removes it from the stack)
->reg3              // Move TOS to ECX (removes it from the stack)
->reg4              // Move TOS to EDX (removes it from the stack)
sys                 // Execute system call (INT 0x80)
argc                // Push the number of command-line arguments
arg                 // ( n -- s ) Replace n with argv[n], a C string address
+locs               // Add 24 to EDI (allocate 6 locals)
-locs               // Subtract 24 from EDI (free last 6 locals)
l0..l5              // Push addr of local #x to the stack
```

**A-Register Operations:**
```forth
a@                  // Fetch value from A register variable
a!                  // Store value to A register variable
a+                  // Increment A register variable
a-                  // Decrement A register variable
```

**String Literals:**
```forth
s" Hello\n"         // Push address of a zero-terminated string
```

String escapes: `\n` (newline), `\r` (carriage return), `\t` (tab), and `\e` (escape, 27). Any other backslash sequence produces the character after the backslash, so `\"` gives `"` and `\\` gives `\`. The string ends at the next unescaped `"`.
**Arithmetic and Logic:**
```forth
+ - * /             // Basic arithmetic
/mod                // Division with quotient and remainder
< = <> >            // Comparisons
and or xor          // Bitwise operations
```

**Source Code Comments:**
```forth
//                  // Comment until the end of the line
( ... )             // In-line comment
```

**Inline Assembly Code:**
```forth
: bye code
    xor ebx, ebx
    mov eax, 1
    int 0x80
end-code
;
```

### 5. Platform-Specific Code Generation

#### Target Platform

**Linux (32-bit):**
- ELF executable format
- No external library dependencies
- Direct system calls via `sys` command or `code`
- Command-line arguments via `argc` and `arg` (argv[0] is the program name; `arg` is not bounds-checked, so only index `argc` is guaranteed to return 0)
- Custom function call convention using EBP stack

**Common Features:**
- Enhanced optimization with iterative peephole passes
- Uses EDI to point to a `locs` array for local storage
- A-register variable for quick access operations

### Error Handling
- Unterminated constructs are fatal: a `:` without `;`, a `(` without `)`, or a `code` without `end-code`.
- Syntax errors show line number, column, and source context
- Fatal errors terminate compilation

### Example Program
```forth
: c@a+ a@ c@ a+ ;

// strlen: n = length of string at address a
: strlen ( a--n )
	+locs  a@ l0 !  a!
	0  begin  1+  c@a+  while
	1-  l0 @ a!  -locs ;

var (counter)
: counter  ( --n )  (counter) @ ;
: counter! ( n -- )  (counter) ! ;
: increment counter 1+ counter! ;

var (limit)
: limit  ( --n )  (limit) @ ;
: limit! ( n -- )  (limit) ! ;

: mil ( n--m ) 1000 dup * * ;

: main
  0 counter!
  1 mil limit!
  begin
    increment  counter limit >
  until
  // Program complete
;

: bye code
    xor ebx, ebx
    mov eax, 1
    int 0x80
end-code
;
```

### Command-Line Arguments
```forth
: main ( -- exit-code )
    argc 2 < if 0 exit then   // no argument given
    1 arg c@ ;                // exit code = first character of argv[1]

: bye code ( exit-code-- )
    mov ebx, eax
    mov eax, 1
    int 0x80
end-code
;
```
Build and run:
```
fcl args.fth > args.asm
fasm args.asm args
chmod +x args
./args Zed        # exit code 90 ('Z')
```

## Compilation Process

1. **Input Processing** - Read source file (error if no argument provided)
2. **IRL Generation** - Parse declarations and generate intermediate representation
3. **Iterative Optimization** - Repeatedly perform peephole optimizations until no changes
4. **Code Generation** - Output assembly with startup code and runtime support
5. **Symbol Output** - Generate variable declarations with proper sizing in data section

## Limitations and Features

### Current Limitations
- No built-in I/O functions (must use system calls via `sys`)
- Limited error checking and recovery (errors output to stderr)
- No floating-point support
- Fixed-size tables and heap
- `else` clause not yet implemented

### Key Features
- Byte and word memory access (`c@`, `c!`, `@`, `!`)
- Direct system call support via register operations
- Pointer arithmetic and local array access via EDI and `locs`
- Variable-sized variable declarations with `allot`
- A-register variable for optimized frequent access
- Multi-base number literals (binary, decimal, hex, character)
- Iterative optimization passes for better code generation
- Compact, single-file, self-contained compiler
- Clean separation of IRL generation and code emission
- Stack-based execution model with register and pointer access
- Enhanced error reporting with stderr output

This compiler serves as an example of a minimal but functional compiler implementation, demonstrating core compiler concepts in a clear and understandable way.
