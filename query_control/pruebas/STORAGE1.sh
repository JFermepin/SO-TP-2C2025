#!/bin/bash
# Script corregido para correr Query Control desde 'query_control/pruebas/'

# 1. Ajuste de Directorio:
#    Vamos al directorio del script y subimos un nivel (..)
#    Esto nos deja parados en la carpeta 'query_control' principal.
cd "$(dirname "$0")/.."

# 2. Configurar librerías
#    Ahora que estamos en 'query_control', '../utils/bin' apunta correctamente a la raíz del proyecto.
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$(pwd)/../utils/bin

# 3. Ejecutar
echo "=== INICIANDO QUERY CONTROL (Desde subcarpeta pruebas) ==="

# Verificamos si existe el binario en 'query_control/bin/query_control'
if [ ! -f "./bin/query_control" ]; then
    echo "ERROR: No se encuentra bin/query_control. Asegurate de estar compilado (make all)."
    read
    exit 1
fi

# Ejecutamos las 4 instancias pasando config y prioridad
# Se asume que el binario recibe: ./query_control [archivo.config] [prioridad]

./bin/query_control query.config STORAGE_1 0 &
sleep 0.5

./bin/query_control query.config STORAGE_2 2 &
sleep 0.5

./bin/query_control query.config STORAGE_3 4 &
sleep 0.5

./bin/query_control query.config STORAGE_4 6 &

echo -e "\n\n[Proceso terminado. Presiona ENTER para salir]"
read