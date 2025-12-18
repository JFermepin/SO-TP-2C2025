#!/bin/bash

ROOT_DIR=$(pwd)
BIN_QC="$ROOT_DIR/query_control/bin/query_control"
CONFIG_QC="$ROOT_DIR/query_control/query.config"
QUERIES_DIR="$ROOT_DIR/query_control/queries"

echo "Enviando queries para prueba PRIORIDADES + AGING..."

# AGING_4 (prio 0) es la de mayor prioridad [cite: 135]
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/AGING_1" 10 &
sleep 0.05
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/AGING_2" 8 &
sleep 0.05
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/AGING_3" 1 &
sleep 0.05
$BIN_QC "$CONFIG_QC" "$QUERIES_DIR/AGING_4" 0 &
sleep 0.05

wait
echo "Todas las queries de Aging han sido enviadas."