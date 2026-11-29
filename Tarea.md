Tarea 2: Lectores y escritores
Políticas de prioridad: monitores y operaciones atómicas
Sistemas Operativos, 2026
Cecilia Hernández
Modalidad: Grupos de 4 estudiantes
Fecha inicio: miércoles 11 de noviembre 2026
Fecha término: miércoles 2 de diciembre 2026
Objetivos de aprendizaje
Al completar esta tarea, el estudiante debería ser capaz de:
Implementar un monitor como una clase de C++ cuyos métodos públicos se ejecutan en
exclusión mutua, usando std::mutex y std::condition_variable sin espera activa.
Implementar y justificar políticas de prioridad entre lectoras y escritoras.
Diseñar una variante con std::atomic y CAS, sin mutex ni variables de condición.
Verificar invariantes, ausencia de carreras de datos y el cumplimiento de cada política mediante
una traza de admisión.
1. Descripción general
Implementar el problema de lectores y escritores con tres políticas de prioridad mediante un
monitor, y reimplementar la política de prioridad de escritores usando operaciones atómicas y CAS.
El propósito es comprobar la corrección y comparar el costo de esperar bloqueado (variables de
condición) frente a esperar activamente (atómicos). No se solicita una implementaciónlock-free.
El programa incluye ambas implementaciones y se elige una al ejecutarlo mediante el parámetro
modo (R1):

Modo cond, porcondition variables(variables de condición): selecciona la solución de la Parte I,
el monitor MonitorRW, que usa std::mutex y std::condition_variable. Una hebra que no puede
ingresar se bloquea sin consumir CPU hasta que otra la despierta. Funciona con las tres
políticas.
Modo atomic: selecciona la solución de la Parte II, ControlAtomicoRW, que usa solo opera-
ciones atómicas y CAS. Una hebra que no puede ingresar reintenta activamente, consumiendo
CPU. Funciona solo con la política de escritores.
Una hebra lectora consulta un registro compartido y una hebra escritora lo modifica. Deben
cumplirse siempre estas invariantes:

Pueden leer varias hebras al mismo tiempo.
Una escritora tiene acceso exclusivo: no coincide con lectoras ni con otras escritoras.
Se respetan las reglas de prioridad de la política elegida.
Interfaz común
Las dos implementaciones (monitor y versión atómica) deben derivar de la siguiente clase abs-
tracta, de modo que el resto del programa (hebras, registro y medición) sea el mismo para ambas:
1 class ControlRW {
2 public:
3 virtual ~ControlRW() = default;
4 virtual void entrar_lectura() = 0;
5 virtual void salir_lectura() = 0;
6 virtual void entrar_escritura() = 0;
7 virtual void salir_escritura() = 0;
8 };
Una hebra lectora ejecuta entrar_lectura(), accede al registro y luego salir_lectura(); una escritora
hace lo mismo con los métodos de escritura. El acceso al registro ocurre entre ambas llamadas, fuera
de los métodos de la clase.
2. Parte I: monitor con tres políticas (25 puntos)
Implementar la clase MonitorRW, derivada de ControlRW, con las tres políticas. Su estructura
mínima es:
1 enum class Politica { Lectores, Escritores, Fifo };
2
3 class MonitorRW : public ControlRW {
4 public:
5 explicit MonitorRW(Politica p);
6 void entrar_lectura() override;
7 void salir_lectura() override;
8 void entrar_escritura() override;
9 void salir_escritura() override;
10 std::vector obtener_traza(); // ver R
11 private:
12 Politica politica;
13 std::mutex m; // mutex del monitor
14 std::vector traza; // ver R
15 // variables de condición y estado de admisión, a definir
16 };

