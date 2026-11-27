#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef struct Process {
    int id;
    char name[256];

    int start;        // where this process starts in memory
    int program_size;
    int stack_size;
    int size;         // total size = program + stack

    int reg[16];
    int pc;
    int ir;

    int time_used;    // for timeslice

    struct Process *next;
} Process;

typedef struct {
    int reg[16];
    int pc;
    int ir;
} CPU;

typedef struct {
    int *memory;
    int mem_size;

    int stack_size;
    int timeslice;

    CPU cpu;

    Process *head;
    Process *tail;

    int next_id;
} Simulator;

void enqueue(Simulator *sim, Process *p) {
    p->next = NULL;

    if (sim->tail == NULL) {
        sim->head = p;
        sim->tail = p;
    } else {
        sim->tail->next = p;
        sim->tail = p;
    }
}

Process* dequeue(Simulator *sim) {
    if (sim->head == NULL) return NULL;

    Process *p = sim->head;
    sim->head = sim->head->next;

    if (sim->head == NULL) {
        sim->tail = NULL;
    }

    return p;
}

void dispatch(Simulator *sim) {
    if (sim->head == NULL) return;

    Process *p = sim->head;

    sim->cpu.pc = p->pc;
    sim->cpu.ir = p->ir;

    for (int i = 0; i < 16; i++) {
        sim->cpu.reg[i] = p->reg[i];
    }

    p->time_used = 0;
}

void save_cpu(Simulator *sim) {
    if (sim->head == NULL) return;

    Process *p = sim->head;

    p->pc = sim->cpu.pc;
    p->ir = sim->cpu.ir;

    for (int i = 0; i < 16; i++) {
        p->reg[i] = sim->cpu.reg[i];
    }
}

void rotate_queue(Simulator *sim) {
    Process *p;

    if (sim->head == NULL || sim->head->next == NULL) {
        return;
    }

    p = sim->head;
    sim->head = sim->head->next;
    p->next = NULL;
    sim->tail->next = p;
    sim->tail = p;

    dispatch(sim);
}

void terminate_current(Simulator *sim) {
    Process *p;
    int i;

    if (sim->head == NULL) {
        return;
    }

    p = sim->head;
    sim->head = sim->head->next;

    if (sim->head == NULL) {
        sim->tail = NULL;
    }

    for (i = 0; i < p->size; i++) {
        sim->memory[p->start + i] = 0;
    }

    free(p);

    if (sim->head != NULL) {
        dispatch(sim);
    }
}

int translate(Process *p, int addr) {
    if (addr < 0 || addr >= p->size) {
        return -1;
    }
    return p->start + addr;
}

Process *find_next_process(Simulator *sim, int after) {
    Process *curr;
    Process *best = NULL;

    curr = sim->head;
    while (curr != NULL) {
        if (curr->start > after) {
            if (best == NULL || curr->start < best->start) {
                best = curr;
            }
        }
        curr = curr->next;
    }

    return best;
}

int find_space(Simulator *sim, int needed) {
    Process *curr;
    int prev_end;
    int gap_start;
    int gap_size;

    if (needed > sim->mem_size) {
        return -1;
    }

    if (sim->head == NULL) {
        return 0;
    }

    prev_end = -1;
    curr = find_next_process(sim, -1);

    while (curr != NULL) {
        gap_start = prev_end + 1;
        gap_size = curr->start - gap_start;

        if (gap_size >= needed) {
            return gap_start;
        }

        prev_end = curr->start + curr->size - 1;
        curr = find_next_process(sim, curr->start);
    }

    gap_start = prev_end + 1;
    gap_size = sim->mem_size - gap_start;

    if (gap_size >= needed) {
        return gap_start;
    }

    return -1;
}

