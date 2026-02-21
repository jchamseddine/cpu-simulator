#include <stdio.h>
#include <string.h>
#include "bib.h"
#include "memory.h"
#include <regex.h>
#include "parser.h"
#include "cpu.h"

// Initialise une nouvelle instance de CPU avec la taille mémoire spécifiée
// Crée les structures de données, les registres et le segment de pile
// Retourne le pointeur vers le CPU ou NULL en cas d'échec
CPU *cpu_init(int memory_size){
    // 1. Allocation de la structure CPU
    CPU *cpu = (CPU*)malloc(sizeof(CPU));
    if(cpu == NULL){
        printf("Erreur allocation CPU \n");
        return NULL;
    }

    // 2. Initialisation du gestionnaire de mémoire
    cpu->memory_handler = memory_init(memory_size);
    if(cpu->memory_handler ==  NULL){
        printf("Erreur allocation Memory handle du cpu \n");
        free(cpu);
        return NULL; 
    }

    // 3. Création des tables de hachage
    // 3.1 Table pour les variables contextuelles (registres)
    cpu->context = hashmap_create();
    if(cpu->context == NULL){
        printf("Erreur creation cpu context \n");
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }

    // 3.2 Table pour les constantes
    cpu->constant_pool = hashmap_create();
    if(cpu->constant_pool == NULL){
        printf("Erreur creation cpu constant_pool \n");
        hashmap_destroy(cpu->context);
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }
    
    // 4. Initialisation des registres
    // 4.1 Registres généraux (AX, BX, CX, DX) à 0
    int *ax = malloc(sizeof(int));
    int *bx = malloc(sizeof(int));
    int *cx = malloc(sizeof(int));
    int *dx = malloc(sizeof(int));
    if(!ax || !bx || !cx || !dx) {
        printf("Erreur allocation registres généraux\n");
        free(ax); free(bx); free(cx); free(dx);
        hashmap_destroy(cpu->constant_pool);
        hashmap_destroy(cpu->context);
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }
    *ax = 0; *bx = 0; *cx = 0; *dx = 0;
    hashmap_insert(cpu->context, "AX", ax);
    hashmap_insert(cpu->context, "BX", bx);
    hashmap_insert(cpu->context, "CX", cx);
    hashmap_insert(cpu->context, "DX", dx);

    // 4.2 Registres de drapeaux (IP, ZF, SF) à 0
    int *ip = malloc(sizeof(int));
    int *zf = malloc(sizeof(int));
    int *sf = malloc(sizeof(int));
    if(!ip || !zf || !sf) {
        printf("Erreur allocation registres spéciaux\n");
        free(ip); free(zf); free(sf);
        hashmap_destroy(cpu->constant_pool);
        hashmap_destroy(cpu->context);
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }
    *ip = 0; *zf = 0; *sf = 0;
    hashmap_insert(cpu->context, "IP", ip);
    hashmap_insert(cpu->context, "ZF", zf);
    hashmap_insert(cpu->context, "SF", sf);

    // 4.3 Registres de pile (SP, BP) à 0
    int *sp = malloc(sizeof(int));
    int *bp = malloc(sizeof(int));
    if(!sp || !bp) {
        printf("Erreur allocation registres de pile\n");
        free(sp); free(bp);
        hashmap_destroy(cpu->constant_pool);
        hashmap_destroy(cpu->context);
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }
    *sp = 0; *bp = 0;
    hashmap_insert(cpu->context, "SP", sp);
    hashmap_insert(cpu->context, "BP", bp);

    // 4.4 Registre segment ES à -1 (non alloué)
    int *es = malloc(sizeof(int));
    if(!es) {
        printf("Erreur allocation registre ES\n");
        free(es);
        hashmap_destroy(cpu->constant_pool);
        hashmap_destroy(cpu->context);
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }
    *es = -1;
    hashmap_insert(cpu->context, "ES", es);

    // 5. Création du segment de pile (SS) à la fin de la mémoire
    if (!create_segment(cpu->memory_handler, "SS", memory_size - 128, 128)) {
        printf("Erreur création du segment de pile 'SS'\n");
        hashmap_destroy(cpu->constant_pool);
        hashmap_destroy(cpu->context);
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }

    return cpu;
}

