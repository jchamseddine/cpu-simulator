#include <stdio.h>
#include <string.h>
#include "bib.h"
#include "memory.h"
#include "cpu.h"
#include "stacksegment.h"


// Supprime tous les espaces au début et à la fin d'une chaîne
char* trim(char* str) {
    // Éliminer les espaces au début
    while(*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r') str++;
    
    // Éliminer les espaces à la fin
    char* end = str + strlen(str) - 1;
    while(end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }
    return str;
}

// Recherche et remplace les clés d'une table de hachage par leurs valeurs dans une chaîne
// Retourne 1 si au moins un remplacement a été effectué, 0 sinon
int search_and_replace(char** str, HashMap* values) {
    // Vérification des paramètres
    if(!str || !*str || !values) return 0;
    
    int replaced = 0;
    char* input = *str;
    
    // Parcours de toutes les entrées de la table de hachage
    for(int i = 0; i < values->size; i++) {
        if(values->table[i].key && values->table[i].key != (void*) -1) {
            char* key = values->table[i].key;
            int value = (int)(long)values->table[i].value;
            
            // Recherche de la clé dans la chaîne
            char* substr = strstr(input, key);
            if(substr) {
                // Préparation du remplacement avec la valeur numérique
                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);
                
                // Calcul des tailles pour l'allocation mémoire
                int key_len = strlen(key);
                int repl_len = strlen(replacement);
                int remain_len = strlen(substr + key_len);
                
                // Création d'une nouvelle chaîne avec le remplacement
                char* new_str = (char*) malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);
                
                // Mise à jour de la référence
                free(input);
                *str = new_str;
                input = new_str;
                
                replaced = 1;
            }
        }
    }
    
    // Nettoyage des espaces si des remplacements ont été effectués
    if(replaced) {
        char* trimmed = trim(input);
        if(trimmed != input) {
            memmove(input, trimmed, strlen(trimmed) + 1);
        }
    }
    
    return replaced;
}


// Résout les références aux emplacements mémoire dans les opérandes des instructions
// Remplace les noms symboliques par leurs adresses numériques
// Retourne 1 si succès, 0 sinon
int resolve_constants(ParserResult *result){
    // Vérification des paramètres
    if(result == NULL || result->code_instructions == NULL) return 0;
    
    Instruction ** code_instruction = result->code_instructions;
    for(int i = 0; i < result->code_count; i++){
        Instruction *instruction = code_instruction[i];
        if(instruction == NULL) continue;
        
        // Résolution des constantes dans le premier opérande
        if(search_and_replace(&instruction->operand1, result->memory_locations)){
            printf("Operand1 changé: %s\n", instruction->operand1);
        }
        
        // Résolution des constantes dans le second opérande
        if(search_and_replace(&instruction->operand2, result->memory_locations)){
            printf("Operand2 changé: %s\n", instruction->operand2);
        }
    }
    return 1;
}

// Alloue un segment de code (CS) dans la mémoire et initialise le registre IP
void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count) {
    MemoryHandler *memory = cpu->memory_handler;

    // Recherche d'un espace mémoire libre suffisant
    Segment *prev = NULL;
    Segment *result = find_free_segment(memory, 0, code_count, &prev);

    if (result == NULL) {
        printf("Il n'y a pas assez d'espace mémoire disponible pour le segment de code\n");
        return;
    }

    // Détermination de l'adresse de début du segment
    int cs_start_pos = (prev == NULL) ? 0 : prev->start + prev->size;

    // Création du segment de code (CS)
    if (create_segment(memory, "CS", cs_start_pos, code_count) == 0) {
        printf("Erreur lors de la création du segment de code\n");
        return;
    }

    // Stockage des instructions dans le segment
    for (int i = 0; i < code_count; i++) {
        store(memory, "CS", i, code_instructions[i]);
    }

    // Initialisation ou réinitialisation du registre IP (Instruction Pointer)
    int *ip = hashmap_get(cpu->context, "IP");
    if (ip == NULL) {
        ip = malloc(sizeof(int));
        if (ip == NULL) {
            printf("Erreur d'allocation pour le registre IP\n");
            return;
        }
        *ip = 0;
        hashmap_insert(cpu->context, "IP", ip);
    } else {
        *ip = 0;
    }
}

// Instruction ADD: Additionne la valeur source à la destination
void handle_add(void *src, void *dest) {
    if (src == NULL || dest == NULL) {
        printf("Erreur : source ou destination est NULL\n");
        return;
    }
    *(int *)dest += *(int *)src;
}

