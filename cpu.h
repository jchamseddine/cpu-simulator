#ifndef CPU_H
#define CPU_H

#include <stdio.h>
#include <string.h>
#include "bib.h"
#include "memory.h"
#include "parser.h"

typedef struct {
    MemoryHandler *memory_handler; 
    HashMap *context; 
    HashMap *constant_pool;
} CPU;

// Initialisation et destruction du CPU
CPU *cpu_init(int memory_size);
void cpu_destroy(CPU *cpu);

// Gestion des segments
void allocate_variables(CPU *cpu, Instruction **data_instructions, int data_count);
void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count);
int alloc_es_segment(CPU *cpu);
int free_es_segment(CPU *cpu);

// Gestion des instructions
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest);
void handle_MOV(CPU *cpu, void *src, void *dest);
void handle_alloc(CPU *cpu);
void handle_free(CPU *cpu);

// Modes d'adressage
void *immediate_addressing(CPU *cpu, const char *operand);
void *register_addressing(CPU *cpu, const char *operand);
void *memory_direct_addressing(CPU *cpu, const char *operand);
void *register_indirect_addressing(CPU *cpu, const char *operand);
void *resolve_addressing(CPU *cpu, const char *operand);

// Fonctions utilitaires
void print_data_segment(CPU *cpu);

#endif