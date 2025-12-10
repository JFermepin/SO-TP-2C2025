#!/bin/bash

# -----------------------------------------
# CONFIGURACIÓN
# -----------------------------------------
QUERIES_DIR="./query_control/queries"      # Carpeta donde están las queries
MASTER_DIR="./master"
STORAGE_DIR="./storage"
WORKER_DIR="./worker"
QUERY_CTRL_DIR="./query_control"

MASTER_BIN="/bin/master"
STORAGE_BIN="/bin/storage"
WORKER_BIN="/bin/worker"
QUERY_CTRL_BIN="/bin/query_control"

TERMINAL="gnome-terminal"   # Cambiar si usás otra terminal

# -----------------------------------------
# VALIDACIÓN DE PARÁMETROS
# -----------------------------------------
if [ $# -lt 2 ]; then
    echo "Uso: $0 <num_workers> <num_query_controls> <query_file1> <prio1> ..."
    exit 1
fi

NUM_WORKERS=$1
NUM_QC=$2
shift 2

EXPECTED_ARGS=$(( NUM_QC * 2 ))

if [ $# -ne $EXPECTED_ARGS ]; then
    echo "Error: Se esperaban $EXPECTED_ARGS parámetros para los Query Controls."
    exit 1
fi

# -----------------------------------------
# FUNCIONES AUXILIARES
# -----------------------------------------

start_master() {
    echo ">>> Iniciando MASTER"
    FULL_MASTER_CONFIG_PATH="$MASTER_DIR/master.config"
    $TERMINAL -- bash -c "$MASTER_DIR/$MASTER_BIN $FULL_MASTER_CONFIG_PATH; exec bash" &
}

start_storage() {
    echo ">>> Iniciando STORAGE"
    FULL_STORAGE_CONFIG_PATH="$STORAGE_DIR/storage.config"
    $TERMINAL -- bash -c "$STORAGE_DIR/$STORAGE_BIN $FULL_STORAGE_CONFIG_PATH; exec bash" &
}

start_workers() {
    echo ">>> Iniciando $NUM_WORKERS WORKERS"
    FULL_WORKER_CONFIG_PATH="$WORKER_DIR/worker.config"
    for ((i=1; i<=NUM_WORKERS; i++)); do
        echo " - Worker $i"
        $TERMINAL -- bash -c "$WORKER_DIR/$WORKER_BIN $FULL_WORKER_CONFIG_PATH $i; exec bash" &
	sleep 1
    done
}

start_query_controls() {
    echo ">>> Iniciando $NUM_QC QUERY CONTROLS"
    FULL_QC_CONFIG_PATH="$QUERY_CTRL_DIR/query.config"
    for ((i=1; i<=NUM_QC; i++)); do
        QUERY_FILE=$1
        PRIORITY=$2
        shift 2

        echo " - QC $i -> file=$QUERY_FILE prio=$PRIORITY"
        $TERMINAL -- bash -c "$QUERY_CTRL_DIR/$QUERY_CTRL_BIN $FULL_QC_CONFIG_PATH $QUERY_FILE $PRIORITY; exec bash" &
	sleep 1    
    done
}

# -----------------------------------------
# INICIO SECUENCIAL CON DELAY
# -----------------------------------------

start_master
sleep 1

start_storage
sleep 1

start_workers
sleep 1

start_query_controls "$@"

echo ">>> Todos los módulos fueron iniciados en sus propias terminales."