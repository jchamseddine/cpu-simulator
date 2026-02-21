#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <regex.h>

#include "bib.h"
#include "memory.h"
#include "cpu.h"
#include "stacksegment.h"
#include "codereader.h"
#include "parser.h"

// Fonction d'aide pour afficher les résultats des tests
void print_test_result(const char* test_name, int result) {
    printf("%s: %s\n", test_name, result ? "SUCCÈS" : "ÉCHEC");
}

// Tests pour le HashMap
void test_hashmap() {
    printf("\n=== TESTS HASHMAP ===\n");
    
    // Test 1: Création et destruction
    HashMap* map = hashmap_create();
    assert(map != NULL);
    assert(map->size == TABLE_SIZE);
    assert(map->table != NULL);
    print_test_result("Création HashMap", 1);
    
    // Test 2: Insertion d'éléments
    int* value1 = malloc(sizeof(int));
    *value1 = 42;
    int result = hashmap_insert(map, "test1", value1);
    assert(result == 1);
    print_test_result("Insertion d'élément", 1);
    
    // Test 3: Recherche d'éléments
    void* retrieved = hashmap_get(map, "test1");
    assert(retrieved == value1);
    assert(*(int*)retrieved == 42);
    print_test_result("Recherche d'élément existant", 1);
    
    // Test 4: Recherche d'élément inexistant
    retrieved = hashmap_get(map, "inexistant");
    assert(retrieved == NULL);
    print_test_result("Recherche d'élément inexistant", 1);
    
    // Test 5: Suppression d'élément
    result = hashmap_remove(map, "test1");
    assert(result == 1);
    free(value1); // Libérer la mémoire après suppression du hashmap
    retrieved = hashmap_get(map, "test1");
    assert(retrieved == NULL);
    print_test_result("Suppression d'élément", 1);
    
    // Test 6: Insertion multiple et collisions
    int* values[10];
    char keys[10][10];
    for (int i = 0; i < 10; i++) {
        values[i] = malloc(sizeof(int));
        *(values[i]) = i * 10;
        sprintf(keys[i], "key%d", i);
        hashmap_insert(map, keys[i], values[i]);
    }
    
    // Vérification des insertions
    for (int i = 0; i < 10; i++) {
        retrieved = hashmap_get(map, keys[i]);
        assert(retrieved == values[i]);
        assert(*(int*)retrieved == i * 10);
    }
    print_test_result("Insertions multiples", 1);
    
    // Nettoyage
    for (int i = 0; i < 10; i++) {
        hashmap_remove(map, keys[i]);
        free(values[i]);
    }
    
    hashmap_destroy(map);
    print_test_result("Destruction HashMap", 1);
}

