#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "bib.h"

unsigned long simple_hash(const char *str){
    int res = 0;
    int i = 0;
    while(*(str+i) != '\0'){ // On parcourt la chaine de caractères et l'on s'arrete lorsque l'on atteint le caractère vide. 
        res += (int)(*(str+i));
        i++;
    }
    return res % TABLE_SIZE;
}

HashMap* hashmap_create(){
    HashMap* res = (HashMap*)malloc(sizeof(HashMap));
    if(res == NULL){
        perror("Erreur d'allocation de la hash map");
        exit(EXIT_FAILURE);
    }
    res->size = TABLE_SIZE;
    res->table = (HashEntry*)calloc(TABLE_SIZE, sizeof(HashEntry)); // Nous utilisons calloc pour initialiser la variable à NULL 
    
    if(res->table == NULL){
        perror("Erreur d'allocation de la table de la hash map");
        exit(EXIT_FAILURE);
    }
    
    return res;
}

int hashmap_insert(HashMap *map, const char *key, void *value){
    if(map == NULL || key == NULL || value == NULL){
        printf("Une des valeurs envoyées à hashmap_insert est NULL \n");
        return 0;
    }

    long n_key = simple_hash(key);
    long keyAtStart = n_key;

    while(map->table[n_key].key != NULL && n_key < TABLE_SIZE){
        n_key++;
        if(n_key == TABLE_SIZE){ n_key = 0; }

        if(n_key == keyAtStart){ // Nous parcourons le tableau de manière circulaire, il faut donc s'arrêter après un tour complet
            printf("Le tableau est plein \n");
            return 0;
        }
    }

    map->table[n_key].key = strdup(key);
    map->table[n_key].value = value;

    return 1;
}

void *hashmap_get(HashMap *map, const char *key){
    if(map == NULL || key == NULL){
        printf("Une des valeurs envoyées à hashmap_get est NULL");
        return NULL;
    }

    long n_key = simple_hash(key);
    long keyAtStart = n_key;

    while(map->table[n_key].key != NULL && strcmp(map->table[n_key].key, key) != 0){
        n_key++;
        if(n_key == TABLE_SIZE){ n_key = 0; }

        if(n_key == keyAtStart){ // Nous parcourons le tableau de manière circulaire, il faut donc s'arrêter après un tour complet
            printf("L'élément n'est pas présent dans le tableau");
            return NULL;
        }
    }

    if(map->table[n_key].key == NULL){
        printf("L'élément n'est pas présent dans le tableau \n");
        return NULL;
    }

    return map->table[n_key].value;
}

int hashmap_remove(HashMap *map, const char *key){
    if(map == NULL || key == NULL){
        printf("Une des valeurs envoyées à hashmap_remove est NULL");
        return 0;
    }
    
    long n_key = simple_hash(key);
    long keyAtStart = n_key;

    while(map->table[n_key].key != NULL && strcmp(map->table[n_key].key, key) != 0){
        n_key++;
        if(n_key == TABLE_SIZE){ n_key = 0; }

        if(n_key == keyAtStart){ // Nous parcourons le tableau de manière circulaire, il faut donc s'arrêter après un tour complet
            printf("L'élément n'est pas présent dans le tableau");
            return 0;
        }
    }

    if(map->table[n_key].key == NULL){
        printf("L'élément n'est pas présent dans le tableau");
        return 0;
    }

    free(map->table[n_key].key);
    map->table[n_key].key = strdup("TOMBSTONE");
    map->table[n_key].value = TOMBSTONE; 
    return 1;
}

void hashmap_destroy(HashMap *map){
    if(map == NULL){
        printf("La valeur envoyée à hashmap_destroy est NULL");
        return;
    }

    for(int i = 0; i < TABLE_SIZE; i++){
        if(map->table[i].key != NULL){
            // Libérer la clé qu'elle soit normale ou "TOMBSTONE"
            free(map->table[i].key);
        }
    }
    free(map->table);
    free(map);
}
