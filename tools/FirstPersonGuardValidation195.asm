option casemap:none
EXTERN FirstPerson195TestBranch:DWORD
.const
ALIGN 16
sentinel DWORD 03f800000h,03f800000h,03f800000h,03f800000h
.code
; The real guard is a mid-function jump at an aligned game stack. This harness
; supplies that alignment and captures all live volatile registers afterward.
FirstPerson195Harness PROC
    push rbp
    push rbx
    push r12
    push r13
    push r15
    sub rsp,40h
    mov rbp,QWORD PTR [rsp+90h]
    mov rax,QWORD PTR [rsp+98h]
    mov QWORD PTR [rsp+28h],rax
    mov r13,rcx
    mov r12,rdx
    mov rbx,r8
    mov rcx,r9
    mov r15d,2
    mov rdx,01122334455667788h
    mov r8,02233445566778899h
    mov r9,033445566778899AAh
    mov r10,0445566778899AABBh
    mov r11,05566778899AABBCCh
    mov rax,08899AABBCCDDEEFFh
    movdqu xmm0,XMMWORD PTR [sentinel]
    movaps xmm1,xmm0
    movaps xmm2,xmm0
    movaps xmm3,xmm0
    movaps xmm4,xmm0
    movaps xmm5,xmm0
    sub rsp,8
    call QWORD PTR [rsp+30h]
    add rsp,8
    mov QWORD PTR [rbp],rax
    mov QWORD PTR [rbp+8],rcx
    mov QWORD PTR [rbp+10h],rdx
    mov QWORD PTR [rbp+18h],r8
    mov QWORD PTR [rbp+20h],r9
    mov QWORD PTR [rbp+28h],r10
    mov QWORD PTR [rbp+30h],r11
    mov QWORD PTR [rbp+38h],r12
    mov QWORD PTR [rbp+40h],r13
    mov QWORD PTR [rbp+48h],rbx
    mov QWORD PTR [rbp+50h],r15
    movdqu XMMWORD PTR [rbp+60h],xmm0
    movdqu XMMWORD PTR [rbp+70h],xmm1
    movdqu XMMWORD PTR [rbp+80h],xmm2
    movdqu XMMWORD PTR [rbp+90h],xmm3
    movdqu XMMWORD PTR [rbp+0A0h],xmm4
    movdqu XMMWORD PTR [rbp+0B0h],xmm5
    mov eax,DWORD PTR [FirstPerson195TestBranch]
    add rsp,40h
    pop r15
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret
FirstPerson195Harness ENDP
FirstPerson195Kept PROC
    mov DWORD PTR [FirstPerson195TestBranch],0
    ret
FirstPerson195Kept ENDP
FirstPerson195Skipped PROC
    mov DWORD PTR [FirstPerson195TestBranch],1
    ret
FirstPerson195Skipped ENDP
END
