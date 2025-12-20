#!/bin/bash

# 1. Salir de "pruebas" e ir a "query_control"
cd ..

# 2. Asegurar carpeta logs
mkdir -p logs

echo "Preparando entorno para Aging..."

# Copiamos las queries para evitar problemas de rutas en el log
cp queries/AGING_1 .
cp queries/AGING_2 .
cp queries/AGING_3 .
cp queries/AGING_4 .

BIN_QC="./bin/query_control"
CONFIG_QC="query.config"

echo "Enviando queries para prueba PRIORIDADES + AGING..."

# Ejecutamos pasando SOLO el nombre del archivo
$BIN_QC "$CONFIG_QC" "AGING_1" 10 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "AGING_2" 8 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "AGING_3" 1 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "AGING_4" 0 &

wait

# Limpieza
rm AGING_1 AGING_2 AGING_3 AGING_4

echo "Todas las queries de Aging han sido enviadas."