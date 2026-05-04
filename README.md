# TP UTNSO

## Descripción del proyecto

Sistema distribuido simulado desarrollado como Trabajo Práctico de la materia **Sistemas Operativos** de la **UTN FRBA** (2° cuatrimestre 2025).

El sistema conlleva una simulacion de Sistema Operativo sobre un sistema de archivos distribuido, compuesto por cuatro módulos que se comunican mediante sockets:

- **Query Control**: cliente que envía archivos de consulta al Master junto con una prioridad.
- **Master**: planificador central que distribuye consultas a los Workers usando los algoritmos `FIFO` o `PRIORIDADES` (con aging configurable).
- **Worker**: ejecuta las instrucciones de cada consulta (`CREATE`, `WRITE`, `READ`, `COMMIT`, etc.) a través de una MMU propia que gestiona memoria virtual paginada respaldada por el Storage.
- **Storage**: sistema de archivos persistente con asignación por bitmap, tabla hash de bloques y retardos configurables para simular accesos a disco.

La comunicación entre módulos usa un protocolo de serialización propio implementado en la biblioteca compartida `utils`.

## Dependencias

Para poder compilar y ejecutar el proyecto, es necesario tener instalada la
biblioteca [so-commons-library] de la cátedra:

```bash
git clone https://github.com/sisoputnfrba/so-commons-library
cd so-commons-library
make debug
make install
```

## Compilación y ejecución

Cada módulo del proyecto se compila de forma independiente a través de un
archivo `makefile`. Para compilar un módulo, es necesario ejecutar el comando
`make` desde la carpeta correspondiente.

El ejecutable resultante de la compilación se guardará en la carpeta `bin` del
módulo. Ejemplo:

```sh
cd master
make
./bin/master
```

## Importar desde Visual Studio Code

Para importar el workspace, debemos abrir el archivo `tp.code-workspace` desde
la interfaz o ejecutando el siguiente comando desde la carpeta raíz del
repositorio:

```bash
code tp.code-workspace
```
