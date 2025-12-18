#!/bin/bash

# Nos paramos en la raíz del TP para que las rutas relativas funcionen
ROOT_DIR=$(pwd)

# Definimos las rutas según tu estructura
BIN_QC="$ROOT_DIR/query_control/bin/query_control"
CONFIG_QC="$ROOT_DIR/query_control/query.config"
QUERIES_DIR="$ROOT_DIR/query_control/queries"

echo "Enviando queries para prueba FIFO..."

# Formato: binario [config] [path_query] [prioridad] [cite: 88, 92]
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/FIFO_1" 4 &
sleep 1
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/FIFO_2" 3 &
sleep 1
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/FIFO_3" 5 &
sleep 1
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/FIFO_4" 1 &
sleep 1

wait
echo "Todas las queries FIFO han sido enviadas."