// Libère toutes les ressources allouées par le CPU
void cpu_destroy(CPU *cpu){
    // 1. Nettoie le pool de constantes: libère chaque valeur non-TOMBSTONE
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (cpu->constant_pool->table[i].key != NULL && 
            cpu->constant_pool->table[i].value != NULL && 
            cpu->constant_pool->table[i].value != TOMBSTONE) {
            free(cpu->constant_pool->table[i].value);
        }
    }
    hashmap_destroy(cpu->constant_pool);
    
    // 2. Nettoie le contexte: libère tous les registres et variables
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (cpu->context->table[i].key != NULL && 
            cpu->context->table[i].value != NULL && 
            cpu->context->table[i].value != TOMBSTONE) {
            free(cpu->context->table[i].value);
        }
    }
    hashmap_destroy(cpu->context);
    
    // 3. Nettoie les segments mémoire alloués
    HashMap* allocated = cpu->memory_handler->allocated;
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (allocated->table[i].key != NULL && 
            allocated->table[i].value != NULL && 
            allocated->table[i].value != TOMBSTONE &&
            strcmp(allocated->table[i].key, "TOMBSTONE") != 0) {
            
            Segment* segment = (Segment*)allocated->table[i].value;
            // Libère le contenu du segment (valeurs stockées)
            for (int j = 0; j < segment->size; j++) {
                void* value = *(cpu->memory_handler->memory + segment->start + j);
                if (value != NULL) {
                    free(value);
                    *(cpu->memory_handler->memory + segment->start + j) = NULL;
                }
            }
            // Libère la structure du segment
            free(segment);
        }
    }
    
    hashmap_destroy(cpu->memory_handler->allocated);
    
    // 4. Libère la liste des segments libres
    Segment* seg = cpu->memory_handler->free_list;
    while (seg) {
        Segment* tmp = seg;
        seg = seg->next;
        free(tmp);
    }
    
    // 5. Libère le gestionnaire de mémoire et la structure CPU
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu);
}

// Stocke une donnée dans un segment mémoire
// handler: le gestionnaire de mémoire
// segment_name: nom du segment (DS, CS, SS, ES)
// pos: position relative dans le segment
// data: pointeur vers la donnée à stocker
void store(MemoryHandler *handler, const char *segment_name, int pos, void *data){
    // Récupération du segment depuis la table des segments alloués
    HashMap* hashmap = handler->allocated;
    Segment *segment = hashmap_get(hashmap, segment_name);
    
    // Vérifications de validité
    if(segment == NULL){
        printf("Le segment n'existe pas \n");
        return;
    }
    if(segment->size <= pos){
        printf("La position est hors du segment");
        return;
    }
    
    // Calcul de la position absolue et stockage de la donnée
    int new_pos = pos + segment->start;
    *(handler->memory + new_pos) = data;
}

// Charge une donnée depuis un segment mémoire
// handler: le gestionnaire de mémoire
// segment_name: nom du segment (DS, CS, SS, ES)
// pos: position relative dans le segment
// Retourne: pointeur vers la donnée ou NULL si erreur
void *load(MemoryHandler *handler, const char *segment_name, int pos){
    // Récupération du segment depuis la table des segments alloués
    HashMap* hashmap = handler->allocated;
    Segment *segment = hashmap_get(hashmap, segment_name);
    
    // Vérifications de validité
    if(segment == NULL){
        printf("Le segment n'existe pas \n");
        return NULL;
    }
    if(segment->size <= pos){
        printf("La position est hors du segment");
        return NULL;
    }
    
    // Calcul de la position absolue et récupération de la donnée
    int new_pos = pos + segment->start;
    return *(handler->memory + new_pos);
}

