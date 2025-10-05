#include <stdio.h>
#include <ucontext.h>
#include <stdlib.h>
#include <time.h>
#include "quick_swap.cpp"

typedef void (*voidFn) (void);

ucontext_t main_ctx, fn1_ctx, fn2_ctx;
ctx_t fast_main_ctx, fast_f1_ctx, fast_f2_ctx;

int fn1_arg1, fn1_arg2;
int fn2_arg1, fn2_arg2;

void fn1(int arg1, int arg2) {
    fn1_arg1 = arg1;
    fn1_arg2 = arg2;
}

void fn2(int arg1, int arg2) {
    fn2_arg1 = arg1;
    fn2_arg2 = arg2;
}

int handleError(int out) {
    if (out < 0) {
        perror("Error");
        exit(EXIT_FAILURE);
    }

    return out;
}

void ucontext_main() {
    char stack1[1024];
    char stack2[1024];

    const int iterCount = 100000;

    clock_t begin = clock();
    for (int i = 0; i < iterCount ; i++) {
        void (*fn1_ptr)(int,int) = fn1;
        void (*generic1)(void) = (void (*)(void))fn1_ptr;

        handleError(getcontext(&fn1_ctx));
        fn1_ctx.uc_stack.ss_sp = &stack1;
        fn1_ctx.uc_stack.ss_size = 1024 * sizeof(*stack1);
        fn1_ctx.uc_link = &main_ctx;
        makecontext(&fn1_ctx, generic1, 2, 1, 2);

        void (*fn2_ptr)(int,int) = fn2;
        void (*generic2)(void) = (void (*)(void))fn2_ptr;

        handleError(getcontext(&fn2_ctx));
        fn2_ctx.uc_stack.ss_sp = &stack2;
        fn2_ctx.uc_stack.ss_size  = 1024 * sizeof(*stack2);
        fn2_ctx.uc_link = &main_ctx;
        makecontext(&fn2_ctx, generic2, 2, 2, 1);

        swapcontext(&main_ctx, &fn1_ctx);
        swapcontext(&main_ctx, &fn2_ctx);
    }
    clock_t end = clock();
    double time_spent = (double)(end - begin);

    printf("Time Taken for context %lf\n", time_spent);

    begin = clock();
    for (int i = 0; i < iterCount ; i++) {
        fn1(1, 1);
        fn2(2, 1);
    }
    end = clock();
    time_spent = (double)(end - begin);

    printf("Time Taken for native %lf\n", time_spent);

    printf("1: %d %d\n", fn1_arg1, fn1_arg2);
    printf("2: %d %d\n", fn2_arg1, fn2_arg2);
}

void fast_fn1() {
    fn1_arg1 = 100;
    fn1_arg2 = 101;
    ctx_switch(&fast_f1_ctx, &fast_main_ctx);
}

void fast_fn2() {
    fn2_arg1 = 201;
    fn2_arg2 = 202;

    ctx_switch(&fast_f2_ctx, &fast_main_ctx);
}

void fast_switch_main(){
    const int STACK_SIZE = 1024;
    char *f1_stack= (char *) aligned_alloc(16, STACK_SIZE);
    char *f2_stack= (char *) aligned_alloc(16, STACK_SIZE);
    void **sp1 = (void**) (f1_stack + STACK_SIZE);
    void **sp2 = (void**) (f2_stack + STACK_SIZE);

    *(--sp1) = (void *) fast_fn1;
    *(--sp2) = (void *) fast_fn2;

    fast_f1_ctx.rsp = sp1;
    fast_f2_ctx.rsp = sp2;

    ctx_switch(&fast_main_ctx, &fast_f1_ctx);
    ctx_switch(&fast_main_ctx, &fast_f2_ctx);

    printf("1: %d %d\n", fn1_arg1, fn1_arg2);
    printf("2: %d %d\n", fn2_arg1, fn2_arg2);
}

int main() {
    printf("Running UContext Main");
    ucontext_main();
    printf("Running Fast Main");
    fast_switch_main();

    printf("Completed");
}
