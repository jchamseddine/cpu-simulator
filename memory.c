#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "memory.h"

MemoryHandler *memory_init(int size){
    MemoryHandler * memory = (MemoryHandler*)malloc(sizeof(MemoryHandler));
    if(memory == NULL){
        perror("Erreur d'allocation du memory handler");
        exit(EXIT_FAILURE);
    }
    memory->total_size = size;

    // Creation de la hash map de la memoir
    HashMap* hash = hashmap_create();
    if(hash == NULL){
        perror("Erreur lors de la creation du tableau H");
        return NULL;
    }
    memory->allocated = hash;

    // Creation du segment de memoir libre 
    Segment* segment = (Segment*)malloc(sizeof(Segment));
    if(segment==NULL){
        perror("Erreur lors de la creation du segement");
        return NULL;
    }
    segment->next=NULL;
    segment->size = size;
    segment->start=0;
    memory->free_list = segment;


    // Allocation de la mémoire pour stocker les données
    memory->memory = (void **)malloc(size * sizeof(void *));
    if(memory->memory == NULL){
        perror("Erreur lors de l'allocation de la mémoire");
        free(segment);
        hashmap_destroy(hash);
        free(memory);
        return NULL;
    }
    
    // Initialisation de la mémoire à NULL
    for(int i = 0; i < size; i++){
        memory->memory[i] = NULL;
    }
    
    return memory;
}

Segment* find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev){
    if(handler == NULL || prev == NULL){printf("Erreur: paramètres invalides.\n"); return NULL;}
    Segment* current = handler->free_list;
    *prev = NULL;

    while(current != NULL){
        if(current->start <= start && current->size + current->start >= size + start){
            return current;
            
        }
        *prev = current;
        current = current->next;
    }
    return NULL;
}