// Alloue un segment de données (DS) et y place les variables définies
// cpu: instance du CPU
// data_instructions: tableau d'instructions de données (.DATA)
// data_count: nombre d'instructions de données
void allocate_variables(CPU *cpu, Instruction** data_instructions, int data_count){
    MemoryHandler* memory = cpu->memory_handler;
    
    // 1. Calcul de la taille totale nécessaire pour le segment de données
    int size = 0;
    for(int i = 0; i < data_count; i++){
        Instruction *instruction = data_instructions[i];
        char* data = instruction->operand2;
        
        // Compte le nombre de valeurs (séparées par des virgules)
        while (*data != '\0') {
            if(*data == ',') {
                size++;
            }
            data++;
        }
        size++; // Pour la dernière valeur
    }
    
    // 2. Recherche d'un segment libre suffisant
    Segment *prev = NULL;
    Segment* result = find_free_segment(memory, 0, size, &prev);
    if(result == NULL){
        printf("Il n'y a pas assez d'espace mémoire disponible\n");
        return;
    }
    
    // 3. Calcul de la position de début du segment
    int ds_start_pos = (prev == NULL) ? 0 : prev->start + prev->size;
    
    // 4. Création du segment de données (DS)
    if(create_segment(memory, "DS", ds_start_pos, size) == 0) {
        printf("Erreur création segment\n");
        return;
    }

    // 5. Initialisation des données dans le segment
    int data_pos = 0; // Position courante dans le segment
    for(int i = 0; i < data_count; i++){
        Instruction *instruction = data_instructions[i];
        char* data = instruction->operand2;
        char temp[100]; // Buffer temporaire pour chaque valeur
        int temp_index = 0;
        
        // Parcours des caractères de l'opérande
        while (*data != '\0') {
            if(*data != ','){ // Accumulation des chiffres
                temp[temp_index++] = *data;
                temp[temp_index] = '\0';
            } else { // Fin d'une valeur (virgule)
                // Conversion en entier et stockage
                int *value = (int*)malloc(sizeof(int));
                if(value == NULL) {
                    printf("Erreur d'allocation pour la valeur\n");
                    return;
                }
                *value = atoi(temp);
                store(memory, "DS", data_pos, value);
                data_pos++;
                
                // Réinitialisation du buffer
                temp_index = 0;
                temp[0] = '\0';
            }
            data++;
        }
        
        // Traitement de la dernière valeur (après la dernière virgule)
        if(temp_index > 0) {
            int *value = (int*)malloc(sizeof(int));
            if(value == NULL) {
                printf("Erreur d'allocation pour la dernière valeur\n");
                return;
            }
            *value = atoi(temp);
            store(memory, "DS", data_pos, value);
            data_pos++;
        }
    }
}

// Affiche le contenu des segments de mémoire alloués
// cpu: instance du CPU dont on veut afficher la mémoire
void print_data_segment(CPU *cpu) {
    MemoryHandler *memory = cpu->memory_handler;
    HashMap *hashmap = memory->allocated;
    
    // Parcours de tous les segments dans la table d'allocation
    for (int i = 0; i < hashmap->size; i++) {
        // Vérification que l'entrée est valide (pas un TOMBSTONE)
        if (hashmap->table[i].value && 
            hashmap->table[i].key != NULL && 
            strcmp(hashmap->table[i].key, "TOMBSTONE") != 0) {
            
            // Affichage du nom du segment
            printf("Key : %s \n", hashmap->table[i].key);
            Segment *seg = (Segment *)(hashmap->table[i].value);
            
            // Affichage de toutes les valeurs du segment
            for (int j = 0; j < seg->size; j++) {
                void *data = *(memory->memory + seg->start + j);
                if (data != NULL) {
                    printf("Value : %d \n", *(int *)(data));
                } else {
                    printf("Value : NULL \n");
                }
            }
        }
    }
}

// Vérifie si une chaîne correspond à un motif d'expression régulière
// pattern: l'expression régulière à utiliser
// string: la chaîne à vérifier
// Retourne: 1 si correspondance, 0 sinon
int matches(const char *pattern, const char *string) {
    regex_t regex;
    int result;

    // Compilation de l'expression régulière
    result = regcomp(&regex, pattern, REG_EXTENDED);
    if (result) {
        fprintf(stderr, "Échec de compilation regex pour le motif: %s\n", pattern);
        return 0;
    }

    // Exécution de la comparaison
    result = regexec(&regex, string, 0, NULL, 0);
    
    // Libération des ressources
    regfree(&regex);

    return (result == 0); // 0 signifie correspondance trouvée
}

