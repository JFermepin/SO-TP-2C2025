#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "../conexiones.h"
#include "../gestor_worker.h"
#include "../mmu.h"
#include "../types.h"
#include "query_local.h"

t_opcode execute_instruction(Instruction inst, int query_id);

#endif
