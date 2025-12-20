#!/bin/bash

cd ..
mkdir -p logs

echo ">>> Preparando Etapa 1: MEMORIA_WORKER..."

# Copiar query
cp queries/MEMORIA_WORKER .

BIN_QC="./bin/query_control"
CONFIG_QC="query.config"

# Ejecutar con Prioridad 0 (según consigna)
$BIN_QC "$CONFIG_QC" "MEMORIA_WORKER" 0

# Limpieza
rm MEMORIA_WORKER

echo ">>> Fin Etapa 1. Ahora bajá todo, cambiá a LRU y corré lanzar_memoria2.sh"