// Mode d'adressage immédiat - Traitement d'une valeur numérique directe
// Exemple: "42" → pointeur vers la valeur 42
// Retourne un pointeur vers la valeur ou NULL si échec
void *immediate_addressing(CPU *cpu, const char *operand){
    // 1. Vérifier si la valeur existe déjà dans le pool de constantes
    void *resp = hashmap_get(cpu->constant_pool, operand);
    if(resp != NULL){
        return resp;
    }
    
    // 2. Vérifier si l'opérande est un nombre valide
    char* paterne = "^-?[0-9]+$";
    if (matches(paterne, operand) == 0) {
        return NULL; // Format non valide
    }
    
    // 3. Convertir et stocker la valeur dans le pool de constantes
    printf("Stockage de la constante %s dans le pool\n", operand);
    int *value = malloc(sizeof(int));
    if (!value) {
        printf("Erreur d'allocation pour la valeur constante\n");
        return NULL;
    }
    
    *value = atoi(operand);
    int res = hashmap_insert(cpu->constant_pool, operand, value);
    if(!res){
        printf("Erreur d'insertion dans la table de constantes\n");
        free(value);
        return NULL;
    }
    
    return value;
}

// Mode d'adressage registre - Accès à un registre général
// Exemple: "AX" → pointeur vers le registre AX
// Retourne un pointeur vers le registre ou NULL si non trouvé
void *register_addressing(CPU *cpu, const char *operand){
    // 1. Vérifier si l'opérande correspond à un registre général valide
    char* paterne = "^(AX|BX|CX|DX)$";
    if (matches(paterne, operand) == 0) {
        return NULL; // Pas un registre valide
    }

    // 2. Récupérer le pointeur vers le registre
    void *resp = hashmap_get(cpu->context, operand);
    return resp; // Null si non trouvé, sinon pointeur vers le registre
}

// Mode d'adressage mémoire direct - Accès à une position mémoire fixe
// Exemple: "[10]" → valeur stockée à l'adresse 10 du segment de données
// Retourne un pointeur vers la valeur ou NULL si erreur
void *memory_direct_addressing(CPU* cpu, const char *operand){
    // 1. Vérifier si le format correspond à un adressage direct
    char* paterne = "^\\[([0-9]+)\\]$";
    if (matches(paterne, operand) == 0) {
        return NULL; // Format non valide
    }
    
    // 2. Extraire l'adresse numérique entre crochets
    int len = strlen(operand);
    char number[len - 1];
    strncpy(number, operand + 1, len - 2); // Ignorer les crochets
    number[len - 2] = '\0';
    int address = atoi(number);
    
    // 3. Charger la valeur depuis le segment de données
    return load(cpu->memory_handler, "DS", address);
}

// Mode d'adressage indirect par registre - Accès via adresse contenue dans un registre
// Exemple: "[AX]" → valeur à l'adresse stockée dans AX
// Retourne un pointeur vers la valeur ou NULL si erreur
void *register_indirect_addressing(CPU* cpu, const char *operand){
    // 1. Vérifier si le format correspond à un adressage indirect
    char* paterne = "^\\[(AX|BX|CX|DX)\\]$";
    if (matches(paterne, operand) == 0) {
        return NULL; // Format non valide
    }
    
    // 2. Extraire le nom du registre entre crochets
    int len = strlen(operand);
    char regist[len - 1];
    strncpy(regist, operand + 1, len - 2);
    regist[len - 2] = '\0';
    
    // 3. Récupérer la valeur du registre (adresse)
    void* register_ptr = hashmap_get(cpu->context, regist);
    if(register_ptr == NULL){
        printf("Registre %s introuvable\n", regist);
        return NULL;
    }
    
    // 4. Charger la valeur à l'adresse indiquée par le registre
    int address = *(int*)register_ptr;
    return load(cpu->memory_handler, "DS", address);
}

// Instruction MOV: Copie une valeur d'une source vers une destination
// cpu: instance du CPU
// src: pointeur vers la valeur source
// dest: pointeur vers la destination
void handle_MOV(CPU* cpu, void* src, void* dest){
    // Vérification des paramètres
    if (src == NULL || dest == NULL) {
        printf("Erreur : pointeur NULL dans MOV\n");
        return;
    }

    // Copie de la valeur entière
    *(int *)dest = *(int *)src;
}

