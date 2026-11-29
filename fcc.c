/* Chris Curl, MIT license, (c) 2025. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LOCS_SZ    500
#define SYMS_SZ   1000
#define HEAP_SZ   5000
#define CODE_SZ  10000

#define BTWI(n,l,h) ((l <= n) && (n <= h))
#define BCASE break; case

typedef struct { char type, name[23]; char asmName[8]; int sz; char *str; } SYM_T;

int ch=32, is_num, int_val, is_eof=0, cur_lnum, cur_off;
int numSymbols, hHere=0, stk[64], sp=0;
int opcodes[CODE_SZ], arg1[CODE_SZ], here;
char heap[HEAP_SZ], token[32], cur_line[256] = { 0 };
SYM_T symbols[SYMS_SZ];
FILE *input_fp = NULL;

//---------------------------------------------------------------------------
// Utilities
void msg(int fatal, char *s) {
    fprintf(stderr, "\n%s at(%d, %d)\n%s", s, cur_lnum, cur_off, cur_line);
    for (int i = 2; i < cur_off; i++) { fprintf(stderr, " "); } fprintf(stderr, "^");
    if (fatal) { fprintf(stderr, "\n%s (see output for details)\n", s); exit(1); }
}

void qStack() { if (sp <= 0) { msg(1, "unmatched control word"); } }
void push(int x) { stk[++sp] = x; }
int pop() { qStack(); return stk[sp--]; }
int strEq(char *s1, char *s2) { return (strcmp(s1, s2) == 0) ? 1 : 0; }
int accept(char *str) { return strEq(token, str); }
char *asmName(int i) { return symbols[i].asmName; }
void gen(int op) { ++here; opcodes[here] = op; }
void gen1(int op, int a1) { gen(op); arg1[here] = a1; }

char *hAlloc(int sz) {
    int newHere = hHere + sz;
    if ((sz <= 0) || (HEAP_SZ <= newHere)) { return NULL; }
    hHere = newHere;
    return &heap[hHere - sz];
}

//---------------------------------------------------------------------------
// Tokens
void next_line() {
    cur_off = 0;
    cur_lnum++;
    if (fgets(cur_line, 256, input_fp) != cur_line) { is_eof = 1; }
}

void next_ch() {
    if (is_eof) { ch = EOF; return; }
    if (cur_line[cur_off] == 0) {
        next_line();
        if (is_eof) { ch = EOF; return; }
    }
    ch = cur_line[cur_off++];
    if (ch == 9) { ch = cur_line[cur_off-1] = 32; }
}

int checkNumber(char *w, int base) {
    int isNeg = 0;
    int_val = 0;
    if ((w[0] == '\'') && (w[2] == w[0]) && (w[3] == 0)) { int_val = w[1]; return 1; }
    if (*w == '%') { ++w; base = 2; }
    else if (*w == '#') { ++w; base = 10; }
    else if (*w == '$') { ++w; base = 16; }
    if (*w == '-') { isNeg = 1; ++w; }
    if (*w == 0) { return 0; }
    while (*w) {
        char c = *(w++), digit = 99;
        if (BTWI(c, '0', '9')) { digit = c - '0'; }
        else if (BTWI(c, 'A', 'F')) { digit = c - 'A' + 10; }
        else if (BTWI(c, 'a', 'f')) { digit = c - 'a' + 10; }
        else { return 0; }
        if (digit >= base) { return 0; }
        int_val = (int_val  *base) + digit;
    }
    if (isNeg) { int_val = -int_val; }
    return 1;
}

void next_token() {
    int len;
start:
    len = 0;
    while (BTWI(ch, 1, 32)) { next_ch(); }
    while (BTWI(ch, 33, 126)) { token[len++] = ch; next_ch(); }
    token[len] = 0;
    if (accept("//")) { next_line(); goto start; }
    is_num = checkNumber(token, 10);
}

//---------------------------------------------------------------------------
// Symbols - 'I' = INT, 'F' = Function, 'S' = String, 'T' = Target
int findSymbol(char *name, char type) {
    for (int i = numSymbols; 0 < i; i--) {
        if (strEq(symbols[i].name, name) && (symbols[i].type == type)) { return i; }
    }
    return 0;
}

int addSymbol(char *name, char type) {
    if (strlen(name) > 20) { msg(1, "name too long"); }
    int i = ++numSymbols;
    SYM_T *x = &symbols[i];
    x->type = type;
    x->sz = 1;
    x->str = NULL;
    if (type == 'T') { sprintf(symbols[i].name, "Tgt%d", i); }
    else { strcpy(x->name, name); }
    sprintf(x->asmName, "%c%d", type, i);
    return i;
}

//---------------------------------------------------------------------------
// IRL
enum {
    NOTHING, VARADDR, LIT, LOADSTR, DEF, LITB
    , STORE, FETCH, CSTORE, CFETCH, STOREA, FETCHA
    , ADD, ADDIMM, SUB, SUBIMM, MULT, DIVIDE, DIVMOD
    , AND, OR, XOR, LT, GT, EQ, NEQ, PLEQ, DECTOS, INCTOS
    , POPA, PUSHA, SWAP, SP4, JMP, JMPZ, JMPNZ, TARGET
    , CALL, RETURN, MOVAB, MOVAC, MOVAD, SYS, POPB, TESTA
    , CODE, ADDEDI, SUBEDI, EDIOFF, AFET, ASTO, AINC, ADEC, ARGC, ARG
};

int optimizeIRL() {
    int changes = 0;
    // return 0;
    for (int i = 1; i <= here; i++) {
        int op=opcodes[i], op1=opcodes[i+1], op2=opcodes[i+2], op3=opcodes[i+3], op4=opcodes[i+4];
        if ((op == PUSHA) && (op1 == POPA)) {
            opcodes[i] = opcodes[i+1] = NOTHING;
        }
        if ((op == PUSHA) && (op1 == LIT) && (op2 == MOVAB) && (op3 == POPA) && (op4 == SUB)) {
            opcodes[i+1] = SUBIMM;
            opcodes[i] = opcodes[i+2] = opcodes[i+3] = opcodes[i+4] = NOTHING;
        }
        if ((op == POPA) && (op1 == PUSHA) && (op2 == LIT)) {
            opcodes[i] = opcodes[i+1] = NOTHING;
        }
        if ((op == PUSHA) && (op1 == POPB)) {
            opcodes[i] = MOVAB;
            opcodes[i+1] = NOTHING;
        }
        if ((op == PUSHA) && (op1 != PUSHA) && (op2 == POPB)) {
             opcodes[i] = MOVAB;
             opcodes[i+2] = NOTHING;
        }
        if ((op == MOVAB) && (op1 == VARADDR) && (op2 == STORE)) {
            opcodes[i+1] = STOREA;
            opcodes[i] = opcodes[i+2] = NOTHING;
        }
        if ((op == VARADDR) && (op1 == FETCH)) {
            opcodes[i] = FETCHA;
            opcodes[i+1] = NOTHING;
        }
        if ((op == MOVAB) && (op1 == LIT) && (op2 == ADD)) {
            opcodes[i+1] = ADDIMM;
            opcodes[i] = opcodes[i+2] = NOTHING;
        }
        if ((op == PUSHA) && (op1 == TESTA) && (op2 == POPA)) {
            opcodes[i] = opcodes[i+2] = NOTHING;
        }
        if (((op == INCTOS) || (op == DECTOS)) && (op1 == TESTA)) {
            opcodes[i+1] = NOTHING;
        }
    }
    for (int i = here; 1 <= i; i--) {
        if (opcodes[i] == NOTHING) {
            changes++;
            for (int j = i; j < here; j++) {
                opcodes[j] = opcodes[j+1];
                arg1[j] = arg1[j+1];
            }
            here--;
        }
    }
    // if (changes) { printf("; optimize: %d changes\n", changes); }
    return changes;
}

void genCode() {
    for (int i = 1; i <= here; i++) {
        int op = opcodes[i];
        int a1 = arg1[i];
        char *vn = symbols[a1].name, *an = asmName(a1);
        // printf("\n; %3d: %-3d %-3d %-5d\n\t", i, op, a1, a2);
        switch (op) {
            case VARADDR:  printf("\n\tLEA  EAX, [%s] ; %s", an, vn);
            BCASE LIT:     printf("\n\tMOV  EAX, %d", a1);
            BCASE LITB:    printf("\n\tMOV  EBX, %d", a1);
            BCASE PUSHA:   printf("\n\tPUSH EAX"); // DUP
            BCASE POPA:    printf("\n\tPOP  EAX"); // DROP
            BCASE POPB:    printf("\n\tPOP  EBX");
            BCASE SWAP:    printf("\n\tXCHG EAX, [ESP]");
            BCASE SP4:     printf("\n\tMOV  EAX, [ESP+4]"); // Used by OVER
            BCASE LOADSTR: printf("\n\tLEA  EAX, [%s]", an);
            BCASE STORE:   printf("\n\tMOV  [EAX], EBX");
            BCASE STOREA:  printf("\n\tMOV  [%s], EAX", an);
            BCASE CSTORE:  printf("\n\tMOV  [EAX], BL");
            BCASE FETCH:   printf("\n\tMOV  EAX, [EAX]");
            BCASE FETCHA:  printf("\n\tMOV  EAX, [%s]", an);
            BCASE CFETCH:  printf("\n\tMOV  AL, [EAX]\n\tAND  EAX, 0xFF");
            BCASE PLEQ:    printf("\n\tADD  [EAX], EBX");
            BCASE DECTOS:  printf("\n\tDEC  EAX");
            BCASE INCTOS:  printf("\n\tINC  EAX");
            BCASE ADD:     printf("\n\tADD  EAX, EBX");
            BCASE ADDIMM:  printf("\n\tADD  EAX, %d", a1);
            BCASE SUB:     printf("\n\tSUB  EAX, EBX");
            BCASE SUBIMM:  printf("\n\tSUB  EAX, %d", a1);
            BCASE MULT:    printf("\n\tIMUL EAX, EBX");
            BCASE DIVIDE:  printf("\n\tXCHG EAX, EBX\n\tCDQ\n\tIDIV EBX");
            BCASE DIVMOD:  printf("\n\tXCHG EAX, EBX\n\tCDQ\n\tIDIV EBX\n\tPUSH EDX");
            BCASE AND:     printf("\n\tAND  EAX, EBX");
            BCASE OR:      printf("\n\tOR   EAX, EBX");
            BCASE XOR:     printf("\n\tXOR  EAX, EBX");
            BCASE LT:      printf("\n\tCMP  EBX, EAX\n\tMOV  EAX, 0\n\tJGE  @F\n\tDEC  EAX\n@@:");
            BCASE GT:      printf("\n\tCMP  EBX, EAX\n\tMOV  EAX, 0\n\tJLE  @F\n\tDEC  EAX\n@@:");
            BCASE EQ:      printf("\n\tCMP  EBX, EAX\n\tMOV  EAX, 0\n\tJNZ  @F\n\tDEC  EAX\n@@:");
            BCASE NEQ:     printf("\n\tCMP  EBX, EAX\n\tMOV  EAX, 0\n\tJE   @F\n\tDEC  EAX\n@@:");
            BCASE DEF:     printf("\n\n%s: ; %s\n\tCALL RETtoEBP", an, vn);
            BCASE CALL:    printf("\n\tCALL %s ; %s", an, vn);
            BCASE RETURN:  printf("\n\tJMP  RETfromEBP");
            BCASE TARGET:  printf("\n%s:", vn);
            BCASE JMP:     printf("\n\tJMP  %s", vn);
            BCASE JMPZ:    printf("\n\tJZ   %s", vn);
            BCASE JMPNZ:   printf("\n\tJNZ  %s", vn);
            BCASE TESTA:   printf("\n\tTEST EAX, EAX");
            BCASE CODE:    printf("\n; code\n%s; end-code", &heap[a1]);
            BCASE MOVAB:   printf("\n\tMOV  EBX, EAX");
            BCASE MOVAC:   printf("\n\tMOV  ECX, EAX");
            BCASE MOVAD:   printf("\n\tMOV  EDX, EAX");
            BCASE SYS:     printf("\n\tINT  0x80");
            BCASE ADDEDI:  printf("\n\tADD  EDI, %d", a1);
            BCASE SUBEDI:  printf("\n\tSUB  EDI, %d", a1);
            BCASE EDIOFF:  printf("\n\tLEA  EAX, [EDI+%d]", a1);
            BCASE AFET:    printf("\n\tMOV  EAX, [A]");
            BCASE ASTO:    printf("\n\tMOV  [A], EAX");
            BCASE AINC:    printf("\n\tINC  [A]");
            BCASE ADEC:    printf("\n\tDEC  [A]");
            BCASE ARGC:    printf("\n\tPUSH EAX\n\tMOV  EAX, [ARGSP]\n\tMOV  EAX, [EAX]");
            BCASE ARG:     printf("\n\tMOV  ECX, [ARGSP]\n\tMOV  EAX, [ECX+EAX*4+4]");
        }
    }
}

//---------------------------------------------------------------------------
// Parser
void stringStmt() {
    int si = addSymbol("", 'S');
    symbols[si].str = &heap[hHere];
    next_ch();
    while (ch != '"') {
        if (ch == EOF) { msg(1, "syntax error"); }
        heap[hHere++] = ch;
        next_ch();
    }
    heap[hHere++] = 0;
    next_ch();
    gen1(LOADSTR, si);
}

void codeStmt() {
    int off = hHere;
    char *code = &heap[off];
    code[0] = 0;
    next_line();
    while (!strEq(cur_line, "end-code\n")) {
        if (is_eof) { msg(1, "missing end-code"); }
        char *cp = cur_line;
        while (BTWI(*cp, 1, 32)) { cp++; }
        hHere += strlen(cp) + 1;
        strcat(code, cp);
        next_line();
    }
    next_line();
    gen1(CODE, off);
}

void statement() {
    if (is_num) { gen(PUSHA); gen1(LIT, int_val); return; }
    int i = findSymbol(token, 'I');
    if (i) { gen(PUSHA); gen1(VARADDR, i); return; }
    i = findSymbol(token, 'F');
    if (i) { gen1(CALL, i); return; }

    if (accept("@"))           { gen(FETCH); }
    else if (accept("c@"))     { gen(CFETCH); }
    else if (accept("!"))      { gen(POPB); gen(STORE); gen(POPA); }
    else if (accept("c!"))     { gen(POPB); gen(CSTORE); gen(POPA); }
    else if (accept("1+"))     { gen(INCTOS); }
    else if (accept("1-"))     { gen(DECTOS); }
    else if (accept("if"))     { push(addSymbol("",'T')); gen(TESTA); gen(POPA); gen1(JMPZ, stk[sp]); }
    else if (accept("else"))   { msg(1, "ERROR: ELSE not implemented"); }
    else if (accept("then"))   { gen1(TARGET, pop()); }
    else if (accept("begin"))  { push(addSymbol("",'T')); gen1(TARGET, stk[sp]); }
    else if (accept("while"))  { gen(TESTA); gen(POPA); gen1(JMPNZ, pop()); }
    else if (accept("until"))  { gen(TESTA); gen(POPA); gen1(JMPZ, pop()); }
    else if (accept("again"))  { gen1(JMP, pop()); }
#ifdef _WIN32
    else if (accept("argc") || accept("arg")) { msg(1, "argc and arg are only supported on Linux"); }
#else
    else if (accept("argc"))   { gen(ARGC); }
    else if (accept("arg"))    { gen(ARG); }
#endif
    else if (accept("exit"))   { gen(RETURN); }
    else if (accept("dup"))    { gen(PUSHA); }
    else if (accept("drop"))   { gen(POPA); }
    else if (accept("swap"))   { gen(SWAP); }
    else if (accept("over"))   { gen(PUSHA); gen(SP4); }
    else if (accept(";"))      { gen(RETURN); }
    else if (accept("+!"))     { gen(POPB); gen(PLEQ); gen(POPA); }
    else if (accept("+"))      { gen(POPB); gen(ADD); }
    else if (accept("-"))      { gen(MOVAB); gen(POPA); gen(SUB); }
    else if (accept("*"))      { gen(POPB); gen(MULT); }
    else if (accept("/mod"))   { gen(POPB); gen(DIVMOD); }
    else if (accept("/"))      { gen(POPB); gen(DIVIDE); }
    else if (accept("<"))      { gen(POPB); gen(LT); }
    else if (accept("="))      { gen(POPB); gen(EQ); }
    else if (accept("<>"))     { gen(POPB); gen(NEQ); }
    else if (accept(">"))      { gen(POPB); gen(GT); }
    else if (accept("and"))    { gen(POPB); gen(AND); }
    else if (accept("or"))     { gen(POPB); gen(OR); }
    else if (accept("xor"))    { gen(POPB); gen(XOR); }
    else if (accept("->reg1")) { gen(NOTHING); }
    else if (accept("->reg2")) { gen(MOVAB); gen(POPA); }
    else if (accept("->reg3")) { gen(MOVAC); gen(POPA); }
    else if (accept("->reg4")) { gen(MOVAD); gen(POPA); }
    else if (accept("sys"))    { gen(SYS);   gen(POPA); }
    else if (accept("+locs"))  { gen1(ADDEDI, 24); }
    else if (accept("-locs"))  { gen1(SUBEDI, 24); }
    else if (accept("l0"))     { gen(PUSHA); gen1(EDIOFF, 0); }
    else if (accept("l1"))     { gen(PUSHA); gen1(EDIOFF, 4); }
    else if (accept("l2"))     { gen(PUSHA); gen1(EDIOFF, 8); }
    else if (accept("l3"))     { gen(PUSHA); gen1(EDIOFF, 12); }
    else if (accept("l4"))     { gen(PUSHA); gen1(EDIOFF, 16); }
    else if (accept("l5"))     { gen(PUSHA); gen1(EDIOFF, 20); }
    else if (accept("s\""))    { gen(PUSHA); stringStmt(); }
    else if (accept("code"))   { codeStmt(); }
    else if (accept("a@"))     { gen(PUSHA); gen(AFET); }
    else if (accept("a!"))     { gen(ASTO); gen(POPA); }
    else if (accept("a+"))     { gen(AINC); }
    else if (accept("a-"))     { gen(ADEC); }
    else if (accept("("))      { while (!accept(")")) { next_token(); if (!token[0]) { msg(1, "missing )"); } } }
    else if (accept(""))       { return; }
    else { msg(1, "syntax error"); }
}

//---------------------------------------------------------------------------
// Top level
//---------------------------------------------------------------------------
void doVar() {
    next_token();
    addSymbol(token, 'I');
    next_token();
    if (is_num) {
        int sz = int_val;
        next_token();
        if (accept("allot")) { next_token(); symbols[numSymbols].sz = sz; }
    }
}

void generateIRL() {
    here = 0;
    next_token();
    while (ch != EOF) {
        if (accept("("))          { while (!accept(")")) { next_token(); if (!token[0]) { msg(1, "missing )"); } } }
        else if (accept("var"))   { doVar(); continue; }
        else if (accept("code"))  { codeStmt(); }
        else if (accept(":"))     {
            next_token();
            gen1(DEF, addSymbol(token, 'F'));
            while (1) {
                next_token();
                if (!token[0]) { msg(1, "missing ;"); }
                statement();
                if (accept(";")) { break; }
            }
        }
        else if (token[0]) { msg(1, "syntax error"); }
        next_token();
    }
}

//---------------------------------------------------------------------------
void genSysSpecific(int seg) {
#ifdef _WIN32
    if (seg == 'S') {
        addSymbol("bye", 'F');
        addSymbol("emit", 'F');
    } else if (seg == 'C') {
        printf("format PE console");
        printf("\ninclude 'win32ax.inc'\n");
        printf("\n;=============================================");
        printf("\nsection '.code' code readable executable");
    } else if (seg == 'L') {
        printf("\n;================== library (Windows) ==================");
        printf("\n%s: ; bye", asmName(findSymbol("bye", 'F')));
        printf("\n\tPUSH 0\n\tCALL [ExitProcess]");
        printf("\n;---------------------------------------------");
        char *s = asmName(addSymbol("pv", 'I'));
        printf("\n%s: ; emit", asmName(findSymbol("emit", 'F')));
        printf("\n\tCALL RETtoEBP");
        printf("\n\tMOV [%s], EAX", s);
        printf("\n\tcinvoke printf, \"%s\", [%s]", "%c", s);
        printf("\n\tPOP EAX");
        printf("\n\tJMP RETfromEBP");
        printf("\n;=============================================");
    } else if (seg == 'D') {
        printf("\n\n;================== data =====================");
        printf("\nsection '.data' data readable writeable");
        printf("\n;---------------------------------------------");
    } else if (seg == 'I') {
        printf("\n;=============================================");
        printf("\nsection '.idata' import data readable");
        printf("\n;---------------------------------------------");
        printf("\nlibrary msvcrt, 'msvcrt.dll', kernel32, 'kernel32.dll'");
        printf("\nimport msvcrt, printf,'printf', getch,'_getch'");
        printf("\nimport kernel32, ExitProcess,'ExitProcess'\n");
    }
#else // Must be Linux
    if (seg == 'C') {
        printf("format ELF executable");
        printf("\n;================== code =====================");
        printf("\nsegment readable executable");
    } else if (seg == 'D') {
        printf("\n\n;================== data =====================");
        printf("\nsegment readable writeable");
    }
#endif
}

void genStartupCode() {
    int mainSym = findSymbol("main", 'F');
    int byeSym = findSymbol("bye", 'F');
    if (!mainSym) { msg(1, "missing word: main"); }
    if (!byeSym) { msg(1, "missing word: bye"); }
    printf("\n;=============================================");
    printf("\nstart:\n\tLEA  EBP, [rstk]\n\tLEA  EDI, [locs]\n\tMOV  [ARGSP], ESP");
    printf("\n\tCALL %s", asmName(mainSym));
    printf("\n\tJMP  %s", asmName(byeSym));
    printf("\n;---------------------------------------------");
    printf("\nRETtoEBP: ; Move the return addr to the [EBP] stack");
    printf("\n\tPOP  ESI ; NB: ESI is destroyed");
    printf("\n\tADD  EBP, 4");
    printf("\n\tPOP  DWORD [EBP]");
    printf("\n\tPUSH ESI");
    printf("\n\tRET");
    printf("\n;---------------------------------------------");
    printf("\nRETfromEBP: ; Perform a return from the [EBP] stack");
    printf("\n\tPUSH DWORD [EBP]");
    printf("\n\tSUB  EBP, 4");
    printf("\n\tRET");
}

void generateCode() {
    genSysSpecific('C');
    genStartupCode();
    genSysSpecific('L');
    genCode();
    genSysSpecific('D');
    printf("\n\n; code: %d entries, %d used", CODE_SZ, here);
    printf("\n; heap: %d bytes, %d used", HEAP_SZ, hHere);
    printf("\n; symbols: %d entries, %d used", SYMS_SZ, numSymbols);
    for (int i = 1; i <= numSymbols; i++) {
        if (symbols[i].type == 'S') {
            printf("\n%-8s db \"%s\", 0", asmName(i), symbols[i].str);
        }
    }
    for (int i = 1; i <= numSymbols; i++) {
        if (symbols[i].type == 'I') {
            printf("\n%-8s rd %3d ; %s", asmName(i), symbols[i].sz, symbols[i].name);
        }
    }
    printf("\nA        rd   1");
    printf("\nARGSP    rd   1");
    printf("\nrstk     rd 256");
    printf("\nlocs     rd %d\n", LOCS_SZ);
    genSysSpecific('I');
}

//---------------------------------------------------------------------------
int main(int argc, char *argv[]) {
    char *fn = (argc > 1) ? argv[1] : NULL;
    if (!fn) { msg(1, "no source file specified!"); }
    input_fp = fopen(fn, "rt");
    if (!input_fp) { msg(1, "cannot open source file!"); }
    genSysSpecific('S');
    generateIRL();
    fclose(input_fp);
    while (optimizeIRL()) {}
    generateCode();
    return 0;
}