Se puede usar una sola clase con la política como parámetro o una clase por política, siempre que
todas cumplan estas reglas de monitor:
El estado de admisión (contadores, turnos, banderas) es privado: solo los métodos de la clase
lo leen o modifican.
Cada método público adquiere el mutex del monitor al comenzar (por ejemplo, con
std::unique_lock<std::mutex>) y lo libera al retornar. Así, los métodos públicos se ejecutan
en exclusión mutua. Ningún método público retorna manteniendo el mutex.
Un método que debe esperar lo hace con std::condition_variable::wait(), que libera el mutex
durante la espera y lo recupera antes de continuar.
R1. Interfaz y creación de hebras
El programa rw debe aceptar:
1 ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
El parámetro modo indica la implementación: cond corresponde a la solución con mutex y variables
de condición (Parte I) y atomic, a la solución con operaciones atómicas (Parte II); ver la Sección 1.
El parámetro politica toma los valores lectores, escritores o fifo.
La solución con mutex y variables de condición implementa las tres políticas; la solución con
operaciones atómicas implementa solo la política de escritores. El programa debe rechazar modos
y combinaciones no implementadas. Los parámetros indicanL≥ 1 lectoras,E≥ 1 escritoras, con
L+E≤ 1000 ,K≥ 1 operaciones por hebra y las duraciones simuladas, en microsegundos (≥ 0 ).
El parámetro opcional notraza desactiva la traza de R6 (solo para las mediciones de E2). Crear
lasL+Ehebras con std::thread y esperarlas con join(); si no se pueden crear todas, informar el
error y terminar después de esperar a las ya creadas. Rechazar parámetros inválidos y valores para
los que 2 EKo(L+E)Kno quepan en un long.
Notar queKes el número de operaciones (lecturas o escrituras de cada hebra) y dur_lec_us y
dur_esc_us son los tiempos en microsegundos en que hebras permanecen en cada o lectura o escritu-
ra simulados. Por ejemplo: “std::this_thread::sleep_for(std::chrono::microseconds(dur_esc_us));”.
R2. Registro compartido e invariantes
Inicializar en cero la siguiente estructura:
1 struct Registro {
2 long version = 0;
3 long doble_version = 0;
4 };

Cada escritora realiza version++ y luego doble_version = 2 * version; cada lectora lee ambos campos
y verifica que doble_version == 2 * version. El registro se accede solo durante el intervalo admitido
por el protocolo de lectores y escritores. El trabajo simulado (con std::this_thread::sleep_for())
se realiza dentro de ese intervalo, pero fuera de los métodos del monitor, es decir, sin mantener
adquirido su mutex. Si la duración es cero, no se realiza pausa. Al terminar, comprobar:
version_final=EK, doble_version_final= 2EK, inconsistencias= 0.
Además, comprobar que jamás coincida una escritora con otra hebra dentro del intervalo admitido.
Para instrumentar esta comprobación y el máximo de lectoras simultáneas, usar contadores de
diagnóstico std::atomic, separados del estado con que la clase decide la admisión. Cada hebra los
actualiza después de entrar y antes de salir; no se permiten accesos de diagnóstico que generen
carreras de datos.
R3. Política A: prioridad de lectores
Si no existe una escritora activa, una nueva lectora ingresa sin esperar, aunque haya escritoras
esperando. Si una escritora termina y hay lectoras y escritoras pendientes, las lectoras pendientes
tienen prioridad. Las escritoras solo ingresan cuando no hay lectoras activas ni pendientes. Un flujo
continuo de lectoras puede causar inanición de escritoras.
R4. Política B: prioridad de escritores
Desde que existe al menos una escritora esperando o activa, no ingresan nuevas lectoras. Las
lectoras activas terminan normalmente y, cuando el recurso queda libre, se atiende primero a las
escritoras pendientes. Puede ocurrir inanición de lectoras.
R5. Política C: política justa (FIFO)
Cada solicitud recibe un turno al registrarse en el monitor (turnos consecutivos, desde 0): ese
registro define su orden de llegada para efectos de la política. Debe respetarse dicho orden, admitiendo
simultáneamente a lectoras consecutivas, siempre que no haya una escritora con turno anterior
pendiente. Una escritora espera el término de las lectoras admitidas antes de su turno y bloquea el
ingreso de lectoras posteriores. No debe suponerse que std::mutex::lock() o notify_one() garantizan
FIFO: el orden lo implementa el programa. Suponiendo que las hebras progresan y sus operaciones
terminan, esta política evita inanición causada por adelantos indefinidos.
R6. Traza de admisión y verificador
El monitor debe registrar una traza de admisión: un atributo privado llamado traza, de tipo
std::vector<AnotacionTraza>. Cada anotación registra un paso de una solicitud:
1 enum class Tipo { Lectora, Escritora };
2 enum class Accion { Pide, Entra, Sale };
3
4 struct AnotacionTraza {
5 int hebra; // identificador lógico de la hebra
6 Tipo tipo;
7 Accion accion;
8 long turno; // turno FIFO; -1 en las otras políticas
9 };

