#!/bin/bash

# --- 1. UBICACIÓN CORRECTA ---
# Subimos un nivel para estar parados en la carpeta 'worker/' raiz
cd "$(dirname "$0")/.."

# --- 2. CONFIGURAR LIBRERÍAS ---
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$(pwd)/../utils/bin

# Verificamos que el binario exista
if [ ! -f "./bin/worker" ]; then
    echo "ERROR: No se encuentra bin/worker. Ejecuta 'make all' en la raiz."
    exit 1
fi

echo "=== INICIANDO PRUEBA DE ESTABILIDAD (Automática) ==="
echo "Total: 6 Workers | Intervalos: 40 segundos"

# ---------------------------------------------------------
# FASE 1: WORKERS 1 y 2
# ---------------------------------------------------------
echo ">> [T=0s] Iniciando Worker 1 y Worker 2..."

# CORRECCIÓN: Pasamos SOLO el nombre del archivo.
# El código C buscará en configs/estabilidad1.config automáticamente.
./bin/worker estabilidad1.config 1 &
PID_W1=$!
echo "   -> Worker 1 iniciado (PID: $PID_W1)"

./bin/worker estabilidad2.config 2 &
PID_W2=$!
echo "   -> Worker 2 iniciado (PID: $PID_W2)"

echo "   ... Esperando 40 segundos ..."
sleep 40

# ---------------------------------------------------------
# FASE 2: WORKERS 3 y 4
# ---------------------------------------------------------
echo ">> [T=40s] Iniciando Worker 3 y Worker 4..."

./bin/worker estabilidad3.config 3 &
echo "   -> Worker 3 iniciado (PID: $!)"

./bin/worker estabilidad4.config 4 &
echo "   -> Worker 4 iniciado (PID: $!)"

echo "   ... Esperando 40 segundos ..."
sleep 40

# ---------------------------------------------------------
# FASE 3: MATAR WORKERS 1 y 2
# ---------------------------------------------------------
echo ">> [T=80s] FINALIZANDO Worker 1 y Worker 2..."

kill -SIGINT $PID_W1
echo "   -> Worker 1 (PID $PID_W1) eliminado."

kill -SIGINT $PID_W2
echo "   -> Worker 2 (PID $PID_W2) eliminado."

echo "   ... Esperando 40 segundos ..."
sleep 40

# ---------------------------------------------------------
# FASE 4: WORKERS 5 y 6
# ---------------------------------------------------------
echo ">> [T=120s] Iniciando Worker 5 y Worker 6..."

./bin/worker estabilidad5.config 5 &
echo "   -> Worker 5 iniciado (PID: $!)"

./bin/worker estabilidad6.config 6 &
echo "   -> Worker 6 iniciado (PID: $!)"

# ---------------------------------------------------------
# FIN
# ---------------------------------------------------------
echo "=== SECUENCIA COMPLETADA ==="
echo "Los Workers 3, 4, 5 y 6 siguen corriendo."
wait