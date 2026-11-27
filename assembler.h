#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <stdio.h>
#include <string.h>

#define MAX_LABEL_LEN 256
#define INITIAL_SYMBOL_CAPACITY 16
#define INITIAL_STATEMENT_CAPACITY 16
#define MAX_LINE_LEN 1024

typedef enum {
    STMT_RTYPE,
    STMT_ITYPE,
    STMT_JTYPE,
    STMT_OTYPE,
    STMT_DATUM
} StatementKind;

typedef enum {
    OPERAND_DECIMAL,
    OPERAND_IDENTIFIER
} OperandKind;

typedef struct {
    char *name;
    int address;
} Symbol;

typedef struct {
    Symbol *items;
    int count;
    int capacity;
} SymbolTable;

typedef struct {
    StatementKind kind;
    int line_number;
    int address;

    int opcode;

    int reg_a;
    int reg_b;
    int reg_c;

    OperandKind operand_kind;
    int decimal_value;
    char *identifier;
} Statement;

typedef struct {
    Statement *items;
    int count;
    int capacity;
} StatementList;

int run_assembler(FILE *input_file);

int init_symbol_table(SymbolTable *table);
void free_symbol_table(SymbolTable *table);
int add_symbol(SymbolTable *table, const char *name, int address);
int find_symbol(const SymbolTable *table, const char *name);

int init_statement_list(StatementList *list);
void free_statement_list(StatementList *list);
int append_statement(StatementList *list, const Statement *stmt);

int is_space_char(char c);
int is_letter_char(char c);
int is_digit_char(char c);

int lookup_opcode(const char *statement, StatementKind *kind_out, int *opcode_out);
int lookup_register(const char *name, int *reg_out);

void skip_optional_space(char **p);
int parse_required_space(char **p);
int parse_identifier(char **p, char **out);
int parse_decimal(char **p, int *out);
int parse_register(char **p, int *out_reg);
int parse_number(char **p,
                 OperandKind *kind_out,
                 int *decimal_out,
                 char **identifier_out);
int parse_blankline_tail(char **p);
int is_blank_or_comment_line(char *line);

int parse_optional_label(char **p, char **label_out, int *has_label);
int parse_instruction(char **p, int line_number, int address, Statement *stmt_out);
int parse_datum(char **p, int line_number, int address, Statement *stmt_out);

int parse_line(char *line,
               int line_number,
               int current_address,
               int *in_data_segment,
               SymbolTable *symbols,
               StatementList *statements);

int first_pass(FILE *input_file, SymbolTable *symbols, StatementList *statements);
int second_pass(const SymbolTable *symbols, const StatementList *statements);

int resolve_operand(const Statement *stmt,
                    const SymbolTable *symbols,
                    int *value_out);
int encode_statement(const Statement *stmt, int resolved_value);
void print_word_little_endian_hex(int word);

char *copy_string(const char *src);

#endif