entrar_*() agrega una anotación Pide en cuanto adquiere el mutex del monitor, antes de
esperar en una variable de condición, y una anotación Entra justo antes de retornar; salir_*()
agrega una anotación Sale.
Las anotaciones se agregan mientras el método mantiene el mutex del monitor. Por eso, el
orden del vector es exactamente el orden en que cambió el estado del monitor, sin necesidad
de relojes.
Para identificar a la hebra, cada hebra asigna al comenzar su identificador en una variable
global thread_local int id_hebra, que el monitor lee al agregar la anotación.
El método público obtener_traza() retorna una copia de la traza, también en exclusión mutua.
Después de los join(), una función verificar_traza(traza, politica) recorre la traza reconstruyendo el
número de lectoras y escritoras activas (entraron y no han salido) y pendientes (pidieron y no han
entrado), y comprueba las siguientes reglas en cada anotación Entra:
Política Regla que debe cumplirse
Todas Una escritora entra sin lectoras ni escritora activas; una lectora entra sin escritora
activa.
Lectores Una escritora entra sin lectoras pendientes. Además, si una lectora pide cuando
no hay escritora activa, la anotación siguiente es su Entra.
Escritores Una lectora entra sin escritoras pendientes.
FIFO Los ingresos siguen el orden de los turnos: elk-ésimo Entra de la traza (contando
desde 0) corresponde al turnok.
Si encuentra una violación, el verificador informa el número de la anotación y la regla incumplida.
Además, cuenta un indicador de evidencia que muestra que la regla llegó a ponerse a prueba en esa
ejecución:
Lectores: lectoras que entraron mientras había escritoras pendientes.
Escritores: lectoras que pidieron mientras había escritoras pendientes.
FIFO: lectoras que entraron mientras otra lectora estaba activa.
R7. Restricciones de la Parte I
Comprobar cada condición de espera con un ciclo while alrededor de wait(lock), o con la
sobrecarga wait(lock, predicado), que es equivalente.
Notificar a las hebras habilitadas al cambiar el estado. Se permiten condiciones separadas,
notify_all() o avisos por solicitud; un notify_one() a una hebra equivocada no puede dejar
bloqueada indefinidamente a otra que sí puede ingresar.
No utilizar std::shared_mutex, pthread_rwlock_t, semáforos, spinlocks ni ciclos de espera
activa en la versión con mutex y variables de condición.
No utilizar pausas para coordinar hebras; las pausas solo pueden simular el trabajodentrodel
recurso.
Mantener la misma carga y el mismo registro para las tres políticas.
3. Parte II: prioridad de escritores con atómicos y CAS (10 puntos)
R8. Clase de la versión atómica
Implementar la política de prioridad de escritores (R4) en la clase ControlAtomicoRW, derivada
de ControlRW, que se usa en el modo atomic. Debe conservar el registro compartido y las mismas
reglas de prioridad que la versión con mutex y variables de condición. Esta clase no es un monitor: sus
métodos no usan un mutex, por lo que pueden ejecutarse concurrentemente; la corrección depende
del protocolo atómico.

