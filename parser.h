#ifndef PARSER_H
#define PARSER_H
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "memory.h"
#include "bib.h"

typedef struct {
    char * mnemonic ;
    char * operand1 ;
    char * operand2 ;
} Instruction;

typedef struct {
    Instruction** data_instructions;  // Tableau d'instructions .DATA
    int data_count;                   // Nombre d'instructions .DATA
    Instruction** code_instructions;  // Tableau d'instructions .CODE
    int code_count;                   // Nombre d'instructions .CODE
    HashMap* labels;                  // Table des labels
    HashMap* memory_locations;        // Table des emplacements mémoire
} ParserResult;

// Fonctions d'analyse et de parsing
Instruction *parse_data_instruction(const char *line, HashMap *memory_locations); // Analyse une instruction de données
Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count); // Analyse une instruction de code
void display_hashmap(HashMap *hashmap); // Affiche le contenu d'une table de hachage
ParserResult *parse(const char *filename); // Analyse un fichier complet
void free_parser_result(ParserResult *result); // Libère la mémoire allouée pour le résultat du parsing

#endif
