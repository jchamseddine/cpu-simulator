#ifndef BIB_H
#define BIB_H

typedef struct hashentry {
	char * key;
	void * value;
}HashEntry;

typedef struct hashmap {
	int size;
	HashEntry * table;
}HashMap;

#define TOMBSTONE (( void *) -1)
#define TABLE_SIZE 128

// Déclarations de fonctions
unsigned long simple_hash(const char *str); // Fonction de hachage simple
HashMap* hashmap_create(); // Création d'une table de hachage
int hashmap_insert(HashMap *map, const char *key, void *value); // Insertion dans la table
void* hashmap_get(HashMap *map, const char *key); // Récupération d'une valeur
int hashmap_remove(HashMap *map, const char *key); // Suppression d'une entrée
void hashmap_destroy(HashMap *map); // Destruction de la table

#endif