// Mode d'adressage avec préfixe de segment - Accès à un segment spécifique
// Exemple: "[DS:AX]" → valeur dans DS à l'adresse contenue dans AX
// Retourne un pointeur vers la valeur ou NULL si erreur
void* segment_override_addressing(CPU* cpu, const char* operand){
    // 1. Vérifier si le format correspond à un adressage avec préfixe
    char* pattern = "^\\[(DS|CS|SS|ES):(AX|BX|CX|DX)\\]$";
    if (matches(pattern, operand) == 0) {
        return NULL; // Format non valide
    }

    // 2. Extraire le nom du segment et du registre
    char segment_name[3];  
    char register_name[3]; 
    strncpy(segment_name, operand + 1, 2);  // 2 caractères après '['
    segment_name[2] = '\0';
    strncpy(register_name, operand + 4, 2); // 2 caractères après '['DS:
    register_name[2] = '\0';

    // 3. Récupérer l'adresse contenue dans le registre
    void* register_ptr = hashmap_get(cpu->context, register_name);
    if (register_ptr == NULL) {
        printf("Registre %s introuvable\n", register_name);
        return NULL;
    }
    int address = *(int*)register_ptr;
    
    // 4. Charger la valeur depuis le segment spécifié
    return load(cpu->memory_handler, segment_name, address);
}

// Résout l'adressage d'un opérande en essayant tous les modes d'adressage
// Retourne un pointeur vers la valeur/registre ou NULL si non résolu
void *resolve_addressing(CPU *cpu, const char *operand) {
    // Tentative en mode immédiat (ex: "42")
    void *v = immediate_addressing(cpu, operand);
    if(v != NULL) return v;
    
    // Tentative en mode registre (ex: "AX")
    v = register_addressing(cpu, operand);
    if(v != NULL) return v;
    
    // Tentative en mode mémoire direct (ex: "[10]")
    v = memory_direct_addressing(cpu, operand);
    if(v != NULL) return v;
    
    // Tentative en mode indirect par registre (ex: "[AX]")
    v = register_indirect_addressing(cpu, operand);
    if(v != NULL) return v;
    
    // Tentative en mode préfixe de segment (ex: "[DS:AX]")
    v = segment_override_addressing(cpu, operand);
    if(v != NULL) return v;
    
    // Aucun mode d'adressage ne correspond
    return NULL;
}

