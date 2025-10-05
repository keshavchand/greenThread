typedef struct {
    void *rsp;
    void *rbx;
    void *rbp;
    void *r12, *r13, *r14, *r15;
} ctx_t;

__attribute__((naked))
void ctx_switch(ctx_t *old, ctx_t *_new) {
    asm volatile(
        ".intel_syntax noprefix\n"
        "mov [rdi + 0x00], rsp\n"
        "mov [rdi + 0x08], rbx\n"
        "mov [rdi + 0x10], rbp\n"
        "mov [rdi + 0x18], r12\n"
        "mov [rdi + 0x20], r13\n"
        "mov [rdi + 0x28], r14\n"
        "mov [rdi + 0x30], r15\n"

        "mov  rsp, [rsi + 0x00]\n"
        "mov  rbx, [rsi + 0x08]\n"
        "mov  rbp, [rsi + 0x10]\n"
        "mov  r12, [rsi + 0x18]\n"
        "mov  r13, [rsi + 0x20]\n"
        "mov  r14, [rsi + 0x28]\n"
        "mov  r15, [rsi + 0x30]\n"
        "ret \n"
        ".att_syntax prefix\n"
    );
}
