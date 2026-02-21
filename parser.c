#include <stdio.h>
#include <string.h>
#include "bib.h"
#include "memory.h"
#include "parser.h"

static int current_address = 0;

Instruction *parse_data_instruction(const char *line, HashMap *memory_locations){
    Instruction *instruction = (Instruction*)malloc(sizeof(Instruction));
    if(instruction == NULL){
        perror("Erreur lors de l'allocation de la memoire pour l'instruction");
        return NULL;
    }

    // Recuperation du mnemonic
    int i = 0;
    char word[100];
    while (*line != ' ') {
        word[i] = *line;
        line++;
        i++;
    }
    line++;
    word[i] = '\0';
    instruction->mnemonic = strdup(word);

    // Recuperation de l'operande1
    i = 0;
    while (*line != ' ') {
        word[i] = *line;
        line++;
        i++;
    }
    line++;
    word[i] = '\0';
    instruction->operand1 = strdup(word);
    i = 0;

    // Recuperation de l'operande2 avec ajout dans la table des emplacements mémoire
    int len = 0;
    int is_number = 0;
    while (*line != ' ' && *line != '\0') {
        if(*line == ','){
            is_number = 0;
        }
        if(atoi(&(*line)) != 0 && is_number == 0){
            is_number = 1;
            len++;
        }
        word[i] = *line;
        line++;
        i++;
    }
    line++;
    word[i] = '\0';
    instruction->operand2 = strdup(word);
   
    int *address = (int *)malloc(sizeof(int));
    *address = current_address;
    hashmap_insert(memory_locations, instruction->mnemonic, (void *)(address));
    current_address += len; 
    return instruction;
}

Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count){
    Instruction *instruction = (Instruction*)malloc(sizeof(Instruction));
    if(instruction == NULL){
        perror("Erreur lors de l'allocation de la memoire pour l'instruction");
        return NULL;
    }

    // Recuperation du premier mot
    int i = 0;
    char word[100];
    while (*line != ' ' && *line != ':') {
        word[i] = *line;
        line++;
        i++;
    }

    word[i] = '\0';
    // verification si le mot est un label
    if(*line == ':'){
        int *code = (int *)malloc(sizeof(int));
        *code = code_count;
        hashmap_insert(labels, word, (void *)(code));
        line++;
        line++; // Pour aller sur la premiere lettre du mnemonic
        // Recuperation du mnemonic
        i = 0;
        while (*line != ' ') {
            word[i] = *line;
            line++;
            i++;
        }
        line++;
        word[i] = '\0';
        instruction->mnemonic = strdup(word);
    }else{ // Sinon c'est un mnemonic
        instruction->mnemonic = strdup(word);
        line++; // Pour aller sur la premiere lettre du operand1
    }

    // Recuperation de l'operande1
    i = 0;
    while (*line != ',' && *line != ' ') {
        word[i] = *line;
        line++;
        i++;
    }
    word[i] = '\0';
    instruction->operand1 = strdup(word);

    // Recuperation de l'operande2 s'il existe 
    // Verification si l'operande2 existe
    if(*line == ','){
        line++;
        i = 0;
        while (*line != ' ' && *line != '\0') {
            word[i] = *line;
            line++;
            i++;
        }
        line++;
        word[i] = '\0';
        instruction->operand2 = strdup(word);
    }else{
        instruction->operand2 = NULL;
    }
    return instruction;
}

void display_hashmap(HashMap *hashmap){
    for(int i = 0; i < hashmap->size; i++){
        if(hashmap->table[i].key != NULL){
            printf("Key : %s \n", hashmap->table[i].key);
            printf("Value : %d \n", *(int *)(hashmap->table[i].value));
        }
    }
}

ParserResult *parse(const char *filename){
    FILE *file = fopen(filename, "r");
    if(file == NULL){
        perror("Erreur lors de l'ouverture du fichier");
        return NULL;
    }

    ParserResult *result = (ParserResult *)malloc(sizeof(ParserResult));
    if(result == NULL){
        perror("Erreur lors de l'allocation de la memoire pour le resultat du parser");
        fclose(file); // Fermer le fichier avant de retourner
        return NULL;
    }

    result->memory_locations = hashmap_create();
    result->labels = hashmap_create();
    if(result->memory_locations == NULL || result->labels == NULL){
        perror("Erreur lors de la creation des hashmaps");
        return NULL;
    }

    result->data_instructions = (Instruction **)malloc(100 * sizeof(Instruction *));
    result->code_instructions = (Instruction **)malloc(100 * sizeof(Instruction *));
    if(result->data_instructions == NULL || result->code_instructions == NULL){
        perror("Erreur lors de l'allocation de la memoire pour les instructions");
        return NULL;
    }

    int i = 0;
    char line[100];
    if(fgets(line, 100, file) == NULL){
        perror("Erreur lors de la lecture du fichier");
        return NULL;
    }

    if(strcmp(line, ".DATA\n") == 0){
        while(fgets(line, 100, file) != NULL && strcmp(line, ".CODE\n") != 0){
            result->data_instructions[i] = parse_data_instruction(line, result->memory_locations);
            if(result->data_instructions[i] == NULL){
                perror("Erreur lors de l'analyse de l'instruction de données");
                // Libérer les ressources allouées avant de retourner
                for(int j = 0; j < i; j++) free(result->data_instructions[j]);
                return NULL;
            }
            i++;
        }
        result->data_count = i;
        i = 0;
        while(fgets(line, 100, file) != NULL){
            result->code_instructions[i] = parse_code_instruction(line, result->labels, i);
            if(result->code_instructions[i] == NULL){
                perror("Erreur lors de l'analyse de l'instruction de code");
                return NULL;
            }
            i++;
        }
        result->code_count = i;
    }
    fclose(file);
    return result;
}

void free_parser_result(ParserResult *result) {
    if (result == NULL) return;

    for (int i = 0; i < result->data_count; i++) {
        free(result->data_instructions[i]->mnemonic);
        free(result->data_instructions[i]->operand1);
        free(result->data_instructions[i]->operand2);
        free(result->data_instructions[i]);
    }
    free(result->data_instructions);

    for (int i = 0; i < result->code_count; i++) {
        free(result->code_instructions[i]->mnemonic);
        free(result->code_instructions[i]->operand1);
        free(result->code_instructions[i]->operand2);
        free(result->code_instructions[i]);
    }
    free(result->code_instructions);

    hashmap_destroy(result->memory_locations);
    hashmap_destroy(result->labels);
    free(result);
}

/*
int main(){
    ParserResult *result = parse("test.txt");
    if(result == NULL){
        perror("Erreur lors de l'analyse du fichier");
        return 1;
    }

    printf("Instructions de données : \n");
    for(int i = 0; i < result->data_count; i++){
        printf("Mnemonic : %s \n", result->data_instructions[i]->mnemonic);
        printf("Operand1 : %s \n", result->data_instructions[i]->operand1);
        printf("Operand2 : %s \n", result->data_instructions[i]->operand2);
    }

    printf("Instructions de code : \n");
    for(int i = 0; i < result->code_count; i++){
        printf("Mnemonic : %s \n", result->code_instructions[i]->mnemonic);
        printf("Operand1 : %s \n", result->code_instructions[i]->operand1);
        printf("Operand2 : %s \n", result->code_instructions[i]->operand2);
    }

    display_hashmap(result->memory_locations);
    display_hashmap(result->labels);

    free_parser_result(result); // Libérer la mémoire allouée pour result
    return 0;
}
*/