/* Browser adapter for the original coursework implementation. */
#define main simulator_cli_main
#include "../simulator.c"
#undef main
#include "../assembler.h"

static Simulator demo;
static int initialized;

int demo_reset(int memory, int stack, int slice) {
    if (memory < 8 || memory > 128 || stack < 1 || stack >= memory || slice < 1 || slice > 20)
        return 0;
    if (initialized) {
        while (demo.head) terminate_current(&demo);
        free(demo.memory);
    }
    memset(&demo, 0, sizeof demo);
    init_simulator(&demo, memory, stack, slice);
    initialized = demo.memory != NULL;
    return initialized;
}

int demo_assemble(void) {
    FILE *file = fopen("/demo.lc", "r");
    if (!file) return 0;
    int ok = run_assembler(file);
    fclose(file);
    fflush(stdout);
    return ok;
}

int demo_load(void) {
    if (!initialized) return -1;
    int id = demo.next_id;
    char path[64];
    snprintf(path, sizeof path, "/program-%d.bin", id);
    return load_program(&demo, path) ? id : -1;
}

int demo_step(void) { return initialized && demo.head ? step(&demo) : -2; }
int demo_active(void) { return initialized && demo.head ? demo.head->id : -1; }
int demo_pc(void) { return demo.cpu.pc; }
int demo_ir(void) { return demo.cpu.ir; }
int demo_reg(int i) { return i >= 0 && i < 16 ? demo.cpu.reg[i] : 0; }
int demo_mem(int i) { return initialized && i >= 0 && i < demo.mem_size ? demo.memory[i] : 0; }
int demo_memory_size(void) { return initialized ? demo.mem_size : 0; }
int demo_next_id(void) { return initialized ? demo.next_id : -1; }
int demo_process(int index, int field) {
    if (!initialized || index < 0) return -1;
    Process *p = demo.head;
    while (p && index-- > 0) p = p->next;
    if (!p) return -1;
    switch (field) {
        case 0: return p->id;
        case 1: return p->start;
        case 2: return p->program_size;
        case 3: return p->stack_size;
        case 4: return p->time_used;
        default: return -1;
    }
}
