option casemap:none
EXTERN FirstPersonHeadNode195:QWORD
EXTERN FirstPersonHeadOriginal195:QWORD
EXTERN FirstPersonHeadSkip195:QWORD
EXTERN FirstPersonShouldHideHead195:PROC
.code
; Entered by a jump at SkinX's inline mesh visibility test. The original game
; frame is already 16-byte aligned. The trampoline executes the displaced
; test/JNE exactly. A selected local head jumps to that loop's existing skip.
FirstPersonHeadGuard195 PROC
    push rax
    mov rax,QWORD PTR [FirstPersonHeadNode195]
    test rax,rax
    jz original_fast
    cmp QWORD PTR [r13+50h],rax
    jne original_fast
    test DWORD PTR [rcx+20h],r15d
    jnz original_fast
    pop rax
    sub rsp,0E0h
    mov QWORD PTR [rsp+20h],rax
    mov QWORD PTR [rsp+28h],rcx
    mov QWORD PTR [rsp+30h],rdx
    mov QWORD PTR [rsp+38h],r8
    mov QWORD PTR [rsp+40h],r9
    mov QWORD PTR [rsp+48h],r10
    mov QWORD PTR [rsp+50h],r11
    movdqu XMMWORD PTR [rsp+70h],xmm0
    movdqu XMMWORD PTR [rsp+80h],xmm1
    movdqu XMMWORD PTR [rsp+90h],xmm2
    movdqu XMMWORD PTR [rsp+0A0h],xmm3
    movdqu XMMWORD PTR [rsp+0B0h],xmm4
    movdqu XMMWORD PTR [rsp+0C0h],xmm5
    mov r9,rcx
    mov rcx,r13
    mov rdx,r12
    mov r8,rbx
    call FirstPersonShouldHideHead195
    mov BYTE PTR [rsp+60h],al
    movdqu xmm0,XMMWORD PTR [rsp+70h]
    movdqu xmm1,XMMWORD PTR [rsp+80h]
    movdqu xmm2,XMMWORD PTR [rsp+90h]
    movdqu xmm3,XMMWORD PTR [rsp+0A0h]
    movdqu xmm4,XMMWORD PTR [rsp+0B0h]
    movdqu xmm5,XMMWORD PTR [rsp+0C0h]
    mov rax,QWORD PTR [rsp+20h]
    mov rcx,QWORD PTR [rsp+28h]
    mov rdx,QWORD PTR [rsp+30h]
    mov r8,QWORD PTR [rsp+38h]
    mov r9,QWORD PTR [rsp+40h]
    mov r10,QWORD PTR [rsp+48h]
    mov r11,QWORD PTR [rsp+50h]
    ; The original displaced TEST defines EFLAGS before its JNE, so incoming
    ; flags are dead here. Every live volatile GPR and XMM value is restored.
    cmp BYTE PTR [rsp+60h],0
    lea rsp,[rsp+0E0h]
    jnz hide_head
    jmp QWORD PTR [FirstPersonHeadOriginal195]
hide_head:
    jmp QWORD PTR [FirstPersonHeadSkip195]
original_fast:
    pop rax
    jmp QWORD PTR [FirstPersonHeadOriginal195]
FirstPersonHeadGuard195 ENDP
END
