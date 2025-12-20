#!/bin/bash

cd ..
mkdir -p logs

echo "--- Preparando Pruebas de Error ---"

cp queries/ESCRITURA_ARCHIVO_COMMITED .
cp queries/FILE_EXISTENTE .
cp queries/LECTURA_FUERA_DEL_LIMITE .
cp queries/TAG_EXISTENTE .

BIN_QC="./bin/query_control"
CONFIG_QC="query.config"

echo "--- Lanzando Queries de Error ---"

$BIN_QC "$CONFIG_QC" "ESCRITURA_ARCHIVO_COMMITED" 1 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "FILE_EXISTENTE" 1 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "LECTURA_FUERA_DEL_LIMITE" 1 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "TAG_EXISTENTE" 1 &

wait

rm ESCRITURA_ARCHIVO_COMMITED FILE_EXISTENTE LECTURA_FUERA_DEL_LIMITE TAG_EXISTENTE

echo "--- Fin de pruebas de error ---"