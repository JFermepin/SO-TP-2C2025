#!/bin/bash

# --- 1. MAGIA DE DIRECTORIOS ---
# Vamos al directorio del script (pruebas) y subimos un nivel (..)
# Ahora el script "piensa" que está parado en la carpeta query_control
cd "$(dirname "$0")/.."

# --- CONFIGURACIÓN ---
ARCHIVOS=("AGING_1" "AGING_2" "AGING_3" "AGING_4")
CANTIDAD=25
PRIORIDAD=20
CFG="query.config"
LOG_DIR="logs_estabilidad"

# --- INIT ---
# Como ya hicimos el cd arriba, $(pwd) ahora es .../query_control
# Entonces ../utils/bin apunta correctamente a la carpeta hermana.
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$(pwd)/../utils/bin

# Limpiamos logs
rm -rf $LOG_DIR && mkdir -p $LOG_DIR

echo "=== INICIANDO CARGA DE QUERIES (Desde subcarpeta pruebas) ==="
echo "Se lanzarán 100 queries en segundo plano."

# Verificación de seguridad
if [ ! -f "./bin/query_control" ]; then
    echo "ERROR: No encuentro bin/query_control. Asegurate de estar compilado."
    exit 1
fi

TOTAL=0
for ARCHIVO in "${ARCHIVOS[@]}"; do
    echo ">> Lanzando lote $ARCHIVO..."
    for ((i=1; i<=CANTIDAD; i++)); do
        LOG="$LOG_DIR/${ARCHIVO}_${i}.log"
        
        # IMPORTANTE: Si tus archivos de script están dentro de la carpeta 'queries/',
        # asegúrate de pasar la ruta correcta aquí. 
        # Si el C espera "queries/AGING_1", pon: "queries/$ARCHIVO"
        # Si el C espera solo "AGING_1", déjalo así.
        
        ./bin/query_control $CFG "$ARCHIVO" $PRIORIDAD > "$LOG" 2>&1 &
        
        TOTAL=$((TOTAL+1))
        # Pequeñísimo delay para no colapsar la creación de sockets
        sleep 0.1 
    done
done

echo "=== ¡100 QUERIES LANZADAS! ==="
echo "Ahora espera a que terminen mientras el script de Workers hace su magia."
echo "Puedes monitorear el progreso con: ls -1 $LOG_DIR | wc -l"
wait