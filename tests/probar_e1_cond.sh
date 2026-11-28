#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
make rw_e1_cond >&2
printf '%s\n' 'politica,L,E,K,dur_lec_us,dur_esc_us,repeticion,version,version_esperada,doble_version,doble_esperada,inconsistencias,violaciones_exclusion,correcto,politica_ok,evidencia,estado'
fallos=0
for politica in lectores escritores fifo; do
    while read -r l e k lectura escritura; do
        for repeticion in {1..5}; do
            estado=OK
            if datos=$(timeout 30s ./rw_e1_cond cond "$politica" "$l" "$e" "$k" "$lectura" "$escritura"); then
                :
            else
                codigo=$?
                estado="ERROR_$codigo"
                if [[ $codigo == 124 ]]; then estado=TIMEOUT; fi
                fallos=1
            fi
            printf '%s,%s,%s,%s,%s,%s,%s,%s,%s\n' "$politica" "$l" "$e" "$k" "$lectura" "$escritura" "$repeticion" "${datos:-,,,,,,,,}" "$estado"
        done
    done <<'CASOS'
1 1 20 500 500
6 2 100 200 500
2 6 100 500 200
8 8 100 0 0
8 1 200 1000 100
CASOS
done
exit "$fallos"