void remove_free_segment(MemoryHandler *handler, Segment *segment) {
    if (handler == NULL || segment == NULL) {
        return;
    }

    Segment *current = handler->free_list;
    Segment *prev = NULL;

    while (current != NULL) {
        if (current == segment) {
            if (prev == NULL) {
                handler->free_list = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            return;
        }
        prev = current;
        current = current->next;
    }
}

int create_segment(MemoryHandler *handler, const char *name, int start, int size) {
    if(handler == NULL || name == NULL){
        printf("Le handler envoyé est vide\n");
        return 0;
    }
    
    Segment * prev = NULL;
    Segment* result = find_free_segment(handler, start, size, &prev);
    if(result == NULL){
        printf("Il n'y a pas assez d'espace mémoire disponible\n");
        return 0; 
    }

    // Creation du nouveau segment et ajout dans la hash table 
    Segment* new_seg = (Segment*)malloc(sizeof(Segment));
    if(new_seg==NULL){
        perror("Erreur lors de la création du segment");
        return 0;
    }
    new_seg->next=NULL;
    new_seg->size = size;
    new_seg->start=start;
    
    if(hashmap_insert(handler->allocated, name, new_seg) == 0){
        printf("Erreur lors de l'ajout du segment à la table de hachage\n");
        free(new_seg);
        return 0;
    }

    // Si prev est NULL, utiliser result comme segment libre
    if(prev == NULL) {
        prev = result;
    }
    
    // Si la nouvelle mémoire commence au début de la mémoire libre
    if(start == prev->start){
        if(prev->size == size){
            remove_free_segment(handler, prev);
            return 1;
        }
        prev->start = prev->start+size;
        prev->size = (prev->size)-size;
        return 1;
    }

    // Si la mémoire allouée finit à la fin de la mémoire libre
    if(start+size == prev->start + prev->size){
        prev->size = (prev->size-(size));
        return 1;
    }

    // Si la mémoire allouée est au milieu de la mémoire libre
    Segment* new_free_seg = (Segment*)malloc(sizeof(Segment));
    if(new_free_seg==NULL){
        perror("Erreur lors de la création du segment libre");
        // Annuler l'insertion dans la table de hachage
        hashmap_remove(handler->allocated, name);
        free(new_seg);
        return 0;
    }
    new_free_seg->next=prev->next;
    prev->next=new_free_seg;
    new_free_seg->start= start+size;
    new_free_seg->size = (prev->start + prev->size) - (start + size); // Mise à jour de la taille du nouveau bloc de mémoire libre

    // Mise à jour de la taille du premier free space
    prev->size = start - prev->start;
    return 1;
}

int remove_segment(MemoryHandler *handler, const char *name){
    if(handler == NULL){
        printf("Le handler n'est pas valide");
        return 0;
    }

    Segment *removed_segment = (Segment *)hashmap_get(handler->allocated, name);
    if (removed_segment == NULL) {
        printf("Le segment n'existe pas dans la table de hachage");
        return 0;
    }

    // Retirer le segment du hashmap des segments alloués
    hashmap_remove(handler->allocated, name);

    // Récupérer une copie des informations du segment avant de le manipuler
    int segment_start = removed_segment->start;
    int segment_size = removed_segment->size;

    Segment *current = handler->free_list;
    Segment *prev = NULL;

    while (current && current->start < segment_start) {
        prev = current;
        current = current->next;
    }

    // Si la mémoire supprimée est adjacente à droite de la mémoire libre précédente
    if(prev != NULL && prev->start + prev->size == segment_start){
        prev->size += segment_size;
        free(removed_segment); // Libérer le segment
        // Si après l'ajout les 3 mémoires libres sont collées
        if(current && prev->start+prev->size == current->start){
            prev->size += current->size;
            remove_free_segment(handler, current);
        }
        return 1;
    } 
    
    // La mémoire supprimée est à gauche de la mémoire libre courante 
    if(prev != NULL) {
        // S'il est adjacent à la mémoire libre de droite 
        if(current && segment_start+segment_size == current->start){
            current->size += segment_size;
            current->start = segment_start;
            free(removed_segment); // Libérer le segment
            return 1;
        }

        // On est entre deux mémoire libre mais séparé des deux côtés par la mémoire utilisée
        removed_segment->next = current;
        prev->next = removed_segment;
        return 1;
    }

    // Si prev est null et que la mémoire est installée au début de free_memoir 
    if (current != NULL) {
        if(segment_start + segment_size == current->start){
            printf("Je suis ici à droite de la memoire");
            current->start -= segment_size;
            current->size = current->size+segment_size;
            free(removed_segment); // Libérer le segment
            return 1;
        }
        removed_segment->next = current;
        handler->free_list = removed_segment;
        return 1;
    }

    // current est donc null, removed_segment est donc le seul segment libre
    handler->free_list = removed_segment;
    removed_segment->next = NULL;

    return 1;
}

void display_segment(Segment* seg){
    while (seg)
    {
        printf("Le segment commence à %d de taille %d \n", seg->start, seg->size);
        seg=seg->next;
    }
}

void display_memory(MemoryHandler *handler){
    printf("Free memory : \n");
    display_segment(handler->free_list);
    printf("Used data : \n");
    HashMap* hash = handler->allocated;
    for(int i = 0; i < hash->size; i++){
        if(hash->table[i].value && strcmp(hash->table[i].key, "TOMBSTONE")){
            printf("Key : %s \n", hash->table[i].key);
            display_segment((Segment*)(hash->table[i].value));
        }
    }
    
}

int find_free_address_strategy(MemoryHandler *handler, int size, int strategy) {
    if (handler == NULL) {
        printf("Erreur parametre invalides\n");
        return -1;
    }

    Segment *current = handler->free_list;
    Segment *selected_segment = NULL;
    if(strategy == 0) { // Stratégie First-Fit
        while (current) {
            if (current->size >= size) {
                return current->start;
            }
            current = current->next;
        }
    } else if (strategy == 1) { // Stratégie Best-Fit
        while (current) {
            if (current->size >= size) {
                if (selected_segment == NULL || current->size < selected_segment->size) {
                    selected_segment = current; 
                }
            }
            current = current->next;
        }
        if (selected_segment) {
            return selected_segment->start;
        }
    } else if (strategy == 2) { // Stratégie Worst-Fit
        while (current) {
            if (current->size >= size) {
                if (!selected_segment || current->size > selected_segment->size) {
                    selected_segment = current; 
                }
            }
            current = current->next;
        }
        if (selected_segment) {
            return selected_segment->start;
        }
    } else {
        printf("Stratégie invalide");
        return -1;
    }

    // Si aucune segment n'est trouvé
    printf("Erreur : Aucun segment libre suffisamment grand trouvé\n");
    return -1;
}

/*
int main(){
    MemoryHandler * handler = memory_init(1248);
    create_segment(handler, "1", 0, 1248);
    display_memory(handler);
    printf("\n");
    remove_segment(handler, "1");
    display_memory(handler);

    return 0;
}*/
