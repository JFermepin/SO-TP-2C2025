#!/bin/bash
# Ejecutar LUEGO de cambiar el config del Worker a LRU y reiniciar todo

ROOT_DIR=$(pwd)
BIN_QC="$ROOT_DIR/query_control/bin/query_control"
CONFIG_QC="$ROOT_DIR/query_control/query.config"
QUERY_FILE="$ROOT_DIR/query_control/queries/MEMORIA_WORKER_2"

echo ">>> Lanzando Etapa 2: MEMORIA_WORKER_2 con Prioridad 0"
$BIN_QC "$CONFIG_QC" "$QUERY_FILE" 0

echo ">>> Query enviada. Verificá que los reemplazos sigan la lógica de LRU."