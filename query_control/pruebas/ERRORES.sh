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

./bin/query_control query.config ESCRITURA_ARCHIVO_COMMITED 1 &
sleep 5

./bin/query_control query.config FILE_EXISTENTE 1 &
sleep 5

./bin/query_control query.config LECTURA_FUERA_DEL_LIMITE 1 &
sleep 5

./bin/query_control query.config TAG_EXISTENTE 1 &

echo -e "\n\n[Proceso terminado. Presiona ENTER para salir]"
read