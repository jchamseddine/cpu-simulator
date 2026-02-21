#include "stacksegment.h"

// Empile une valeur entière dans le segment de pile (SS)
// cpu: instance du CPU contenant le segment de pile
// value: valeur entière à empiler
// Modifie: SP (décrémenté après empilage)
// Retourne: 0 si succès, -1 si échec
int push_value(CPU *cpu, int value) {
    // 1. Validation du paramètre CPU
    if (cpu == NULL) {
        printf("Erreur cpu invalide\n");
        return -1;
    }

    // 2. Récupération du pointeur de pile (SP)
    int *sp = hashmap_get(cpu->context, "SP");
    if (!sp) {
        printf("Erreur registre SP introuvable\n");
        return -1;
    }

    // 3. Récupération du segment de pile (SS)
    Segment *ss = hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) {
        printf("Erreur segment de pile SS introuvable\n");
        return -1;
    }

    // 4. Vérification que la pile n'est pas pleine
    if (*sp < ss->start) {
        printf("Erreur pile pleine\n");
        return -1;
    }

    // 5. Calcul de l'offset et stockage de la valeur
    int offset = *sp - ss->start;
    ((int *)cpu->memory_handler->memory)[offset] = value;

    // 6. Décrémentation du pointeur de pile (la pile croît vers les adresses basses)
    (*sp)--;
    return 0;
}

// Dépile une valeur entière du segment de pile (SS) et la stocke dans dest
// cpu: instance du CPU contenant le segment de pile
// dest: pointeur vers l'entier qui recevra la valeur dépilée
// Modifie: SP (incrémenté avant dépilage), *dest (reçoit la valeur)
// Retourne: 0 si succès, -1 si échec
int pop_value(CPU *cpu, int *dest) {
    // 1. Validation des paramètres
    if (cpu == NULL || dest == NULL) {
        printf("Erreur cpu ou destination invalide\n");
        return -1;
    }

    // 2. Récupération du pointeur de pile (SP)
    int *sp = hashmap_get(cpu->context, "SP");
    if (!sp) {
        printf("Erreur registre sp introuvable\n");
        return -1;
    }

    // 3. Récupération du segment de pile (SS)
    Segment *ss = hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) {
        printf("Erreur segment de pile ss introuvable\n");
        return -1;
    }

    // 4. Vérification que la pile n'est pas vide
    if (*sp >= ss->start + ss->size - 1) {
        printf("Erreur pile vide\n");
        return -1;
    }

    // 5. Incrémentation du pointeur de pile
    (*sp)++;

    // 6. Calcul de l'offset et récupération de la valeur
    int offset = *sp - ss->start;
    *dest = ((int *)cpu->memory_handler->memory)[offset];

    return 0;
}