// Instruction CMP: Compare deux valeurs et définit les drapeaux ZF et SF
void handle_cmp(CPU* cpu, void *src, void *dest){
    // Calcul de la différence pour établir les drapeaux
    int result = *(int *)dest - *(int *)src;
    
    // Mise à jour du drapeau zéro (ZF) - 1 si égal, 0 sinon
    int *zf = hashmap_get(cpu->context, "ZF");
    if(zf) {
        *zf = (result == 0) ? 1 : 0;
    }
    
    // Mise à jour du drapeau signe (SF) - 1 si négatif, 0 sinon
    int *sf = hashmap_get(cpu->context, "SF");
    if(sf) {
        *sf = (result < 0) ? 1 : 0;
    }
}

// Instruction JMP: Saut inconditionnel vers l'adresse spécifiée
void handle_jmp(CPU *cpu, void *src) {
    int *ip = hashmap_get(cpu->context, "IP");
    if (ip) {
        *ip = *(int *)src;
    }
}

// Instruction JZ: Saut conditionnel si le drapeau zéro est activé
void handle_jz(CPU *cpu, void *src) {
    int *zf = hashmap_get(cpu->context, "ZF");
    int *ip = hashmap_get(cpu->context, "IP");
    if (zf && *zf == 1 && ip) {
        *ip = *(int *)src;
    }
}

// Instruction JNZ: Saut conditionnel si le drapeau zéro n'est pas activé
void handle_jnz(CPU *cpu, void *src) {
    int *zf = hashmap_get(cpu->context, "ZF");
    int *ip = hashmap_get(cpu->context, "IP");
    if (zf && *zf == 0 && ip) {
        *ip = *(int *)src;
    }
}

// Instruction HALT: Arrête l'exécution en plaçant IP à la fin du segment de code
void handle_halt(CPU *cpu) {
    int *ip = hashmap_get(cpu->context, "IP");
    Segment *cs = hashmap_get(cpu->memory_handler->allocated, "CS");
    if (ip && cs) {
        *ip = cs->start + cs->size;
    }
}

// Instruction PUSH: Empile une valeur sur la pile
void handle_push(CPU *cpu, void* src){
    // Si aucune source n'est spécifiée, utiliser AX par défaut
    if(src == NULL){
        src = hashmap_get(cpu->context, "AX");
    }

    if (src == NULL) {
        printf("Erreur source introuvable pour PUSH\n");
        return;
    }

    // Empiler la valeur
    if (push_value(cpu, *(int *)src) == -1) {
        printf("Erreur impossible d'empiler la valeur\n");
        return;
    }
}

// Instruction POP: Dépile une valeur de la pile vers la destination
void handle_pop(CPU *cpu, void *dest){
    // Si aucune destination n'est spécifiée, utiliser AX par défaut
    if (dest == NULL) {
        dest = hashmap_get(cpu->context, "AX");
    }
    if (dest == NULL) {
        printf("Erreur dest introuvable pour POP\n");
        return;
    }
    
    // Dépiler la valeur
    if (pop_value(cpu, (int *)dest) == -1) {
        printf("Erreur dépiler valeur\n");
        return;
    }
}

// Instruction ALLOC: Alloue un segment extra (ES)
void handle_alloc(CPU *cpu) {
    if (cpu == NULL) {
        printf("Erreur cpu\n");
        return;
    }

    // Allocation du segment ES (la taille est dans AX, la stratégie dans BX)
    if (alloc_es_segment(cpu) == 0) {
        printf("Segment ES alloué\n");
    } else {
        printf("Erreur impossible d'allouer le segment ES\n");
    }
}

// Instruction FREE: Libère le segment extra (ES)
void handle_free(CPU *cpu) {
    if (!cpu) {
        printf("Erreur cpu\n");
        return;
    }

    // Libération du segment ES
    if (free_es_segment(cpu) == 0) {
        printf("Segment ES libéré\n");
    } else {
        printf("Erreur impossible de libérer le segment ES\n");
    }
}

// Fonction centrale de traitement des instructions
// Dispatch vers le gestionnaire approprié selon le mnémonique
// Retourne 1 si succès, 0 si erreur
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    if (strcmp(instr->mnemonic, "MOV") == 0) { 
        // Transfère la valeur source vers la destination
        handle_MOV(cpu, src, dest);
    } else if (strcmp(instr->mnemonic, "ADD") == 0) { 
        // Additionne la source à la destination
        handle_add(src, dest);
    } else if (strcmp(instr->mnemonic, "CMP") == 0) { 
        // Compare deux valeurs et met à jour les drapeaux
        handle_cmp(cpu, src, dest);
    } else if (strcmp(instr->mnemonic, "JMP") == 0) { 
        // Saut inconditionnel
        handle_jmp(cpu, src);
    } else if (strcmp(instr->mnemonic, "JZ") == 0) { 
        // Saut si résultat zéro (ZF=1)
        handle_jz(cpu, src);
    } else if (strcmp(instr->mnemonic, "JNZ") == 0) { 
        // Saut si résultat non-zéro (ZF=0)
        handle_jnz(cpu, src);
    } else if (strcmp(instr->mnemonic, "HALT") == 0) { 
        // Arrêt de l'exécution
        handle_halt(cpu);
    } else if(strcmp(instr->mnemonic, "PUSH") == 0) { 
        // Empile une valeur
        handle_push(cpu, src);
    } else if (strcmp(instr->mnemonic, "POP") == 0) { 
        // Dépile une valeur
        handle_pop(cpu, dest);
    } else if (strcmp(instr->mnemonic, "ALLOC") == 0) { 
        // Alloue un segment ES
        handle_alloc(cpu);
    } else if (strcmp(instr->mnemonic, "FREE") == 0) { 
        // Libère le segment ES
        handle_free(cpu);
    } else {
        printf("Instruction non reconnue : %s \n", instr->mnemonic);
        return 0;
    }
    return 1; 
}

