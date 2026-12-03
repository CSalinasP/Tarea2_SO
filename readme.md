# Tarea 2 de Sistemas Operativos — Lectores y escritores

Simulador en C++17. El modo `cond` implementa prioridad de lectores, prioridad de escritores y FIFO con un monitor. El modo `atomic` implementa prioridad de escritores sobre una palabra de 64 bits mediante CAS.

## Compilar y ejecutar en Linux

```bash
make
./rw cond fifo 6 2 100 200 500
./rw atomic escritores 6 2 100 200 500 notraza
```

La [guía de uso y reproducción](readme.txt) explica los argumentos, la salida y los comandos para repetir los experimentos.

## Resultados

| Experimento | Datos |
| --- | --- |
| E1. Corrección y prioridades | [75 corridas del monitor](tests/resultados_e1_cond.csv) y [25 corridas atómicas](tests/resultados_e1_atomic.csv) |
| E2. Costo de sincronización con prioridad de escritores | [50 mediciones individuales](tests/resultados_e2.csv) y [10 promedios de cinco corridas](tests/resumen_e2.csv) |

La [planilla del grupo](https://docs.google.com/spreadsheets/d/1Hf5fWVdwvE4tgh6286a9Oc3VIW5s8UqlX_CUcV2bKcM/edit#gid=64260202) reúne ambos experimentos. La pestaña `Resumen_E2` presenta las esperas en milisegundos y los reintentos atómicos por causa.
