#include "assembler.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

char *copy_string(const char *src) {
    size_t len = strlen(src);
    char *dest = malloc(len + 1);

    if (dest == NULL) {
        return NULL;
    }

    strcpy(dest, src);
    return dest;
}

// Pre: c is defined.
// Post: returns 1 if c is a space, tab, or carriage return; otherwise returns 0.
int is_space_char(char c) {
    return (c == ' ' || c == '\t' || c == '\r');
}

// Pre: c is defined.
// Post: returns 1 if c is a letter (a–z or A–Z); otherwise returns 0.
int is_letter_char(char c) {
    return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'));
}

// Pre: c is defined.
// Post: returns 1 if c is a digit (0–9); otherwise returns 0.
int is_digit_char(char c) {
    return (c >= '0' && c <= '9');
}

// Pre: instruction is defined, and kind_out and opcode_out are declared.
// Post: returns 1 and sets kind_out and opcode_out if instruction is valid; otherwise returns 0.
int lookup_opcode(const char *instruction, StatementKind *kind_out, int *opcode_out) {
    if (strcmp(instruction, "add") == 0) {
        *kind_out = STMT_RTYPE;
        *opcode_out = 0;
        return 1;
    }

    if (strcmp(instruction, "nand") == 0) {
        *kind_out = STMT_RTYPE;
        *opcode_out = 1;
        return 1;
    }

    if (strcmp(instruction, "addi") == 0) {
        *kind_out = STMT_ITYPE;
        *opcode_out = 2;
        return 1;
    }

    if (strcmp(instruction, "lw") == 0) {
        *kind_out = STMT_ITYPE;
        *opcode_out = 3;
        return 1;
    }

    if (strcmp(instruction, "sw") == 0) {
        *kind_out = STMT_ITYPE;
        *opcode_out = 4;
        return 1;
    }

    if (strcmp(instruction, "beq") == 0) {
        *kind_out = STMT_ITYPE;
        *opcode_out = 5;
        return 1;
    }

    if (strcmp(instruction, "jalr") == 0) {
        *kind_out = STMT_JTYPE;
        *opcode_out = 6;
        return 1;
    }

    if (strcmp(instruction, "halt") == 0) {
        *kind_out = STMT_OTYPE;
        *opcode_out = 7;
        return 1;
    }

    return 0;
}

// Pre: name is defined, and reg_out is declared.
// Post: returns 1 and sets reg_out to the register number if name is valid; otherwise returns 0.
int lookup_register(const char *name, int *reg_out) {
    if (strcmp(name, "$zero") == 0) {
        *reg_out = 0;
        return 1;
    }

    if (strcmp(name, "$at") == 0) {
        *reg_out = 1;
        return 1;
    }

    if (strcmp(name, "$v0") == 0) {
        *reg_out = 2;
        return 1;
    }

    if (strcmp(name, "$a0") == 0) {
        *reg_out = 3;
        return 1;
    }

    if (strcmp(name, "$a1") == 0) {
        *reg_out = 4;
        return 1;
    }

    if (strcmp(name, "$a2") == 0) {
        *reg_out = 5;
        return 1;
    }

    if (strcmp(name, "$t0") == 0) {
        *reg_out = 6;
        return 1;
    }

    if (strcmp(name, "$t1") == 0) {
        *reg_out = 7;
        return 1;
    }

    if (strcmp(name, "$t2") == 0) {
        *reg_out = 8;
        return 1;
    }

    if (strcmp(name, "$s0") == 0) {
        *reg_out = 9;
        return 1;
    }

    if (strcmp(name, "$s1") == 0) {
        *reg_out = 10;
        return 1;
    }

    if (strcmp(name, "$s2") == 0) {
        *reg_out = 11;
        return 1;
    }

    if (strcmp(name, "$k0") == 0) {
        *reg_out = 12;
        return 1;
    }

    if (strcmp(name, "$sp") == 0) {
        *reg_out = 13;
        return 1;
    }

    if (strcmp(name, "$fp") == 0) {
        *reg_out = 14;
        return 1;
    }

    if (strcmp(name, "$ra") == 0) {
        *reg_out = 15;
        return 1;
    }

    return 0;
}

