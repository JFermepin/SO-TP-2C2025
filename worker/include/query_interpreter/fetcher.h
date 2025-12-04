#ifndef FETCHER_H
#define FETCHER_H

#include "../include/types.h"
#include "../include/gestor_worker.h"

void init_fetcher(const char *path_queries);

Instruction fetch_next_instruction(const char *script_name, int pc);

#endif
