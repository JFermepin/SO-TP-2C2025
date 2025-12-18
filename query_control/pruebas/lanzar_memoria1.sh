#!/bin/bash
# Ejecutar con Storage, Master y 1 Worker ya iniciados

ROOT_DIR=$(pwd)
BIN_QC="$ROOT_DIR/query_control/bin/query_control"
# Configuración en query_control/configs/qc según tu imagen
CONFIG_QC="$ROOT_DIR/query_control/query.config"
QUERY_FILE="$ROOT_DIR/quey_control/queries/MEMORIA_WORKER"

echo ">>> Lanzando Etapa 1: MEMORIA_WORKER con Prioridad 0"
# Formato: binario [config] [archivo_query] [prioridad]
$BIN_QC "$CONFIG_QC" "$QUERY_FILE" 0
