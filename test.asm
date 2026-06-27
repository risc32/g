    format PE64 console
    entry _l1
    use64
    section '.text' code readable executable
_l1:
    push rbp
    mov rbp, rsp
    sub rsp, 48
    mov qword [rbp-8], 0
    mov qword [rbp-16], 0
    mov qword [rbp-8], 10
    mov qword [rbp-16], 20
    mov rax, qword [rbp-8]
    mov rsp, rbp
    pop rbp
    ret
    mov rax, 0
    mov rsp, rbp
    pop rbp
    ret
    section '.data' data readable writeable
    db 0