// Pre: p is defined.
// Post: moves p forward past any spaces, tabs, or carriage returns.
void skip_optional_space(char **p) {
    while (is_space_char(**p)) {
        (*p)++;
    }
}

// Pre: p is defined.
// Post: if there is at least one space, moves p past all spaces and returns 1; otherwise returns 0.
int parse_required_space(char **p) {
    if (!is_space_char(**p)) {
        return 0;
    }

    while (is_space_char(**p)) {
        (*p)++;
    }

    return 1;
}

// Pre: p is defined, and out is declared.
// Post: if a valid identifier, copies it into out, moves p forward, and returns 1; otherwise returns 0.
int parse_identifier(char **p, char **out) {
    char *cursor = *p;
    char *start;
    int length;
    char *result;

    if (!is_letter_char(*cursor)) {
        return 0;
    }

    start = cursor;

    while (is_letter_char(*cursor)) {
        cursor++;
    }

    length = cursor - start;

    result = malloc(length + 1);

    strncpy(result, start, length);
    result[length] = '\0';

    *out = result;
    *p = cursor;
    return 1;
}

// Pre: p is defined, and out is declared.
// Post: if a valid int, then stores it in out, moves p forward, and returns 1; otherwise returns 0.
int parse_decimal(char **p, int *out) {
    char *cursor = *p;
    char *endptr = NULL;
    long long value;
    char temp[MAX_LABEL_LEN];
    int length = 0;

    // Check for optional minus sign
    if (*cursor == '-') {
        temp[length++] = *cursor;
        cursor++;

        if (!is_digit_char(*cursor)) {
            return 0;
        }
    } else if (!is_digit_char(*cursor)) {
        return 0;
    }

    // Read digits
    while (is_digit_char(*cursor)) {
        temp[length++] = *cursor;
        cursor++;
    }

    temp[length] = '\0';

    // Convert string to long long
    value = strtoll(temp, &endptr, 10);

    // Make sure the value fits in a normal int
    if (value < INT_MIN || value > INT_MAX) {
        return 0;
    }

    *out = (int)value;
    *p = cursor;
    return 1;
}

int parse_register(char **p, int *out_reg) {
    char *cursor = *p;
    char temp[MAX_LABEL_LEN];
    int length = 0;

    if (*cursor != '$') {
        return 0;
    }

    while (*cursor != '\0' &&
           *cursor != '\n' &&
           !is_space_char(*cursor) &&
           *cursor != '%') {

        temp[length] = *cursor;
        length++;
        cursor++;
    }

    temp[length] = '\0';

    if (!lookup_register(temp, out_reg)) {
        return 0;
    }

    *p = cursor;
    return 1;
}

int parse_number(char **p,
                 OperandKind *kind_out,
                 int *decimal_out,
                 char **identifier_out) {
    if (**p == '-' || is_digit_char(**p)) {
        if (!parse_decimal(p, decimal_out)) {
            return 0;
        }

        *kind_out = OPERAND_DECIMAL;
        return 1;
    }

    if (is_letter_char(**p)) {
        if (!parse_identifier(p, identifier_out)) {
            return 0;
        }

        *kind_out = OPERAND_IDENTIFIER;
        return 1;
    }

    return 0;
}

int parse_blankline_tail(char **p) {
    skip_optional_space(p);

    if (**p == '%') {
        while (**p != '\0' && **p != '\n') {
            (*p)++;
        }
    }

    if (**p == '\0' || **p == '\n') {
        return 1;
    }

    return 0;
}

int is_blank_or_comment_line(char *line) {
    char *p = line;

    skip_optional_space(&p);

    if (*p == '%') {
        while (*p != '\0' && *p != '\n') {
            p++;
        }
    }

    return (*p == '\0' || *p == '\n');
}

