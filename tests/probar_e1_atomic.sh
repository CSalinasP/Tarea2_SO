#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
make -B rw >&2
printf '%s\n' 'politica,L,E,K,dur_lec_us,dur_esc_us,repeticion,version,version_esperada,doble_version,doble_esperada,inconsistencias,violaciones_exclusion,correcto,fallos_recurso_ocupado,fallos_escritoras_esperando,fallos_cas,estado'

fallos=0
while read -r l e k lectura escritura; do
    esperado=$((e * k))
    for repeticion in {1..5}; do
        estado=OK
        declare -A datos=()
        if salida=$(timeout 30s ./rw atomic escritores "$l" "$e" "$k" "$lectura" "$escritura"); then
            for campo in $salida; do
                if [[ $campo =~ ^([a-z_]+)=([0-9]+|SI|NO)$ ]]; then
                    datos[${BASH_REMATCH[1]}]=${BASH_REMATCH[2]}
                fi
            done
            for clave in fallos_recurso_ocupado fallos_escritoras_esperando fallos_cas; do
                [[ ${datos[$clave]:-} =~ ^[0-9]+$ ]] || estado=ERROR_SALIDA
            done
            if [[ ${datos[correcto]:-} != SI || ${datos[version_final]:-} != "$esperado" ||
                  ${datos[doble_version_final]:-} != "$((2 * esperado))" ||
                  ${datos[inconsistencias]:-} != 0 || ${datos[violaciones_exclusion]:-} != 0 ]]; then
                estado=ERROR_R2
            fi
        else
            codigo=$?
            estado="ERROR_$codigo"
            if [[ $codigo == 124 ]]; then estado=TIMEOUT; fi
        fi
        [[ $estado == OK ]] || fallos=1
        fila=(escritores "$l" "$e" "$k" "$lectura" "$escritura" "$repeticion"
              "${datos[version_final]:-}" "$esperado" "${datos[doble_version_final]:-}" "$((2 * esperado))"
              "${datos[inconsistencias]:-}" "${datos[violaciones_exclusion]:-}" "${datos[correcto]:-}"
              "${datos[fallos_recurso_ocupado]:-}" "${datos[fallos_escritoras_esperando]:-}" "${datos[fallos_cas]:-}" "$estado")
        (IFS=,; echo "${fila[*]}")
    done
done <<'CASOS'
1 1 20 500 500
6 2 100 200 500
2 6 100 500 200
8 8 100 0 0
8 1 200 1000 100
CASOS
exit "$fallos"