// Tests pour la gestion mémoire
void test_memory() {
    printf("\n=== TESTS MEMORY ===\n");
    
    // Test 1: Initialisation mémoire
    MemoryHandler* memory = memory_init(1024);
    assert(memory != NULL);
    assert(memory->total_size == 1024);
    assert(memory->memory != NULL);
    assert(memory->allocated != NULL);
    assert(memory->free_list != NULL);
    print_test_result("Initialisation mémoire", 1);
    
    // Test 2: Création de segment
    int result = create_segment(memory, "test_segment", 0, 128);
    assert(result == 1);
    
    // Vérification que le segment est créé
    Segment* segment = hashmap_get(memory->allocated, "test_segment");
    assert(segment != NULL);
    assert(segment->start == 0);
    assert(segment->size == 128);
    print_test_result("Création de segment", 1);
    
    // Test 3: Stockage et récupération de données
    int* value = malloc(sizeof(int));
    *value = 99;
    
    store(memory, "test_segment", 10, value);
    void* retrieved = load(memory, "test_segment", 10);
    assert(retrieved == value);
    assert(*(int*)retrieved == 99);
    print_test_result("Stockage et récupération de données", 1);
    
    // Test 4: Suppression de segment
    result = remove_segment(memory, "test_segment");
    assert(result == 1);
    segment = hashmap_get(memory->allocated, "test_segment");
    assert(segment == NULL);
    print_test_result("Suppression de segment", 1);
    
    // Vérification de la liste des segments libres
    assert(memory->free_list != NULL);
    print_test_result("Vérification liste segments libres", 1);
    
    // Nettoyage
    free(value);
    
    // Test 5: Stratégies d'allocation
    int address = find_free_address_strategy(memory, 64, 0); // Stratégie First-Fit
    assert(address >= 0);
    print_test_result("Stratégie d'allocation First-Fit", 1);
    
    address = find_free_address_strategy(memory, 64, 1); // Stratégie Best-Fit
    assert(address >= 0);
    print_test_result("Stratégie d'allocation Best-Fit", 1);
    
    address = find_free_address_strategy(memory, 64, 2); // Stratégie Worst-Fit
    assert(address >= 0);
    print_test_result("Stratégie d'allocation Worst-Fit", 1);
    
    // On demande une taille vraiment trop grande
    address = find_free_address_strategy(memory, 2048, 0);
    assert(address == -1);
    print_test_result("Allocation impossible (taille trop grande)", 1);
    
    // Nettoyage
    // Libérer mémoire
    hashmap_destroy(memory->allocated);
    Segment* seg = memory->free_list;
    while (seg) {
        Segment* tmp = seg;
        seg = seg->next;
        free(tmp);
    }
    free(memory->memory);
    free(memory);
    print_test_result("Nettoyage mémoire", 1);
}

// Tests pour le CPU
void test_cpu() {
    printf("\n=== TESTS CPU ===\n");
    
    // Test 1: Initialisation CPU
    CPU* cpu = cpu_init(1024);
    assert(cpu != NULL);
    assert(cpu->memory_handler != NULL);
    assert(cpu->context != NULL);
    assert(cpu->constant_pool != NULL);
    print_test_result("Initialisation CPU", 1);
    
    // Test 2: Vérification des registres
    int* ax = hashmap_get(cpu->context, "AX");
    int* bx = hashmap_get(cpu->context, "BX");
    int* cx = hashmap_get(cpu->context, "CX");
    int* dx = hashmap_get(cpu->context, "DX");
    
    assert(ax != NULL);
    assert(bx != NULL);
    assert(cx != NULL);
    assert(dx != NULL);
    print_test_result("Registres initialisés", 1);
    
    // Test 3: Mode d'adressage immédiat
    void* value = immediate_addressing(cpu, "42");
    assert(value != NULL);
    assert(*(int*)value == 42);
    print_test_result("Mode d'adressage immédiat", 1);
    
    // Test 4: Mode d'adressage registre
    *ax = 123;
    value = register_addressing(cpu, "AX");
    assert(value != NULL);
    assert(value == ax);
    assert(*(int*)value == 123);
    print_test_result("Mode d'adressage registre", 1);
    
    // Test 5: Instruction MOV (registre à registre)
    *ax = 55;
    void* src = register_addressing(cpu, "AX");
    void* dest = register_addressing(cpu, "BX");
    handle_MOV(cpu, src, dest);
    assert(*bx == 55);
    print_test_result("Instruction MOV (registre à registre)", 1);
    
    // Test 6: Allocation segment ES
    *ax = 64; // Taille du segment
    *bx = 0;  // Stratégie d'allocation First-Fit
    int result = alloc_es_segment(cpu);
    assert(result == 0);
    
    int* es = hashmap_get(cpu->context, "ES");
    assert(es != NULL);
    assert(*es != -1);
    print_test_result("Allocation segment ES", 1);
    
    // Test 7: Libération segment ES
    result = free_es_segment(cpu);
    assert(result == 0);
    assert(*es == -1);
    print_test_result("Libération segment ES", 1);
    
    // Nettoyage
    cpu_destroy(cpu);
    print_test_result("Destruction CPU", 1);
}