R9. Implementación mediante operaciones atómicas
Guardar el estado de sincronización en una única palabra: un atributo privado de tipo
std::atomic<std::uint64_t> que empaquete, en campos de bits separados, al menos: el
número de lectoras activas, si hay una escritora activa y el número de escritoras esperando.
Documentar el formato de la palabra y justificar que ningún campo se desborda con
L+E≤ 1000 (R1).
Comprobar que la palabra no se implementa con un candado interno, incluyendo en la clase:
1 static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
Utilizar operaciones como load(), fetch_add() y fetch_sub(), y CAS mediante compa-
re_exchange_weak() o compare_exchange_strong(), solo con sus argumentos básicos (por
ejemplo, estado.compare_exchange_weak(esperado, nuevo)). La admisión de cada lectora y
de cada escritora debe decidirse con un CAS exitoso sobre esa palabra.
Establecer un punto de decisión atómico. No basta comprobar por separado “no hay escritoras
activas ni esperando” y luego incrementar el número de lectoras: otra hebra podría modificar
el estado entre ambas operaciones. Por eso, las condiciones y el cambio deben referirse a la
misma palabra.
Una escritora debe quedar registrada como esperando antes de reintentar su admisión, de modo
que desde ese momento ninguna nueva lectora pueda ingresar. Al ser admitida, el mismo CAS
debe descontarla de las esperando y marcarla como activa.
Permitir varias lectoras simultáneas, sin serializar sus operaciones mediante un candado global
implementado con std::atomic_flag o una bandera CAS. La escritora debe seguir teniendo
acceso exclusivo.
En esta clase se prohíben std::mutex, std::condition_variable, std::shared_mutex, semáforos,
spinlocks de biblioteca y pthread_rwlock_t para decidir admisión.
La espera de una hebra que aún no puede ingresar será activa: podrá reintentar y, opcional-
mente, llamar a std::this_thread::yield(). No usar pausas para coordinar la admisión. Tampoco
usar std::atomic::wait() ni notify_one()/notify_all() de C++20, que convierten la espera en
bloqueante.
R10. Corrección, instrumentación y garantía de progreso
La versión atómica debe cumplir las mismas reglas de admisión que la política de escritores
en la versión con mutex y variables de condición. Deben verificarse las invariantes de R2.
Llevar contadores locales por hebra de intentos de admisión fallidos, separados por causa: re-
curso ocupado (escritora activa o, para una escritora, lectoras activas), escritoras esperando
(solo lectoras) y CAS fallido. Si en un intento se cumple más de una causa, contarlo como
recurso ocupado. Un CAS puede fallar porque otra hebra cambió la palabra o, con compa-
re_exchange_weak(), de forma espuria; ambos casos cuentan como CAS fallido. Sumar los
resultados después de los join(). Los fallos de lectoras por escritoras esperando son la evidencia
de que la prioridad de escritores actuó.
No se exige que el algoritmo sealock-free. Aunque utilice CAS y no tenga mutex, una hebra
puede depender de que otra termine una lectura o escritura y libere el acceso. Por ejemplo, si
una escritora adquiere el recurso y luego queda suspendida, las demás hebras pueden seguir
reintentando sin lograr completar sus operaciones. Esto no garantiza el progreso global reque-
rido porlock-free. Se evalúa sincronización correcta con atómicos, no una estructura de datos
lock-free.
En el informe: describir el formato de la palabra atómica, las condiciones de entrada/salida, el
papel de CAS, el mecanismo de espera y un entrelazamiento que explique por qué la solución no es
necesariamentelock-free. No basta con indicar que “usa CAS”.

4. Pruebas y comparación experimental (10 puntos)
E1. Corrección y prioridades
Ejecutar las tres políticas de la versión con mutex y variables de condición y la política de
escritores de la versión atómica al menos cinco veces para cada caso:

L E K dur_lec_us dur_esc_us
1 1 20 500 500
6 2 100 200 500
2 6 100 500 200
8 8 100 0 0
8 1 200 1000 100
La última configuración busca evidenciar la inanición de escritoras en la política de lectores; la
tercera, las esperas de las lectoras en la política de escritores.
Para cada ejecución informar:
En la versión con mutex y variables de condición: las invariantes de R2, el resultado del
verificador de traza (politica_ok) y el indicador de evidencia de R6.
En la versión atómica: las invariantes de R2 y los intentos fallidos separados por causa (R10).

Incluir en un anexo del informe, para cada política, un fragmento breve de traza donde se observe
la regla de prioridad (por ejemplo, en la política de escritores, una lectora que pide mientras una
escritora espera y entra después de ella). Una traza sin violaciones muestra que esa ejecución respetó
la política, no que toda ejecución posible lo haga; el indicador de evidencia muestra si la regla llegó
a ponerse a prueba. Con una sola lectora (primera configuración), la evidencia puede ser 0 aunque
la implementación sea correcta; analizarla en las configuraciones con varias lectoras.

E2. Costo de sincronización y análisis
Comparar la política de escritores en sus dos implementaciones, con mutex y variables de con-
dición y con operaciones atómicas, con las configuraciones de E1 y la traza desactivada (notraza).
La configuración sin pausas se ejecuta en E2 conK = 10000(L= 8,E= 8, duraciones 0): con
K= 100dura cerca de 1 ms y el tiempo medido corresponde casi solo a la creación de hebras. Para
cada ejecución informar:

