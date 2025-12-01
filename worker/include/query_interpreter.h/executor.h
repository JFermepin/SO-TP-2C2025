#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "../include/types.h"

int execute_instruction(int worker_id, int pc, Instruction instr);

#endif