int parse_optional_label(char **p, char **label_out, int *has_label) {
    char *cursor = *p;
    char *temp = NULL;

    *has_label = 0;
    *label_out = NULL;

    if (!parse_identifier(&cursor, &temp)) {
        return 1;
    }

    if (*cursor != ':') {
        free(temp);
        return 1;
    }

    cursor++;

    if (!parse_required_space(&cursor)) {
        free(temp);
        return 0;
    }

    *label_out = temp;
    *has_label = 1;
    *p = cursor;
    return 1;
}

int parse_instruction(char **p, int line_number, int address, Statement *stmt_out) {
    char *instruction = NULL;
    StatementKind kind;
    int opcode;

    if (!parse_identifier(p, &instruction)) {
        return 0;
    }

    if (!lookup_opcode(instruction, &kind, &opcode)) {
        free(instruction);
        return 0;
    }

    free(instruction);

    stmt_out->kind = kind;
    stmt_out->line_number = line_number;
    stmt_out->address = address;
    stmt_out->opcode = opcode;
    stmt_out->reg_a = 0;
    stmt_out->reg_b = 0;
    stmt_out->reg_c = 0;
    stmt_out->operand_kind = OPERAND_DECIMAL;
    stmt_out->decimal_value = 0;
    stmt_out->identifier = NULL;

    switch (kind) {
        case STMT_RTYPE:
            if (!parse_required_space(p)) return 0;
            if (!parse_register(p, &stmt_out->reg_a)) return 0;
            if (!parse_required_space(p)) return 0;
            if (!parse_register(p, &stmt_out->reg_b)) return 0;
            if (!parse_required_space(p)) return 0;
            if (!parse_register(p, &stmt_out->reg_c)) return 0;
            break;

        case STMT_ITYPE:
            if (!parse_required_space(p)) return 0;
            if (!parse_register(p, &stmt_out->reg_a)) return 0;
            if (!parse_required_space(p)) return 0;
            if (!parse_register(p, &stmt_out->reg_b)) return 0;
            if (!parse_required_space(p)) return 0;
            if (!parse_number(p,
                              &stmt_out->operand_kind,
                              &stmt_out->decimal_value,
                              &stmt_out->identifier)) {
                return 0;
            }

            if (stmt_out->operand_kind == OPERAND_DECIMAL) {
                if (stmt_out->decimal_value < -524288 ||
                    stmt_out->decimal_value > 524287) {
                    return 0;
                }
            }
            break;

        case STMT_JTYPE:
            if (!parse_required_space(p)) return 0;
            if (!parse_register(p, &stmt_out->reg_a)) return 0;
            if (!parse_required_space(p)) return 0;
            if (!parse_register(p, &stmt_out->reg_b)) return 0;
            break;

        case STMT_OTYPE:
            break;

        default:
            return 0;
    }

    if (!parse_blankline_tail(p)) {
        return 0;
    }

    return 1;
}

int parse_datum(char **p, int line_number, int address, Statement *stmt_out) {
    if (strncmp(*p, ".word", 5) != 0) {
        return 0;
    }

    if (!is_space_char((*p)[5])) {
        return 0;
    }

    *p += 5;

    if (!parse_required_space(p)) {
        return 0;
    }

    stmt_out->kind = STMT_DATUM;
    stmt_out->line_number = line_number;
    stmt_out->address = address;
    stmt_out->opcode = 0;
    stmt_out->reg_a = 0;
    stmt_out->reg_b = 0;
    stmt_out->reg_c = 0;
    stmt_out->operand_kind = OPERAND_DECIMAL;
    stmt_out->decimal_value = 0;
    stmt_out->identifier = NULL;

    if (!parse_number(p,
                      &stmt_out->operand_kind,
                      &stmt_out->decimal_value,
                      &stmt_out->identifier)) {
        return 0;
    }

    if (!parse_blankline_tail(p)) {
        return 0;
    }

    return 1;
}