int load_program(Simulator *sim, char *filename) {
    FILE *fp;
    int *temp;
    Process *p;
    int word;
    int count;
    int needed;
    int start;
    int i;

    fp = fopen(filename, "rb");
    if (fp == NULL) {
        return 0;
    }

    temp = malloc(sizeof(int) * sim->mem_size);
    if (temp == NULL) {
        fclose(fp);
        return 0;
    }

    count = 0;
    while (fread(&word, sizeof(int), 1, fp) == 1) {
        if (count >= sim->mem_size) {
            free(temp);
            fclose(fp);
            return 0;
        }

        temp[count] = word;
        count++;
    }

    fclose(fp);

    needed = count + sim->stack_size;
    start = find_space(sim, needed);

    if (start == -1) {
        free(temp);
        return 0;
    }

    p = malloc(sizeof(Process));
    if (p == NULL) {
        free(temp);
        return 0;
    }

    p->id = sim->next_id;
    sim->next_id++;

    strcpy(p->name, filename);

    p->start = start;
    p->program_size = count;
    p->stack_size = sim->stack_size;
    p->size = needed;

    p->pc = 0;
    p->ir = 0;
    p->time_used = 0;
    p->next = NULL;

    for (i = 0; i < 16; i++) {
        p->reg[i] = 0;
    }

    p->reg[13] = p->start + p->size - 1;

    for (i = 0; i < count; i++) {
        sim->memory[start + i] = temp[i];
    }

    for (i = count; i < needed; i++) {
        sim->memory[start + i] = 0;
    }

    enqueue(sim, p);

    if (sim->head == p) {
        dispatch(sim);
    }

    free(temp);
    return 1;
}

int get_opcode(int instruction) {
    return (instruction >> 28) & 0xF;
}

int get_reg_x(int instruction) {
    return (instruction >> 24) & 0xF;
}

int get_reg_y(int instruction) {
    return (instruction >> 20) & 0xF;
}

int get_reg_z(int instruction) {
    return instruction & 0xF;
}

int is_positive_integer(const char *s) {
    int i;

    if (s == NULL || s[0] == '\0') {
        return 0;
    }

    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return 0;
        }
    }

    if (strcmp(s, "0") == 0) {
        return 0;
    }

    return 1;
}

int get_imm(int instruction) {
    int imm = instruction & 0xFFFFF;

    if (imm & 0x80000) {
        imm = imm | 0xFFF00000;
    }

    return imm;
}

int add_overflows(int a, int b) {
    if (b > 0 && a > INT_MAX - b) {
        return 1;
    }
    if (b < 0 && a < INT_MIN - b) {
        return 1;
    }
    return 0;
}

