#ifndef FETCHER_H
#define FETCHER_H

#include "../include/types.h"

void init_fetcher(const char *path_queries);

Instruction fetch_next_instruction(const char *query_file, int pc);

#endif