int parse_line(char *line,
               int line_number,
               int current_address,
               int *in_data_segment,
               SymbolTable *symbols,
               StatementList *statements) {
    char *p = line;
    char *label = NULL;
    int has_label = 0;
    Statement stmt;

    if (is_blank_or_comment_line(line)) {
        return 1;
    }

    skip_optional_space(&p);

    if (!parse_optional_label(&p, &label, &has_label)) {
        return 0;
    }

    if (*p == '.') {
        if (!parse_datum(&p, line_number, current_address, &stmt)) {
            return 0;
        }
    } else {
        if (*in_data_segment) {
            return 0;
        }

        if (!parse_instruction(&p, line_number, current_address, &stmt)) {
            return 0;
        }
    }

    if (has_label) {
        if (!add_symbol(symbols, label, current_address)) {
            free(label);
            return 0;
        }

        free(label);
    }

    if (!append_statement(statements, &stmt)) {
        return 0;
    }

    if (stmt.kind == STMT_DATUM) {
        *in_data_segment = 1;
    }

    return 1;
}

int first_pass(FILE *input_file, SymbolTable *symbols, StatementList *statements) {
    char line[MAX_LINE_LEN];
    int current_address = 0;
    int line_number = 0;
    int in_data_segment = 0;

    while (fgets(line, sizeof(line), input_file) != NULL) {
        int old_count = statements->count;

        line_number++;

        int len = strlen(line);

        
        if (len > 0 && line[len - 1] != '\n') {
            printf("Syntax Error on line %d\n", line_number);
            return 0;
        }

        if (!parse_line(line,
                        line_number,
                        current_address,
                        &in_data_segment,
                        symbols,
                        statements)) {
            printf("Syntax Error on line %d\n", line_number);
            return 0;
        }

        if (statements->count > old_count) {
            current_address++;
        }
    }

    if (ferror(input_file)) {
        return 0;
    }

    return 1;
}

int init_symbol_table(SymbolTable *table) {
    table->count = 0;
    table->capacity = INITIAL_SYMBOL_CAPACITY;
    table->items = malloc(sizeof(Symbol) * table->capacity);

    return 1;
}

void free_symbol_table(SymbolTable *table) {
    int i;

    for (i = 0; i < table->count; i++) {
        free(table->items[i].name);
    }

    free(table->items);
    table->items = NULL;
    table->count = 0;
    table->capacity = 0;
}

int find_symbol(const SymbolTable *table, const char *name) {
    int i;

    for (i = 0; i < table->count; i++) {
        if (strcmp(table->items[i].name, name) == 0) {
            return i;
        }
    }

    return -1;
}

int add_symbol(SymbolTable *table, const char *name, int address) {
    Symbol *new_items;
    int new_capacity;
    char *name_copy;

    if (find_symbol(table, name) != -1) {
        return 0;
    }

    if (table->count >= table->capacity) {
        new_capacity = table->capacity * 2;
        new_items = realloc(table->items, sizeof(Symbol) * new_capacity);

        if (new_items == NULL) {
            return 0;
        }

        table->items = new_items;
        table->capacity = new_capacity;
    }

    name_copy = copy_string(name);
    if (name_copy == NULL) {
        return 0;
    }

    table->items[table->count].name = name_copy;
    table->items[table->count].address = address;
    table->count++;

    return 1;
}

int init_statement_list(StatementList *list) {
    list->count = 0;
    list->capacity = INITIAL_STATEMENT_CAPACITY;
    list->items = malloc(sizeof(Statement) * list->capacity);

    return 1;
}

