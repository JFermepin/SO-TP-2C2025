#!/bin/bash

cd ..
mkdir -p logs

echo ">>> Preparando Etapa 2: MEMORIA_WORKER_2..."

cp queries/MEMORIA_WORKER_2 .

BIN_QC="./bin/query_control"
CONFIG_QC="query.config"

# Ejecutar con Prioridad 0
$BIN_QC "$CONFIG_QC" "MEMORIA_WORKER_2" 0

# Limpieza
rm MEMORIA_WORKER_2

echo ">>> Fin Etapa 2. Verificá los reemplazos en el log del Worker."