#ifndef CODEREADER_H
#define CODEREADER_H

#include "bib.h"
#include "memory.h"
#include "cpu.h"

// Fonctions de manipulation de chaînes
char* trim(char* str); // Supprime les espaces inutiles dans une chaîne
int search_and_replace(char** str, HashMap* values); // Recherche et remplace des constantes dans une chaîne

// Fonctions d'analyse et d'allocation
int resolve_constants(ParserResult *result); // Résout les constantes dans les instructions
void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count); // Alloue un segment de code dans la mémoire du CPU

// Fonctions de gestion des instructions
void handle_add(void *src, void *dest); // Gère l'instruction ADD
void handle_cmp(CPU* cpu, void *src, void *dest); // Gère l'instruction CMP
void handle_jmp(CPU *cpu, void *src); // Gère l'instruction JMP
void handle_jz(CPU *cpu, void *src); // Gère l'instruction JZ (Jump if Zero)
void handle_jnz(CPU *cpu, void *src); // Gère l'instruction JNZ (Jump if Not Zero)
void handle_halt(CPU *cpu); // Gère l'instruction HALT
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest); // Fonction générale de gestion des instructions

// Fonctions d'exécution
int execute_instruction(CPU *cpu, Instruction *instr); // Exécute une instruction
Instruction* fetch_next_instruction(CPU *cpu); // Récupère l'instruction suivante
int run_program(CPU *cpu); // Exécute un programme en mode pas à pas

#endif