Tiempo total de pared con std::chrono::steady_clock.
Tiempo de CPU del proceso con clock_gettime() y CLOCK_PROCESS_CPUTIME_ID.
Tiempo de espera de cada solicitud, desde que la hebra llama a entrar_*() hasta que el método
retorna; informar promedio y máximo separados para lectoras y escritoras, además del máximo
de lectoras simultáneas.
Cantidad de intentos de admisión fallidos del modo atomic.
Presentar promedios de cinco ejecuciones y discutir el efecto de la contención y de la espera activa.
Usar la misma región de medición en todas las variantes (desde antes de comenzar el trabajo hasta
completar todos los join()); separar, si se desea, los tiempos de creación de hebras. El tiempo de
CPU incluye trabajo de todas las hebras; por sí solo no mide exclusivamente el costo de espera. Una
ejecución rápida o sin inanición no garantiza corrección ni equidad en todos los entrelazamientos.

5. Informe y entrega (5 puntos)
Entregar un archivo pdf de 8 páginas que incluya repositorio donde se encuentra su implemen-
tación, el cual debe contener un readme.txt con la forma de compilar y ejecutar para reproducir sus
resultados. El informe debe incluir:

Integrantes del grupo y distribución del trabajo.
Diseño de la clase MonitorRW: estado privado, variables de condición y condiciones de admisión
de las tres políticas.
Diseño de ControlAtomicoRW: formato de la palabra empaquetada, uso de CAS, explicación
de la espera activa y de por qué no se exige una soluciónlock-free.
Traza de admisión, reglas del verificador, invariantes verificadas y comparación experimental.
Discusión de tiempo de ejecución, tiempo de CPU, equidad e inanición y conclusiones.
Ejemplos de ejecución (los tiempos dependen de cada equipo):
1 ./rw cond escritores 6 2 100 200 500
2 ./rw atomic escritores 6 2 100 200 500
3 ./rw cond escritores 6 2 100 200 500 notraza

La versión atómica (modo atomic) solo debe funcionar para la política de escritores; la versión
con mutex y variables de condición (modo cond) debe funcionar para las tres políticas. El programa
debe imprimir un resumen con modo, política, número de operaciones, valores finales, inconsistencias,
lectores simultáneos, tiempos, verificación correcto=SI/NO y, en la versión con mutex y variables de
condición con traza, politica_ok=SI/NO y el indicador de evidencia.
Compilación: el ejecutable rw se genera con make. La regla del Makefile puede usar, por ejemplo:
1 g++ -std=c++17 -O2 -Wall -Wextra -pthread rw.cpp monitor_rw.cpp
2 control_atomico_rw.cpp verificador.cpp -o rw

Si se agregan programas de prueba con su propio main(), deben compilarse como ejecutables sepa-
rados. Se sugiere utilizarThreadSanitizer(-fsanitize=thread) oHelgrind para apoyar la búsqueda
de carreras de datos, indicando sus limitaciones. La ausencia de alertas no constituye una prueba de
corrección.
6. Presentación (10 puntos)
Cada grupo presenta su trabajo en una sesión cuya fecha se informará oportunamente, con una
duración de 10 minutos mas sesión de preguntas. La presentación debe:
Explicar el diseño de la clase monitor, en especial la política FIFO, y el formato y protocolo
de la palabra atómica. Debe incluir los algoritmos mas relevantes.
Resumir el análisis comparación entre la versión con mutex y variables de condición y la versión
atómica.
Todos los integrantes deben participar. Las preguntas pueden dirigirse a cualquier integrante, sobre
cualquier parte de la solución.
7. Rúbrica de evaluación (60 puntos totales)
Criterio Puntos
Parte I: monitor (25)
Hebras, clase monitor (estado privado y métodos públicos en exclusión mu-
tua), registro compartido, invariantes y ausencia de carreras
6
Prioridad de lectores con el monitor 5
Prioridad de escritores con el monitor 5
Política FIFO con turnos y lectoras concurrentes 9
Parte II: atómicos (10)
Palabra empaquetada, admisión con CAS y reglas de prioridad de escritores 7
Intentos fallidos por causa y justificación de progreso 3
Pruebas y comparación (10)
Traza de admisión, verificador de políticas y fragmentos de traza 5
Comparación entre mutex con variables de condición y atómicos: tiempos,
CPU, espera y discusión
5
Informe, Makefile e instrucciones de uso 5
Presentación 10
Total 60