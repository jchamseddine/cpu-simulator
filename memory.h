#ifndef MEMORY_H
#define MEMORY_H

#include "bib.h"

typedef struct segment {
    int start;
    int size; 
    struct segment *next;
} Segment;

typedef struct memoryHandler {
    void **memory;
    int total_size;
    Segment *free_list;
    HashMap *allocated;
} MemoryHandler;

// Fonctions de gestion de la mémoire
MemoryHandler *memory_init(int size); // Initialisation du gestionnaire de mémoire
Segment* find_free_segment(MemoryHandler *handler, int start, int size, Segment **prev); // Recherche d'un segment libre
void remove_free_segment(MemoryHandler *handler, Segment *segment); // Suppression d'un segment libre
int create_segment(MemoryHandler *handler, const char *name, int start, int size); // Création d'un segment
int remove_segment(MemoryHandler *handler, const char *name); // Suppression d'un segment
void display_segment(Segment *seg); // Affichage d'un segment
void display_memory(MemoryHandler *handler); // Affichage de la mémoire
int find_free_address_strategy(MemoryHandler *handler, int size, int strategy); // Recherche d'adresse libre selon une stratégie

// Fonctions pour accéder à la mémoire
void store(MemoryHandler *handler, const char *segment_name, int pos, void *data);
void *load(MemoryHandler *handler, const char *segment_name, int pos);

#endif