int step(Simulator *sim) {
    Process *p;
    int instruction;
    int opcode;
    int reg_x;
    int reg_y;
    int reg_z;
    int imm;
    int phys_pc;

    if (sim->head == NULL) {
        return -1;
    }

    p = sim->head;

    if (sim->cpu.pc < 0 || sim->cpu.pc >= p->size) {
        terminate_current(sim);
        return -1;
    }

    phys_pc = translate(p, sim->cpu.pc);
    if (phys_pc == -1) {
        terminate_current(sim);
        return -1;
    }

    instruction = sim->memory[phys_pc];
    sim->cpu.ir = instruction;

    opcode = get_opcode(instruction);
    reg_x = get_reg_x(instruction);
    reg_y = get_reg_y(instruction);
    reg_z = get_reg_z(instruction);
    imm = get_imm(instruction);

    switch (opcode) {
        case 0: {
            int a = sim->cpu.reg[reg_y];
            int b = sim->cpu.reg[reg_z];

            if (reg_x == 0) {
                terminate_current(sim);
                return -1;
            }

            if (add_overflows(a, b)) {
                terminate_current(sim);
                return -1;
            }

            sim->cpu.reg[reg_x] = a + b;
            sim->cpu.pc++;
            break;
        }

        case 1:
            if (reg_x == 0) {
                terminate_current(sim);
                return -1;
            }

            sim->cpu.reg[reg_x] = ~(sim->cpu.reg[reg_y] & sim->cpu.reg[reg_z]);
            sim->cpu.pc++;
            break;

        case 2: {
            int a = sim->cpu.reg[reg_y];

            if (reg_x == 0) {
                terminate_current(sim);
                return -1;
            }

            if (add_overflows(a, imm)) {
                terminate_current(sim);
                return -1;
            }

            sim->cpu.reg[reg_x] = a + imm;
            sim->cpu.pc++;
            break;
        }

        case 3: {
            int address = sim->cpu.reg[reg_y] + imm;
            int phys_addr = translate(p, address);

            if (reg_x == 0) {
                terminate_current(sim);
                return -1;
            }

            if (phys_addr == -1) {
                terminate_current(sim);
                return -1;
            }

            sim->cpu.reg[reg_x] = sim->memory[phys_addr];
            sim->cpu.pc++;
            break;
        }

        case 4: {
            int address = sim->cpu.reg[reg_y] + imm;
            int phys_addr = translate(p, address);

            if (phys_addr == -1) {
                terminate_current(sim);
                return -1;
            }

            sim->memory[phys_addr] = sim->cpu.reg[reg_x];
            sim->cpu.pc++;
            break;
        }

        case 5:
            if (sim->cpu.reg[reg_x] == sim->cpu.reg[reg_y]) {
                sim->cpu.pc = imm;
            } else {
                sim->cpu.pc++;
            }
            break;

        case 6: {
            int next_pc = sim->cpu.pc + 1;
            int target = sim->cpu.reg[reg_x];

            if (reg_y == 0) {
                terminate_current(sim);
                return -1;
            }

            sim->cpu.reg[reg_y] = next_pc;
            sim->cpu.pc = target;
            break;
        }

        case 7:
            terminate_current(sim);
            return 1;

        default:
            terminate_current(sim);
            return -1;
    }

    if (sim->head != NULL) {
        sim->head->time_used++;

        if (sim->head->time_used >= sim->timeslice) {
            save_cpu(sim);
            rotate_queue(sim);
        }
    }

    return 0;
}

void run_program(Simulator *sim) {
    int result;

    while (sim->head != NULL) {
        result = step(sim);

        if (result == -1) {
            printf("Runtime Error\n");
        }
    }
}

void print_word(int word) {
    printf("%02x%02x%02x%02x\n",
           word & 0xff,
           (word >> 8) & 0xff,
           (word >> 16) & 0xff,
           (word >> 24) & 0xff);
}

void print_mem(Simulator *sim) {
    int i;

    for (i = 0; i < sim->mem_size; i++) {
        print_word(sim->memory[i]);
    }
}

void print_reg(Simulator *sim) {
    int i;

    for (i = 0; i < 16; i++) {
        print_word(sim->cpu.reg[i]);
    }
}

void print_pc(Simulator *sim) {
    print_word(sim->cpu.pc);
}

void print_ir(Simulator *sim) {
    print_word(sim->cpu.ir);
}

void print_jobs(Simulator *sim) {
    Process *curr;
    int first = 1;
    int stack_addr;

    curr = sim->head;

    while (curr != NULL) {
        if (!first) {
            printf("\n");
        }

        stack_addr = curr->start + curr->size - 1;

        printf("Process ID: %d\n", curr->id);
        printf("Process Name: %s\n", curr->name);

        printf("Code Address: ");
        print_word(curr->start);

        printf("Stack Address: ");
        print_word(stack_addr);

        first = 0;
        curr = curr->next;
    }
}

void init_simulator(Simulator *sim, int mem_size, int stack_size, int timeslice) {
    int i;

    sim->mem_size = mem_size;
    sim->stack_size = stack_size;
    sim->timeslice = timeslice;

    sim->memory = malloc(sizeof(int) * mem_size);
    if (sim->memory == NULL) {
        return;
    }

    for (i = 0; i < mem_size; i++) {
        sim->memory[i] = 0;
    }

    for (i = 0; i < 16; i++) {
        sim->cpu.reg[i] = 0;
    }

    sim->cpu.pc = 0;
    sim->cpu.ir = 0;

    sim->head = NULL;
    sim->tail = NULL;

    sim->next_id = 0;
}

