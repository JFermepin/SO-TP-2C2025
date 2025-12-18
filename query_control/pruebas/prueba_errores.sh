#!/bin/bash

# Configuración básica (ajustada a tus rutas)
BIN="./query_control/bin/query_control"
CONFIG="./query_control/query.config"
DIR="./query_control/queries"

echo "--- Lanzando Pruebas de Error ---"

$BIN "$CONFIG" "$DIR/ESCRITURA_ARCHIVO_COMMITED" 1 &
$BIN "$CONFIG" "$DIR/FILE_EXISTENTE" 1 &
$BIN "$CONFIG" "$DIR/LECTURA_FUERA_DEL_LIMITE" 1 &
$BIN "$CONFIG" "$DIR/TAG_EXISTENTE" 1 &



wait
