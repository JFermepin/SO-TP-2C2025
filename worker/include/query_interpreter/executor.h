#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "../include/query_interpreter/query_local.h"
#include "../include/types.h"
#include "../include/gestor_worker.h"

int execute_instruction(uint32_t query_id, int pc, Instruction inst);

#endif
