. Demonstrates EQU expressions, Format 2 register arithmetic, and Format 3 PC-relative loops
SUMARR  START   1000
MAIN    CLEAR   A
        CLEAR   X
        LDT     COUNT
LOOP    ADD     DATA,X
        TIXR    T
        JLT     LOOP
        STA     RESULT
        RSUB
COUNT   WORD    5
DATA    WORD    10
        WORD    20
        WORD    30
        WORD    40
        WORD    50
RESULT  RESW    1
BUFSZ   EQU     RESULT-DATA
        END     MAIN
