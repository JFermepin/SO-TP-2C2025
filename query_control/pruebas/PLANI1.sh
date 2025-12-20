#!/bin/bash

# 1. Salir de la carpeta "pruebas" e ir a "query_control"
cd ..

# 2. Asegurarnos que existan los directorios necesarios (por si acaso)
# Nota: Si tu codigo no guarda en "logs/", lo guardará en la raiz. No pasa nada.
mkdir -p logs

echo "Preparando entorno..."

# --- EL TRUCO ---
# Copiamos las queries desde la carpeta general a ESTA carpeta.
# Al tenerlas acá, podemos llamarlas solo por su nombre "FIFO_1"
# en vez de "../queries/FIFO_1". Esto evita que el nombre del log se rompa.
cp ../queries/FIFO_1 .
cp ../queries/FIFO_2 .
cp ../queries/FIFO_3 .
cp ../queries/FIFO_4 .

# Definimos variables locales
BIN_QC="./bin/query_control"
CONFIG_QC="query.config"

echo "Enviando queries..."

# 3. Ejecutamos usando SOLO EL NOMBRE DEL ARCHIVO (sin rutas)
$BIN_QC "$CONFIG_QC" "FIFO_1" 4 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "FIFO_2" 3 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "FIFO_3" 5 &
sleep 0.1
$BIN_QC "$CONFIG_QC" "FIFO_4" 1 &
sleep 0.1

# Esperamos a que terminen todos los procesos en segundo plano
wait

# 4. Limpieza: Borramos las copias de los archivos .txt para no dejar basura
rm FIFO_1 FIFO_2 FIFO_3 FIFO_4

echo "Prueba terminada exitosamente."