#!/bin/bash
# Script corregido para correr Storage desde 'storage/pruebas/'

# 1. Ajuste de Directorio:
#    Vamos al directorio del script y subimos un nivel (..)
#    Esto nos deja parados en la carpeta 'storage' principal.
cd "$(dirname "$0")/.."

# 2. Configurar librerías
#    Ahora que estamos en 'storage', '../utils/bin' apunta correctamente a la raíz del proyecto.
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$(pwd)/../utils/bin

# 3. Ejecutar
echo "=== INICIANDO STORAGE (Desde subcarpeta pruebas) ==="

# Verificamos si existe el binario en 'storage/bin/storage'
if [ ! -f "./bin/storage" ]; then
    echo "ERROR: No se encuentra bin/storage. Asegurate de estar compilado (make all)."
    read
    exit 1
fi

# Ejecutamos pasando el archivo de config
# Si tus configs están en 'storage/configs/', con pasar el nombre suele bastar
# si tu código hace string_from_format("configs/%s.config", ...).
./bin/storage memoriaworker.config

echo -e "\n\n[Proceso terminado. Presiona ENTER para salir]"
read