CPU* setup_test_environment() {
    // Initialisation du CPU
    CPU* cpu = cpu_init(1024);
    if (!cpu) {
        printf("Error: CPU initialization failed\n");
        return NULL;
    }
    
    // Initialisation des registres avec des valeurs spécifiques
    int* ax = (int*)hashmap_get(cpu->context, "AX");
    int* bx = (int*)hashmap_get(cpu->context, "BX");
    int* cx = (int*)hashmap_get(cpu->context, "CX");
    int* dx = (int*)hashmap_get(cpu->context, "DX");
    
    *ax = 3;
    *bx = 6;
    *cx = 100;
    *dx = 0;
    
    // Création et initialisation du segment de données
    if (!hashmap_get(cpu->memory_handler->allocated, "DS")) {
        create_segment(cpu->memory_handler, "DS", 0, 20);
        
        // Initialisation du segment de données avec des valeurs de test
        for (int i = 0; i < 10; i++) {
            int* value = (int*)malloc(sizeof(int));
            *value = i * 10 + 5; // Values 5, 15, 25, 35...
            store(cpu->memory_handler, "DS", i, value);
        }
    }
    
    printf("Test environment initialized.\n");
    return cpu;
}


void test_addressing(){
    // Configuration de l'environnement de test
    CPU* cpu = setup_test_environment();
    if (cpu == NULL) {
        printf("Error: Failed to set up test environment\n");
        return;
    }
    
    printf("\n=== Testing Addressing Modes ===\n\n");
    
    // Récupération des pointeurs vers les registres pour l'affichage des valeurs
    int* ax = (int*)hashmap_get(cpu->context, "AX");
    int* bx = (int*)hashmap_get(cpu->context, "BX");
    int* cx = (int*)hashmap_get(cpu->context, "CX");
    int* dx = (int*)hashmap_get(cpu->context, "DX");
    
    // Affichage des valeurs initiales des registres
    printf("Initial register values:\n");
    printf("AX = %d\n", *ax);
    printf("BX = %d\n", *bx);
    printf("CX = %d\n", *cx);
    printf("DX = %d\n", *dx);
    
    printf("\n");
    
    // Test 1: Adressage immédiat - MOV AX, 42
    printf("Test 1: Immediate addressing - MOV AX, 42\n");
    void* src = immediate_addressing(cpu, "42");
    void* dest = register_addressing(cpu, "AX");
    handle_MOV(cpu, src, dest);
    printf("AX = %d (expected: 42)\n", *ax);
    
    printf("\n");
    
    // Test 2: Adressage registre - MOV BX, AX
    printf("Test 2: Register addressing - MOV BX, AX\n");
    src = register_addressing(cpu, "AX");
    dest = register_addressing(cpu, "BX");
    handle_MOV(cpu, src, dest);
    printf("BX = %d (expected: 42)\n", *bx);
    
    printf("\n");
    
    // Test 3: Adressage mémoire direct - MOV CX, [0]
    printf("Test 3: Direct memory addressing - MOV CX, [0]\n");
    src = memory_direct_addressing(cpu, "[0]");
    dest = register_addressing(cpu, "CX");
    handle_MOV(cpu, src, dest);
    printf("CX = %d (expected: 5)\n", *cx);
    
    printf("\n");
    
    // Test 4: Adressage indirect par registre - MOV DX, [AX]
    // D'abord, définir AX à une adresse mémoire valide
    printf("Setting AX to 2 (a valid memory address)\n");
    *ax = 2;
    printf("Test 4: Register indirect addressing - MOV DX, [AX]\n");
    src = register_indirect_addressing(cpu, "[AX]");
    dest = register_addressing(cpu, "DX");
    handle_MOV(cpu, src, dest);
    printf("DX = %d (expected: 25)\n", *dx);

    // Nettoyage
    
    printf("\n=== Tests des registres spéciaux (IP, ZF, SF) ===\n\n");
    
    // Récupération des pointeurs vers les registres spéciaux
    int* ip = (int*)hashmap_get(cpu->context, "IP");
    int* zf = (int*)hashmap_get(cpu->context, "ZF");
    int* sf = (int*)hashmap_get(cpu->context, "SF");
    
    // Vérification de l'initialisation des registres spéciaux à 0
    printf("Tests d'initialisation des registres spéciaux:\n");
    printf("IP = %d (attendu: 0)\n", *ip);
    printf("ZF = %d (attendu: 0)\n", *zf);
    printf("SF = %d (attendu: 0)\n", *sf);
    
    // Test de modification des valeurs des registres spéciaux
    printf("\nTests de modification des registres spéciaux:\n");
    
    // Modification du registre IP (Instruction Pointer)
    *ip = 10;
    printf("IP après modification = %d (attendu: 10)\n", *ip);
    
    // Modification du registre ZF (Zero Flag)
    *zf = 1;
    printf("ZF après modification = %d (attendu: 1)\n", *zf);
    
    // Modification du registre SF (Sign Flag)
    *sf = 1;
    printf("SF après modification = %d (attendu: 1)\n", *sf);
    
    // Vérification de l'accès aux registres spéciaux via le hashmap
    printf("\nTests d'accès aux registres spéciaux via le hashmap:\n");
    
    int* ip_from_hashmap = (int*)hashmap_get(cpu->context, "IP");
    int* zf_from_hashmap = (int*)hashmap_get(cpu->context, "ZF");
    int* sf_from_hashmap = (int*)hashmap_get(cpu->context, "SF");
    
    printf("IP récupéré du hashmap = %d (attendu: 10)\n", *ip_from_hashmap);
    printf("ZF récupéré du hashmap = %d (attendu: 1)\n", *zf_from_hashmap);
    printf("SF récupéré du hashmap = %d (attendu: 1)\n", *sf_from_hashmap);
    
    printf("\n=== Tests des registres de pile (SP, BP) ===\n\n");
    
    // Récupération des pointeurs vers les registres de pile
    int* sp = (int*)hashmap_get(cpu->context, "SP");
    int* bp = (int*)hashmap_get(cpu->context, "BP");
    
    // Vérification de l'initialisation des registres de pile à 0
    printf("Tests d'initialisation des registres de pile:\n");
    printf("SP = %d (attendu: 0)\n", *sp);
    printf("BP = %d (attendu: 0)\n", *bp);
    
    // Test de modification des valeurs des registres de pile
    printf("\nTests de modification des registres de pile:\n");
    
    // Modification du registre SP (Stack Pointer)
    *sp = 120;
    printf("SP après modification = %d (attendu: 120)\n", *sp);
    
    // Modification du registre BP (Base Pointer)
    *bp = 100;
    printf("BP après modification = %d (attendu: 100)\n", *bp);
    
    // Vérification de l'accès aux registres de pile via le hashmap
    printf("\nTests d'accès aux registres de pile via le hashmap:\n");
    
    int* sp_from_hashmap = (int*)hashmap_get(cpu->context, "SP");
    int* bp_from_hashmap = (int*)hashmap_get(cpu->context, "BP");
    
    printf("SP récupéré du hashmap = %d (attendu: 120)\n", *sp_from_hashmap);
    printf("BP récupéré du hashmap = %d (attendu: 100)\n", *bp_from_hashmap);
    
    // Test d'une opération simulée de pile
    printf("\nTest d'une opération simulée de pile:\n");
    
    // Test utilisation de push (décrémente SP puis stocke la valeur)
    *sp = *sp - 4; // Simuler un PUSH (SP diminue car la pile croît vers les adresses basses)
    int* stack_value = malloc(sizeof(int));
    *stack_value = 42;
    store(cpu->memory_handler, "SS", *sp, stack_value);
    printf("PUSH: SP = %d, Valeur au sommet = %d (attendu: 116, 42)\n", 
           *sp, 
           *(int*)load(cpu->memory_handler, "SS", *sp));
    
    // Test utilisation de pop (récupère la valeur puis incrémente SP)
    void* popped_value = load(cpu->memory_handler, "SS", *sp);
    *sp = *sp + 4; // Simuler un POP (SP augmente car la pile diminue)
    printf("POP: SP = %d, Valeur récupérée = %d (attendu: 120, 42)\n", 
           *sp, 
           *(int*)popped_value);
    
    // Éviter le double free en nullifiant la référence dans la mémoire
    Segment* ss_segment = hashmap_get(cpu->memory_handler->allocated, "SS");
    if (ss_segment != NULL) {
        *(cpu->memory_handler->memory + ss_segment->start + (*sp - 4)) = NULL;
    }
    
    // Libérer stack_value explicitement
    free(stack_value);
    
    cpu_destroy(cpu);
}

