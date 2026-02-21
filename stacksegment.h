#ifndef STACKSEGMENT_H
#define STACKSEGMENT_H

#include <stdio.h>
#include <string.h>
#include "bib.h"
#include "memory.h"
#include "parser.h"
#include "cpu.h"

// Fonctions pour manipuler la pile
int push_value(CPU *cpu, int value); // Empile une valeur dans le segment de pile
int pop_value(CPU *cpu, int *dest);  // Dépile une valeur du segment de pile et la stocke dans dest

#endif
