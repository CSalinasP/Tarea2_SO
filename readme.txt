Tarea 2 de Sistemas Operativos
Lectores y escritores

Compilar y ejecutar
-------------------

Desde la raíz del repositorio, en Linux con make y g++ compatible con C++17, ejecutar

    make
    ./rw cond fifo 6 2 100 200 500
    ./rw atomic escritores 6 2 100 200 500 notraza

La interfaz es

    ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

L es el número de hebras lectoras, E el de escritoras y K el número de operaciones
por hebra. Los tres son enteros positivos y L + E puede llegar a 1000. Las
duraciones se expresan en microsegundos y admiten cero. Los totales 2 × E × K y
(L + E) × K deben caber en un long.

En modo cond se puede elegir lectores, escritores o fifo. Este modo registra la
traza por defecto. El modo atomic admite escritores. Para repetir E2 se pasa
notraza en ambos modos. El comando make clean elimina los ejecutables de trabajo.

Interpretar la salida
---------------------

En los dos ejemplos se esperan version_final=200, doble_version_final=400,
inconsistencias=0, violaciones_exclusion=0 y correcto=SI. En cond con traza
también se imprimen politica_ok y evidencia. Con FIFO, evidencia cuenta cuántas
lectoras entraron mientras había otra lectora activa. El modo atomic informa los
intentos fallidos por recurso ocupado, por escritoras esperando y por CAS.

Los tiempos de pared y CPU se expresan en segundos. La región medida comienza
antes de crear las hebras y termina después de todos los join(). El tiempo de CPU
acumula el trabajo de las hebras del proceso. Las esperas en microsegundos miden
cada llamada a entrar_lectura() o entrar_escritura() hasta su retorno. El trabajo
simulado se realiza después de esa admisión.

Configuraciones de los experimentos
-----------------------------------

Caso   L   E   K en E1   K en E2   dur_lec_us   dur_esc_us
 I     1   1        20        20          500          500
 II    6   2       100       100          200          500
 III   2   6       100       100          500          200
 IV    8   8       100     10000            0            0
 V     8   1       200       200         1000          100

E1. Reproducir las pruebas de corrección
---------------------------------------

Se necesitan Bash y el comando GNU timeout. Desde la raíz, ejecutar

    e1_destino=$(mktemp -d)
    bash tests/probar_e1_cond.sh > "$e1_destino/resultados_e1_cond.csv"
    bash tests/probar_e1_atomic.sh > "$e1_destino/resultados_e1_atomic.csv"
    echo "$e1_destino"

Cada script compila su ejecutable y realiza cinco repeticiones de cada caso.
El primero usa rw_e1_cond para verificar las tres políticas con traza y contar las
operaciones completadas. El segundo ejecuta rw atomic escritores. Se esperan
75 y 25 filas de datos, respectivamente. La columna estado indica el resultado
de cada corrida. Las series del grupo están en tests/resultados_e1_cond.csv
y tests/resultados_e1_atomic.csv.

E2. Reproducir las mediciones y sus promedios
--------------------------------------------

Los archivos tests/resultados_e2.csv y tests/resumen_e2.csv contienen las 50
corridas individuales y los diez promedios de esta serie. Se compiló la revisión
c8ff337 con g++ 15.2.0 y las opciones del Makefile (-std=c++17 -O2 -Wall -Wextra
-pthread), en Ubuntu 26.04.1 LTS sobre WSL2, x86_64, Intel Core i7-13650HX con
20 procesadores lógicos disponibles. Cada proceso terminó antes de iniciar el
siguiente. El orden de cond y atomic se alternó entre repeticiones. Los tiempos,
la concurrencia y los reintentos varían con la carga y el planificador.

En el CSV individual, orden indica la posición real de lanzamiento y repeticion
va de 1 a 5 dentro de cada caso y modo. Las columnas de fallos quedan vacías para
cond. Un cero en atomic representa un contador medido cuyo valor fue cero.
El resumen usa la media aritmética de las cinco filas de cada grupo. En particular,
las esperas máximas y max_lectoras_simultaneas son promedios de los cinco máximos
individuales. Los CSV usan coma como separador y punto decimal.

La pestaña Resumen_E2 de la planilla del grupo convierte las esperas a milisegundos
para las tablas del informe. Se puede abrir desde el enlace en readme.md.

Para crear ambos CSV en un directorio temporal nuevo, copiar el bloque completo
en Bash desde la raíz. Se necesita Python 3.7 o posterior con su biblioteca estándar.

make
e2_destino=$(mktemp -d)
python3 - "$e2_destino" <<'PY'
import csv
import subprocess
import sys
from collections import defaultdict
from decimal import Decimal
from pathlib import Path

destino = Path(sys.argv[1])
casos = [(1, 1, 20, 500, 500), (6, 2, 100, 200, 500),
         (2, 6, 100, 500, 200), (8, 8, 10000, 0, 0), (8, 1, 200, 1000, 100)]
config = "modo politica L E K dur_lec_us dur_esc_us traza".split()
medidas = ["tiempo_pared_s", "tiempo_cpu_s", "espera_lectoras_prom_us",
           "espera_lectoras_max_us", "espera_escritoras_prom_us",
           "espera_escritoras_max_us", "max_lectoras_simultaneas"]
fallos = ["fallos_recurso_ocupado", "fallos_escritoras_esperando", "fallos_cas"]
control = ["version_final", "doble_version_final", "inconsistencias",
           "violaciones_exclusion", "correcto"]
filas = []
grupos = defaultdict(list)
for i, caso in enumerate(casos):
    for rep in range(1, 6):
        modos = ("cond", "atomic") if (i + rep) % 2 else ("atomic", "cond")
        for modo in modos:
            cmd = ["./rw", modo, "escritores", *map(str, caso), "notraza"]
            salida = subprocess.check_output(cmd, text=True, timeout=60)
            fila = dict(campo.split("=", 1) for campo in salida.split())
            esperado = caso[1] * caso[2]
            if (fila["correcto"] != "SI" or int(fila["version_final"]) != esperado
                    or int(fila["doble_version_final"]) != 2 * esperado
                    or fila["inconsistencias"] != "0" or fila["violaciones_exclusion"] != "0"):
                raise RuntimeError(salida)
            fila.update(orden=len(filas) + 1, repeticion=rep, traza="NO")
            filas.append(fila)
            grupos[caso, modo].append(fila)

def guardar(nombre, columnas, registros):
    with (destino / nombre).open("x", encoding="utf-8", newline="") as archivo:
        tabla = csv.DictWriter(archivo, fieldnames=columnas, lineterminator="\n")
        tabla.writeheader()
        tabla.writerows(registros)

resumen = []
for caso in casos:
    for modo in ("cond", "atomic"):
        grupo = grupos[caso, modo]
        fila = {campo: grupo[0][campo] for campo in config}
        fila["repeticiones"] = len(grupo)
        for campo in medidas + (fallos if modo == "atomic" else []):
            media = sum(Decimal(r[campo]) for r in grupo) / len(grupo)
            fila[campo] = format(media, "f")
        resumen.append(fila)

guardar("resultados_e2.csv", ["orden", "repeticion"] + config + medidas + fallos + control, filas)
guardar("resumen_e2.csv", config + ["repeticiones"] + medidas + fallos, resumen)
print(destino.resolve())
PY
