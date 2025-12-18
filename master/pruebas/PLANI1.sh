#!/bin/bash
# Script corregido para correr desde master/pruebas/

# 1. Magia de rutas: 
#    Vamos al directorio donde está este script y subimos un nivel (..)
#    Esto nos deja parados en la carpeta 'master', sin importar desde dónde llames al script.
cd "$(dirname "$0")/.."

# --- A PARTIR DE AQUI, TODO FUNCIONA COMO ANTES ---
# (Porque el sistema "cree" que estás en la carpeta master)

# 2. Configurar librerías
#    Como ya estamos en 'master', ../utils/bin funciona perfecto.
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$(pwd)/../utils/bin

# 3. Ejecutar
echo "=== MASTER (Desde subcarpeta pruebas) ==="

# Verifica que exista el binario por si acaso
if [ ! -f "./bin/master" ]; then
    echo "ERROR: No encuentro bin/master. Asegurate de haber compilado (make all)."
    read
    exit 1
fi

# Ejecutamos.
# IMPORTANTE: Si tu código C busca configs en la carpeta "configs/", 
# asegúrate de pasar el nombre correcto (ej: PLANI1 o plani1.config).
./bin/master plani1.config

echo -e "\n\n[Fin. Enter para cerrar]"
read
