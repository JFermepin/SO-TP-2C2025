#include "../include/types.h"
#include <string.h>

OpCode decode_opcode(const char *op) {
    if(strcmp(op, "CREATE") == 0)
        return OP_CREATE;
    if(strcmp(op, "TRUNCATE") == 0)
        return OP_TRUNCATE;
    if(strcmp(op, "WRITE") == 0)
        return OP_WRITE;
    if(strcmp(op, "READ") == 0)
        return OP_READ;
    if(strcmp(op, "TAG") == 0)
        return OP_TAG;
    if(strcmp(op, "COMMIT") == 0)
        return OP_COMMIT;
    if(strcmp(op, "FLUSH") == 0)
        return OP_FLUSH;
    if(strcmp(op, "DELETE") == 0)
        return OP_DELETE;
    if(strcmp(op, "END") == 0)
        return OP_END;
    return OP_UNKNOWN;
}