void free_statement_list(StatementList *list) {
    int i;

    for (i = 0; i < list->count; i++) {
        free(list->items[i].identifier);
    }

    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

int append_statement(StatementList *list, const Statement *stmt) {
    Statement *new_items;
    int new_capacity;

    if (list->count >= list->capacity) {
        new_capacity = list->capacity * 2;
        new_items = realloc(list->items, sizeof(Statement) * new_capacity);

        if (new_items == NULL) {
            return 0;
        }

        list->items = new_items;
        list->capacity = new_capacity;
    }

    list->items[list->count] = *stmt;
    list->count++;

    return 1;
}

int resolve_operand(const Statement *stmt,
                    const SymbolTable *symbols,
                    int *value_out) {
    int index;

    if (stmt->operand_kind == OPERAND_DECIMAL) {
        *value_out = stmt->decimal_value;
        return 1;
    }

    if (stmt->operand_kind == OPERAND_IDENTIFIER) {
        index = find_symbol(symbols, stmt->identifier);

        if (index == -1) {
            return 0;
        }

        *value_out = symbols->items[index].address;
        return 1;
    }

    return 0;
}

int encode_statement(const Statement *stmt, int resolved_value) {
    int word = 0;

    switch (stmt->kind) {
        case STMT_RTYPE:
            word = ((int)stmt->opcode << 28)
                 | ((int)stmt->reg_a << 24)
                 | ((int)stmt->reg_b << 20)
                 | (int)stmt->reg_c;
            break;

        case STMT_ITYPE:
            word = ((int)stmt->opcode << 28)
                 | ((int)stmt->reg_a << 24)
                 | ((int)stmt->reg_b << 20)
                 | ((int)resolved_value & 0xFFFFF);
            break;

        case STMT_JTYPE:
            word = ((int)stmt->opcode << 28)
                 | ((int)stmt->reg_a << 24)
                 | ((int)stmt->reg_b << 20);
            break;

        case STMT_OTYPE:
            word = ((int)stmt->opcode << 28);
            break;

        case STMT_DATUM:
            word = (int)resolved_value;
            break;
    }

    return word;
}

void print_word_little_endian_hex(int word) {
    int byte0 = word & 0xFF;
    int byte1 = (word >> 8) & 0xFF;
    int byte2 = (word >> 16) & 0xFF;
    int byte3 = (word >> 24) & 0xFF;

    printf("%02x%02x%02x%02x\n", byte0, byte1, byte2, byte3);
}

int second_pass(const SymbolTable *symbols, const StatementList *statements) {
    int i;
    int resolved_value;
    int *words;
    int word;

    words = malloc(sizeof(int) * statements->count);

    for (i = 0; i < statements->count; i++) {
        const Statement *stmt = &statements->items[i];

        switch (stmt->kind) {
            case STMT_RTYPE:
            case STMT_JTYPE:
            case STMT_OTYPE:
                resolved_value = 0;
                break;

            case STMT_ITYPE:
            case STMT_DATUM:
                if (!resolve_operand(stmt, symbols, &resolved_value)) {
                    free(words);
                    printf("Syntax Error on line %d\n", stmt->line_number);
                    return 0;
                }

                if (stmt->kind == STMT_ITYPE) {
                    if (resolved_value < -524288 || resolved_value > 524287) {
                        free(words);
                        printf("Syntax Error on line %d\n", stmt->line_number);
                        return 0;
                    }
                }
                break;

            default:
                free(words);
                printf("Syntax Error on line %d\n", stmt->line_number);
                return 0;
        }

        word = encode_statement(stmt, resolved_value);
        words[i] = word;
    }

    for (i = 0; i < statements->count; i++) {
        print_word_little_endian_hex(words[i]);
    }

    free(words);
    return 1;
}

int run_assembler(FILE *input_file) {
    SymbolTable symbols;
    StatementList statements;

    if (!init_symbol_table(&symbols)) {
        return 0;
    }

    if (!init_statement_list(&statements)) {
        free_symbol_table(&symbols);
        return 0;
    }

    if (!first_pass(input_file, &symbols, &statements)) {
        free_statement_list(&statements);
        free_symbol_table(&symbols);
        return 0;
    }

    if (!second_pass(&symbols, &statements)) {
        free_statement_list(&statements);
        free_symbol_table(&symbols);
        return 0;
    }

    free_statement_list(&statements);
    free_symbol_table(&symbols);
    return 1;
}

int main(int argc, char *argv[]) {
    FILE *input_file;
    int success;

    if (argc != 2) {
        printf("Argument Error\n");
        return 1;
    }

    input_file = fopen(argv[1], "r");
    if (input_file == NULL) {
        printf("File Error\n");
        return 1;
    }

    success = run_assembler(input_file);

    fclose(input_file);

    if (!success) {
        return 1;
    }

    return 0;
}