// Alloue un segment extra (ES) et l'initialise avec des valeurs à zéro
// cpu: instance du CPU
// Utilise: AX (taille du segment), BX (stratégie d'allocation)
// Modifie: ZF (0=succès, 1=échec), ES (adresse du segment ou -1)
// Retourne: 0 si succès, -1 si échec
int alloc_es_segment(CPU *cpu) {
    // 1. Validation des paramètres d'entrée
    if (cpu == NULL) {
        printf("Erreur CPU invalide\n");
        return -1;
    }

    // 2. Récupération des registres nécessaires
    int *ax = hashmap_get(cpu->context, "AX"); // Taille du segment
    int *bx = hashmap_get(cpu->context, "BX"); // Stratégie d'allocation
    int *zf = hashmap_get(cpu->context, "ZF"); // Drapeau ZF
    int *es = hashmap_get(cpu->context, "ES"); // Registre ES

    if (ax == NULL || bx == NULL || zf == NULL || es == NULL) {
        printf("Erreur registres introuvables\n");
        return -1;
    }

    // 3. Vérifier si un segment ES existe déjà et le libérer si nécessaire
    if (*es != -1) {
        free_es_segment(cpu);
    }

    // 4. Validation de la taille demandée
    if (*ax <= 0) {
        printf("Erreur : Taille invalide\n");
        *zf = 1; // Échec de l'allocation
        return -1;
    }

    // 5. Trouver un espace mémoire libre selon la stratégie demandée
    int addresse = find_free_address_strategy(cpu->memory_handler, *ax, *bx);
    if (addresse == -1) {
        printf("Erreur : Aucun segment libre trouvé\n");
        *zf = 1;
        return -1;
    }

    // 6. Créer le segment ES
    if (!create_segment(cpu->memory_handler, "ES", addresse, *ax)) {
        printf("Erreur : Échec de la création du segment 'ES'\n");
        *zf = 1; 
        return -1;
    }
    
    // 7. Initialiser le segment avec des valeurs
    // Tableau pour stocker les pointeurs vers les valeurs allouées
    void **allocated_values = NULL;
    int i = 0;  // Variable pour suivre l'index en cas d'erreur
    
    // Allouer le tableau
    allocated_values = (void**)calloc(*ax, sizeof(void*));
    if (!allocated_values) {
        printf("Erreur : Échec d'allocation du tableau de suivi\n");
        // Nettoyer
        remove_segment(cpu->memory_handler, "ES");
        *zf = 1;
        return -1;
    }
    
    // Initialiser le segment avec des valeurs
    for (i = 0; i < *ax; i++) {
        // Allocation d'un bloc de mémoire pour stocker un entier
        int *value = (int *)malloc(sizeof(int)); 
        
        // Si l'allocation échoue, on sort de la boucle
        if (!value) {
            printf("Erreur : Échec d'allocation mémoire pour la valeur %d\n", i);
            break; // On sortira pour nettoyer
        }
        
        // Initialiser à zéro, stocker dans le segment, et enregistrer le pointeur
        *value = 0;
        store(cpu->memory_handler, "ES", i, value);
        allocated_values[i] = value;
    }
    
    // Vérifier si nous avons réussi à tout allouer
    if (i < *ax) {
        // Échec d'allocation, nettoyage
        for (int j = 0; j < i; j++) {
            if (allocated_values[j]) {
                free(allocated_values[j]);
                // Important: mettre à NULL dans la mémoire pour éviter le double free
                *(cpu->memory_handler->memory + addresse + j) = NULL;
            }
        }
        
        // Libérer le tableau
        free(allocated_values);
        
        // Supprimer le segment ES
        Segment *es_segment = hashmap_get(cpu->memory_handler->allocated, "ES");
        if (es_segment) {
            hashmap_remove(cpu->memory_handler->allocated, "ES");
            free(es_segment);
        }
        
        remove_segment(cpu->memory_handler, "ES");
        *zf = 1;
        return -1;
    }
    
    // Libérer le tableau de suivi (les valeurs elles-mêmes sont toujours référencées dans la mémoire)
    free(allocated_values);
    
    // 8. Finaliser l'opération
    *es = addresse;
    *zf = 0;
    return 0;
}

// Libère le segment extra (ES) et ses ressources
// cpu: instance du CPU
// Modifie: ES (-1 pour indiquer segment non alloué)
// Retourne: 0 si succès, -1 si échec
int free_es_segment(CPU *cpu) {
    // 1. Validation des paramètres d'entrée
    if (cpu == NULL) {
        printf("Erreur CPU invalide\n");
        return -1;
    }

    // 2. Vérifier si le segment ES existe 
    int *es = hashmap_get(cpu->context, "ES");
    if (!es || *es == -1) {
        printf("Erreur segment ES non trouvé\n");
        return -1;
    }

    // 3. Récupérer les informations du segment
    Segment *es_segment = hashmap_get(cpu->memory_handler->allocated, "ES");
    if (!es_segment) {
        printf("Erreur : Segment 'ES' introuvable dans la table d'allocation\n");
        return -1;
    }

    int start_address = es_segment->start;
    int segment_size = es_segment->size;

    // 4. Libérer toutes les valeurs stockées dans le segment
    for (int i = 0; i < segment_size; i++) {
        void *value = *(cpu->memory_handler->memory + start_address + i);
        if (value != NULL) {
            free(value);
            // Mettre à NULL pour éviter les double free
            *(cpu->memory_handler->memory + start_address + i) = NULL;
        }
    }

    // 5. Supprimer le segment ES du hashmap et libérer sa structure
    hashmap_remove(cpu->memory_handler->allocated, "ES");
    free(es_segment);

    // 6. Ajouter le segment à la liste des segments libres
    remove_segment(cpu->memory_handler, "ES");
    
    // 7. Marquer le segment comme non alloué dans le registre ES
    *es = -1;
    
    return 0;
}