int kill_process(Simulator *sim, int id) {
    Process *curr;
    Process *prev;
    int i;
    int removed_head = 0;

    curr = sim->head;
    prev = NULL;

    while (curr != NULL) {
        if (curr->id == id) {
            if (prev == NULL) {
                sim->head = curr->next;
                removed_head = 1;
            } else {
                prev->next = curr->next;
            }

            if (curr == sim->tail) {
                sim->tail = prev;
            }

            for (i = 0; i < curr->size; i++) {
                sim->memory[curr->start + i] = 0;
            }

            free(curr);

            if (removed_head && sim->head != NULL) {
                dispatch(sim);
            }

            return 1;
        }

        prev = curr;
        curr = curr->next;
    }

    return 0;
}

void discard_rest_of_token() {
    int ch;

    while ((ch = getchar()) != EOF) {
        if (ch == ' ' || ch == '\t' || ch == '\n') {
            break;
        }
    }
}

void shell_loop(Simulator *sim) {
    char command[256];
    int running = 1;

    while (running) {
        printf("> ");

        if (scanf("%255s", command) != 1) {
            break;
        }

        if (strcmp(command, "exit") == 0) {
            running = 0;
        }
        else if (strcmp(command, "mem") == 0) {
            print_mem(sim);
        }
        else if (strcmp(command, "reg") == 0) {
            print_reg(sim);
        }
        else if (strcmp(command, "pc") == 0) {
            print_pc(sim);
        }
        else if (strcmp(command, "ir") == 0) {
            print_ir(sim);
        }
        else if (strcmp(command, "jobs") == 0) {
            print_jobs(sim);
        }
        else if (strcmp(command, "step") == 0) {
            if (step(sim) == -1) {
                printf("Runtime Error\n");
            }
        }
        else if (strcmp(command, "run") == 0) {
            run_program(sim);
        }
        else if (strcmp(command, "load") == 0) {
            char filename[256];

            if (scanf("%255s", filename) != 1) {
                printf("Command Error\n");
            } else {
                if (!load_program(sim, filename)) {
                    printf("File Error\n");
                }
            }
        }
        else if (strcmp(command, "kill") == 0) {
            char id_text[256];
            int id;
            int valid = 1;
            int i;

            if (scanf("%255s", id_text) != 1) {
                printf("ID Error\n");
            } else {
                if (strlen(id_text) == 255) {
                    discard_rest_of_token();
                    valid = 0;
                }

                for (i = 0; id_text[i] != '\0'; i++) {
                    if (id_text[i] < '0' || id_text[i] > '9') {
                        valid = 0;
                    }
                }

                if (!valid) {
                    printf("ID Error\n");
                } else {
                    id = atoi(id_text);

                    if (!kill_process(sim, id)) {
                        printf("ID Error\n");
                    }
                }
            }
        }
        else {
            printf("Command Error\n");
        }
    }
}

int main(int argc, char *argv[]) {
    Simulator sim;
    int mem_size;
    int stack_size;
    int timeslice;

    if (argc != 4 ||
        !is_positive_integer(argv[1]) ||
        !is_positive_integer(argv[2]) ||
        !is_positive_integer(argv[3])) {
        printf("Argument Error\n");
        return 1;
    }

    mem_size = atoi(argv[1]);
    stack_size = atoi(argv[2]);
    timeslice = atoi(argv[3]);

    init_simulator(&sim, mem_size, stack_size, timeslice);

    if (sim.memory == NULL) {
        return 1;
    }

    shell_loop(&sim);

    free(sim.memory);
    return 0;
}