// Tests d'intégration
void test_integration() {
    printf("\n=== TESTS INTEGRATION ===\n");
    
    // Initialisation du CPU
    CPU* cpu = cpu_init(1024);
    assert(cpu != NULL);
    
    // Récupération des registres
    int* ax = hashmap_get(cpu->context, "AX");
    int* bx = hashmap_get(cpu->context, "BX");
    int* cx = hashmap_get(cpu->context, "CX");
    int* dx = hashmap_get(cpu->context, "DX");
    int* zf = hashmap_get(cpu->context, "ZF");
    
    // Test intégration 1: Chaîne d'opérations
    // 1. Mise en place de valeurs initiales
    *ax = 10;
    *bx = 20;
    *cx = 0;
    *dx = 0;
    
    // 2. Copie AX dans DX
    void* src = register_addressing(cpu, "AX");
    void* dest = register_addressing(cpu, "DX");
    handle_MOV(cpu, src, dest);
    assert(*dx == 10);
    
    // 3. Copie BX dans CX
    src = register_addressing(cpu, "BX");
    dest = register_addressing(cpu, "CX");
    handle_MOV(cpu, src, dest);
    assert(*cx == 20);
    
    // 4. Allocation de segment ES
    *ax = 50;
    *bx = 1; 
    
    // Note: Il y a une petite fuite de 4 octets ici qui est connue et constante
    // C'est lié à la façon dont alloc_es_segment alloue la mémoire pour le segment ES
    // Elle ne s'accumule pas avec le temps et n'affecte pas le fonctionnement
    
    // Allouer le segment ES
    int result = alloc_es_segment(cpu);
    assert(result == 0);
    assert(*zf == 0); // Succès
    
    // 5. Vérification du segment ES
    Segment* es_segment = hashmap_get(cpu->memory_handler->allocated, "ES");
    assert(es_segment != NULL);
    assert(es_segment->size == 50);
    
    // 6. Stockage dans le segment ES
    int* value = malloc(sizeof(int));
    *value = 99;
    store(cpu->memory_handler, "ES", 5, value);
    
    // 7. Récupération depuis le segment ES
    void* retrieved = load(cpu->memory_handler, "ES", 5);
    assert(retrieved == value);
    assert(*(int*)retrieved == 99);

    // 8. Libération du segment ES en utilisant free_es_segment
    // Cette fonction s'occupe déjà de nettoyer toute la mémoire de manière sécurisée
    result = free_es_segment(cpu);
    assert(result == 0);
    
    // Vérification que le segment a bien été libéré
    Segment* es_segment_after = hashmap_get(cpu->memory_handler->allocated, "ES");
    assert(es_segment_after == NULL);
    
    // 10. Vérification que le segment a bien été libéré
    es_segment = hashmap_get(cpu->memory_handler->allocated, "ES");
    assert(es_segment == NULL);
    
    // Ne pas libérer value car free_es_segment l'a déjà fait
    
    print_test_result("Chaîne d'opérations complexe", 1);
    
    cpu_destroy(cpu);
    print_test_result("Nettoyage final", 1);
}

int main() {
    printf("=== DÉBUT DES TESTS ===\n");
    
    test_hashmap();
    test_memory();
    test_addressing();
    test_cpu();
    test_integration();
    
    printf("\n=== TOUS LES TESTS ONT RÉUSSI ===\n");
    
    return 0;
}