// Exécute une instruction en résolvant les opérandes et en appelant le gestionnaire approprié
// Retourne 1 si succès, 0 si erreur
int execute_instruction(CPU *cpu, Instruction *instr){

    return handle_instruction(cpu, instr, 
                             resolve_addressing(cpu, instr->operand1), 
                             resolve_addressing(cpu, instr->operand2));
}

// Récupère l'instruction à l'adresse actuelle du pointeur d'instruction (IP)
// Incrémente IP pour pointer vers l'instruction suivante
// Retourne l'instruction ou NULL en cas d'erreur
Instruction* fetch_next_instruction(CPU *cpu) {
    // Vérification des paramètres
    if (cpu == NULL || cpu->memory_handler == NULL || cpu->context == NULL) {
        printf("Erreur CPU ou memory ou context invalide\n");
        return NULL;
    }

    // Récupération du pointeur d'instruction
    int *ip = hashmap_get(cpu->context, "IP");
    if (ip == NULL) {
        printf("Erreur Registre IP non trouvé\n");
        return NULL;
    }

    // Récupération du segment de code
    Segment *cs = hashmap_get(cpu->memory_handler->allocated, "CS");
    if (cs == NULL) {
        printf("Erreur Segment de code CS non trouvé\n");
        return NULL;
    }

    // Vérification des limites du segment de code
    if (*ip < cs->start || *ip >= cs->start + cs->size) {
        printf("Erreur : IP hors des limites du segment de code\n");
        return NULL;
    }

    // Chargement de l'instruction depuis la mémoire
    Instruction *instr = (Instruction *)load(cpu->memory_handler, "CS", *ip - cs->start);
    if (!instr) {
        printf("Erreur : Impossible de charger l'instruction à l'adresse IP\n");
        return NULL;
    }

    // Incrémentation du pointeur d'instruction pour la prochaine instruction
    (*ip)++;

    return instr;
}

// Exécute un programme en mode pas à pas interactif
// Affiche l'état du CPU avant et après l'exécution
int run_program(CPU *cpu) {
    // Récupération des pointeurs vers les registres principaux
    int* ax = (int*)hashmap_get(cpu->context, "AX");
    int* bx = (int*)hashmap_get(cpu->context, "BX");
    int* cx = (int*)hashmap_get(cpu->context, "CX");
    int* dx = (int*)hashmap_get(cpu->context, "DX");

    // Affichage des valeurs initiales des registres
    printf("Initial registre valeurs:\n");
    printf("AX = %d\n", *ax);
    printf("BX = %d\n", *bx);
    printf("CX = %d\n", *cx);
    printf("DX = %d\n", *dx);
    printf("\n");
    
    // Affichage de l'état de la mémoire
    Segment *ds = hashmap_get(cpu->memory_handler->allocated, "DS");
    display_memory(cpu->memory_handler);

    // Boucle principale d'exécution
    while (1) {
        // Récupération de la prochaine instruction
        Instruction *instr = fetch_next_instruction(cpu);
        if (!instr) {
            printf("Fin du programme ou erreur lors de la récupération de l'instruction.\n");
            break;
        }

        // Affichage de l'instruction courante
        printf("\nInstruction : %s %s, %s\n", instr->mnemonic, instr->operand1, instr->operand2);

        // Interface utilisateur pour l'exécution pas à pas
        printf("Appuyez sur Entrée pour continuer ou q pour quitter : ");
        char input = getchar();

        switch (input) {
            case 'q':
                printf("Exécution interrompue par l'utilisateur.\n");
                break;

            case '\n':
                // Exécution de l'instruction
                if (!execute_instruction(cpu, instr)) {
                    printf("Erreur lors de l'exécution de l'instruction.\n");
                    break;
                }
                continue;

            default:
                printf("Entrée non reconnue. Appuyez sur Entrée pour continuer ou q pour quitter.\n");
                continue;
        }

        break;
    }

    // Affichage des valeurs finales des registres
    printf("Final registre valeurs:\n");
    printf("AX = %d\n", *ax);
    printf("BX = %d\n", *bx);
    printf("CX = %d\n", *cx);
    printf("DX = %d\n", *dx);

    return 0;
}
