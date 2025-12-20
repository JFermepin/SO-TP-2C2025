#!/bin/bash

cd ..
mkdir -p logs

echo ">>> Preparando entorno Storage..."

cp queries/STORAGE_1 .
cp queries/STORAGE_2 .
cp queries/STORAGE_3 .
cp queries/STORAGE_4 .

BIN_QC="./bin/query_control"
CONFIG_QC="query.config"

echo ">>> Lanzando las 4 Queries de Storage..."

# Usamos las prioridades que tenías en tu archivo original
$BIN_QC "$CONFIG_QC" "STORAGE_1" 0 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "STORAGE_2" 2 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "STORAGE_3" 4 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "STORAGE_4" 6 &

wait

rm STORAGE_1 STORAGE_2 STORAGE_3 STORAGE_4

echo ">>> Prueba Storage 1 finalizada."