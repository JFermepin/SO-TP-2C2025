#!/bin/bash
# Ejecutar por separado según consigna

ROOT_DIR=$(pwd)
BIN_QC="$ROOT_DIR/query_control/bin/query_control"
CONFIG_QC="$ROOT_DIR/query_control/query.config"
QUERY_FILE="$ROOT_DIR/query_control/queries/STORAGE_5"

echo ">>> Lanzando Query STORAGE_5 de forma independiente..."

# Se ejecuta con prioridad 1
$BIN_QC "$CONFIG_QC" "$QUERY_FILE" 1

echo ">>> Query STORAGE_5 enviada."