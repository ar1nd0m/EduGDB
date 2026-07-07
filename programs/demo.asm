; ═══════════════════════════════════════════════════════
;  EduGDB Toy CPU — Instruction Set Reference
;  (hand-assembled; see main.c for actual bytecode)
; ═══════════════════════════════════════════════════════
;
;  Registers:  R0 R1 R2 R3   (16-bit general purpose)
;              PC SP FLAGS
;  FLAGS:      bit0 = ZF (zero)   bit1 = SF (sign/negative)
;  Memory:     64 KB flat  (0x0000 – 0xFFFF)
;  Stack:      grows DOWN from 0xBFFE
;
; ── Instruction Encoding ────────────────────────────────
;
;  NOP                   → 00
;  MOV   Rd, Rs          → 01 Rd Rs
;  MOVI  Rd, imm16       → 02 Rd lo hi
;  ADD   Rd, Rs          → 03 Rd Rs
;  ADDI  Rd, imm16       → 04 Rd lo hi
;  SUB   Rd, Rs          → 05 Rd Rs
;  SUBI  Rd, imm16       → 06 Rd lo hi
;  MUL   Rd, Rs          → 07 Rd Rs
;  AND   Rd, Rs          → 08 Rd Rs
;  OR    Rd, Rs          → 09 Rd Rs
;  XOR   Rd, Rs          → 0A Rd Rs
;  CMP   Ra, Rb          → 0B Ra Rb       (sets FLAGS, no write)
;  JMP   addr16          → 0C lo hi
;  JZ    addr16          → 0D lo hi       (jump if ZF=1)
;  JNZ   addr16          → 0E lo hi       (jump if ZF=0)
;  JS    addr16          → 0F lo hi       (jump if SF=1)
;  PUSH  Rs              → 10 Rs
;  POP   Rd              → 11 Rd
;  LOAD  Rd, [addr16]    → 12 Rd lo hi
;  STORE [addr16], Rs    → 13 lo hi Rs
;  YIELD                 → 14             (cooperative yield to OS)
;  PRINT Rs              → 15 Rs          (syscall: print register)
;  HLT                   → FF
;
; ── Example: Count 0–4 ──────────────────────────────────
;
;  MOVI R0, 0      ; 02 00 00 00
;  MOVI R1, 5      ; 02 01 05 00
; loop:
;  PRINT R0        ; 15 00
;  ADDI R0, 1      ; 04 00 01 00
;  CMP  R0, R1     ; 0B 00 01
;  JZ   end        ; 0D <addr lo> <addr hi>
;  YIELD           ; 14
;  JMP  loop       ; 0C <addr lo> <addr hi>
; end:
;  HLT             ; FF
;
; ── Task Load Addresses ─────────────────────────────────
;
;  Task A (CountUp)   → 0x0000
;  Task B (Adder)     → 0x0100
;  Task C (CountDown) → 0x0200
;  Stack area         → 0xC000 – 0xFFFF  (3 × 512 bytes)
