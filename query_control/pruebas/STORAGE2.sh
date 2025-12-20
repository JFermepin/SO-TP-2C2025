#!/bin/bash

cd ..
mkdir -p logs

echo ">>> Preparando Storage 5..."

cp queries/STORAGE_5 .

BIN_QC="./bin/query_control"
CONFIG_QC="query.config"

echo ">>> Lanzando Query STORAGE_5..."

$BIN_QC "$CONFIG_QC" "STORAGE_5" 1

rm STORAGE_5

echo ">>> Query STORAGE_5 enviada."