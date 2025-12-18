#!/bin/bash
# Ejecutar con Storage, Master y al menos 1 Worker iniciados

ROOT_DIR=$(pwd)
BIN_QC="$ROOT_DIR/query_control/bin/query_control"
# Configuración en la raíz de query_control
CONFIG_QC="$ROOT_DIR/query_control/query.config"
QUERIES_DIR="$ROOT_DIR/query_control/queries"

echo ">>> Lanzando las 4 Queries de Storage simultáneamente..."

# Formato: binario [config] [path_query] [prioridad]
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/STORAGE_1" 0 &
sleep 1
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/STORAGE_2" 2 &
sleep 1
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/STORAGE_3" 4 &
sleep 1
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/STORAGE_4" 6 &
sleep 1

wait
echo ">>> Las 4 queries de Storage han sido enviadas."