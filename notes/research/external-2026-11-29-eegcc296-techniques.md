# Investigación externa 1 — Técnicas de matching con SCE EE-GCC 2.96

**Fecha:** 29 de noviembre de 2026  
**Destino:** Claude / Orca — *Rule of Rose* SLUS-21448  
**Compilación objetivo aportada por el proyecto:** SCE `2.96-ee-001003-1`, C++ R5900, `-Os -G0 -fno-exceptions -fno-strict-aliasing`, SCE as 2.10.  
**Método:** revisión de documentación técnica pública y ejemplos identificados por nombre/dirección; **no se compilaron variantes con el toolchain de Rule of Rose**. Los «MATCH» citados corresponden exclusivamente a los proyectos autores de las fuentes.

## Resultado ejecutivo

1. **Mayor transferencia inmediata:** la documentación de GT4 identifica los pases `dbr/reorg`, `sched1`, `local-alloc`, `global`, `reload`, `CSE/GCSE` y ejemplos que sí alcanzaron matching con EE-GCC 2.96. Separa mecánica del compilador de transformación de código fuente.
2. **No extrapolar flags:** GT4 y el playbook de Xenosaga publican pruebas sobre todo con `-O2`; el proyecto de RoR tiene **`-Os` y `-fno-strict-aliasing`**. Por tanto, las técnicas son candidatos controlados, no resultados empíricos RoR. Por ejemplo, no copiar la recomendación de `-fno-strict-aliasing` desde otra biblioteca: **ya forma parte de los flags de RoR**.
3. **Ramas likely:** prueben primero nothrow del callee y la disposición de bloques/retornos. El bit likely no tiene una palabra reservada C++; lo selecciona la fase final de rellenado de *delay slots*.
4. **Direcciones `%hi`:** diferencien si el ensamblador mantiene la dirección completa (`lui+addiu`) o solo el high; comprueben CSE/GCSE antes de mover locales.
5. **Registros:** `$sN` intercambiados suelen apuntar a distinta prioridad de pseudorregistros o cruce de llamadas; `$fN` también depende de `sched1`. `-da -S` más volcados `.lreg/.greg/.dbr` es la evidencia más útil.

## 1. Fuentes primarias y grado de confianza

| Código | Fuente | Flags de los ejemplos | Naturaleza |
|---|---|---|---|
| G1 | [GT4: `knowledge/ee-gcc-2.96.md`](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) ([versión texto con líneas](https://raw.githubusercontent.com/gustavocanepa/gt4-decomp/master/knowledge/ee-gcc-2.96.md)) | `-O2 -G0`; distintos perfiles por biblioteca | Guía con funciones concretas y marcadores `(probe)` |
| G2 | [GT4: `knowledge/gcc296-codegen-map.md`](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) | EE-GCC 2.96, sobre todo `-O2` | Análisis de pases RTL, prioridades, tabla de ensayos exitosos y abiertos |
| G3 | [GT4: `knowledge/gt4.md`](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gt4.md) | por perfil | Pistas de flags e identificación de bibliotecas |
| X1 | [LinuxJessi: `docs/MATCHING-PLAYBOOK.md`](https://github.com/LinuxJessi/decomp-compat-kit/blob/main/docs/MATCHING-PLAYBOOK.md) ([texto con líneas](https://raw.githubusercontent.com/LinuxJessi/decomp-compat-kit/main/docs/MATCHING-PLAYBOOK.md)) | EE-GCC 2.96 `-O2`, Xenosaga I/III | Idiomas documentados con funciones y un verificador por bytes |
| S1 | [Shadow of the Colossus: `docs/findings.md`](https://github.com/TheRealestNwah/sotc-decomp/blob/main/docs/findings.md) | EE-GCC 2.96 `-O2 -G0` | Corrobora toolchain; **no** confirma recetas `-Os` |
| R1 | [Ratchet & Clank 3: notas de herramientas](https://github-wiki-see.page/m/vetusmagnus/rac3-uya-decomp/wiki/Tools) | ver perfil propio | Ejemplo de puntuador alineado y diagnóstico del asignador, no necesariamente el mismo EE-GCC/flags |
| P1 | [PES6 decomp](https://github.com/Subarasheese/pes6decomp) | múltiples compiladores | Advierte del ensamblador SCE 2.10 para ciertos objetos SDK |

**Interpretación:** “confirmado en GT4/Xenosaga” se refiere al matching descrito por su autor; “por probar en RoR” significa que el compilador y las flags no se han contrastado aquí. No se encontró una fuente pública que demostrara todas las técnicas bajo la combinación exacta de RoR.

## 2. Problema A — `bnel/beql` frente a `bne/beq`

### A1. Es el planificador de delay slots, no una sintaxis C++ especial — **confirmado en fuente externa, transferibilidad probable**

El mapa de GT4 sitúa la decisión en `reorg.c`: primero `fill_simple_delay_slots`, luego `fill_eager_delay_slots` y `fill_slots_from_thread`, con análisis de vivacidad en `resource.c`. Una instrucción traída de un camino pero peligrosa en otro se ejecuta sólo cuando se toma el salto, por lo que aparece la versión `...l`. La probabilidad de rama, el tipo de salto y la vivacidad pueden cambiar la decisión. Consultar [G2, apartado «Delay-slot filler choices and branch-likely»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md); [G1, «Branches, conditions and branch-likely»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md).

### A2. `throw()` en prototipos de callees — **MATCH documentado en GT4, probar en RoR**

```cpp
// Variante 1: prototipo declarado, posible desconocimiento de no-throw
extern "C" int check(void *);

// Variante 2: la misma función real, con especificación C++ de no lanzar
extern "C" int check(void *) throw();
```

No es una transformación de lógica: afecta a cómo el frontend de G++ 2.96 marca la llamada y cómo `reorg` calcula los registros vivos en los caminos. **No añadir `throw()` si no se ha verificado que la función no lanza**. GT4 describe `RaceSimplePanel__virtual_05` de 25 diferencias a MATCH y varios residuos `bnel`/`bne`. Importa si el callee está **definido antes en la misma unidad de traducción**: una reconstrucción de una sola función por archivo puede perder información. [G1, sección «Library code compiled from its public source»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) y líneas 512–519 de su texto renderizado. `-fno-exceptions` por sí solo no vuelve equivalentes los dos casos de declaración.

### A3. Invertir polaridad y orden físico de los brazos — **observación y probes GT4, `-O2`**

```cpp
// Variante A
if (x < 0) { code = -1; x = -x; }
else { code = 1; }

// Variante B, misma semántica del caso citado
if (x >= 0) { code = 1; }
else { code = -1; x = -x; }
```

GT4 documenta `bgezl` frente a `bgez` en patrones de este tipo. Anotar además la instrucción del *delay slot* y no comparar sólo el mnemónico. [G1, «Branches»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md).

### A4. Guardas/retornos en bloques separados frente a condición compuesta — **documentado por GT4, éxito variable**

```cpp
// A: dos salidas, bloques separados
if (bad) return 0;
if (probe()) return 0;
return 1;

// B: un test compuesto
if (bad || probe()) return 0;
return 1;
```

GT4 informa que ciertas variantes crean un `BARRIER`/label que modifica el análisis de liveness y si la instrucción del objetivo puede ocupar el slot sin annulment. **No son garantía de MATCH;** el propio ejemplo `func_00564990` conserva diferencias de registros. [G2, «8c. beql/bnel»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md).

### A5. `return` temprano, retorno final y temporales de resultado — **casos GT4**

```cpp
// A
if (f() != 0) return 0;
work();
return 1;

// B: semántica equivalente si f()==0 significa éxito
if (f() == 0) { work(); return 1; }
return 0;
```

Una forma documentada deja un `0` en el slot de `bnel` y la otra usa una rama normal. **Conservar el significado de `f()` y cualquier efecto secundario**. Mover `result=0` arriba puede cambiar qué bloque define `$v0`. [G1, «Branches»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md), [G2, «$v0/$v1»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md).

### A6. `__builtin_expect`, bucles y delay-slot filler — **confirmado externamente, no receta universal**

```cpp
if (__builtin_expect(flag != 0, 0)) { rare_path(); }
// comparar con: if (flag != 0) { rare_path(); }
```

El cambio puede alterar `REG_BR_PROB`, orden de bloques y `reorg`. No inventar un perfil de probabilidad de la fuente original a partir de un solo `bnel`; varios pases pueden causar el mismo resultado. La guía de GT4 documenta casos y abiertos; Xenosaga señala que `for`, `while`, `do/while` y la posición de la inicialización pueden modificar el *loop peeling*. [G2, «Delay-slot filler»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md), [X1, «Control flow and layout»](https://github.com/LinuxJessi/decomp-compat-kit/blob/main/docs/MATCHING-PLAYBOOK.md).

### Protocolo A

1. Con `match.py --diff`, registrar primera dirección, rama original y generada, 4–8 instrucciones alrededor **y el slot**.
2. Compilar la fuente sin cambiarla con `-da -S`; comparar `sched`, `greg`, `dbr` y, cuando exista, `bp/REG_BR_PROB`; no asumir numeración idéntica de pases.
3. Auditar los prototipos de llamadas adyacentes, `throw()`, definición previa en TU y retorno real.
4. Probar **una variable por variante**: callee nothrow → inversiones → retorno → `expect` → forma de loop.
5. Requerir matching de objeto, `.rodata`, relocaciones y no regresiones, no sólo el bit likely.

## 3. Problema B — `%hi` global hoisted/reusado frente a repetido

### B1. Puntero persistente frente a acceso directo — **GT4, `-O2`; candidato muy concreto**

```cpp
struct Header { int a, b; };
extern Header g_state;

void direct() {
    use(g_state.a);
    other();
    use(g_state.b);
}

void cached() {
    Header *p = &g_state;
    use(p->a);
    other();
    use(p->b);
}
```

En GT4, `&D_X` una vez y uso posterior produce un par `lui/addiu` retenido en `$sN`; varios accesos directos tienden a rematerializarlo. Pero **GCC puede optimizar y convertir ambas formas en la misma RTL**, especialmente si CSE detecta identidad. [G1, «Globals and data (-G0)»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md), [G2, «Constant rematerialised»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md).

### B2. Reutilización sólo de `%hi`, no del `%lo` — **observación GT4**

Hay originales donde `lui $sN,%hi(D)` se mantiene y el `addiu %lo` aparece más tarde o en distintos brazos. GT4 vincula variantes a puntero local, `if/else` y CFG. Comparar por separado los símbolos de relocación **HI16/LO16**: el mismo `lui` inmediato no prueba que sea la misma dirección. [G1, «Globals and data»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md).

### B3. `&global` pasado a helper inlined — **MATCH documentado GT4**

```cpp
extern int g_value;
extern int read(int);
static inline void put(int *dst, int n) { *dst = read(n); }

void example(int n) { put(&g_value, n); }
```

El helper con `int *` puede llevar a que el compilador calcule la dirección antes del `jal` y reutilice el registro para el `sw` posterior, distinto de `g_value = read(n)`. GT4 señala `func_00563CC8`. [G1, «Globals and data (-G0)»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md).

### B4. CSE/GCSE, literal fijo y dirección opaca — **explicación RTL G2**

El mapa distingue el caso en que una base constante pasa a las cargas/stores como literal mediante `cse`/`gcse`, y por ello se generan varios `lui` en vez de preservar la base en `$sN`. **No cambiar globalmente `-fno-gcse` para conseguir una función**: GT4 documenta que ese control ayudó algunas, pero no resolvió otras. Si la dirección procede de una llamada, parámetro, estructura o global mutable, CSE tiene menos posibilidades de tratarla como entero conocido. [G2, «Constant rematerialised per use vs held»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md).

### B5. Callees y escrituras que invalidan caché — **principio ABI y aliasing, con aplicación condicionada**

```cpp
extern Config cfg;
void f() {
    int before = cfg.value;
    mutate();
    int after = cfg.value; // no suponer que es igual a before
    consume(before, after);
}
```

Un puntero persistente a la **dirección** de `cfg` no implica que su *contenido* sea inmutable. `volatile` no es un remedio universal: cambia semántica y suele añadir cargas. `-fno-strict-aliasing` de RoR reduce libertades de reordenamiento por tipos respecto a muchos resultados GT4. No confundir retener la dirección con retener el valor de un campo.

### Protocolo B

Registrar si original usa `lui` sólo o `lui+addiu`, cuántas referencias quedan antes/después de cada llamada, registros `$sN` salvados, relocs y aliasing. Medir base con `-da -S`; probar **puntero nombrado → acceso directo → helper inline / referencia**. Cambiar solamente forma de fuente, no flags globales.

## 4. Problema C — asignación de GPR y FPR

### C1. Orden real de asignación: local, global, reload — **documentación técnica G2**

- `local-alloc` asigna cantidades/pseudorregistros principalmente dentro del bloque; cuenta referencias, extensión de vida, preferencias por copias y orden de primera definición; `sched1` altera ese orden.
- `global` clasifica los valores vivos entre bloques; cuando cruzan una llamada, los registros volátiles dejan de ser candidatos y los `$s0`–`$s7` cobran importancia.
- `reload` resuelve conflictos, spills y rematerializaciones. El orden de declaración de variables no es una correspondencia fija con registros.
- Para floats, el orden de instrucciones `lwc1` decidido por el scheduler puede alterar qué pseudo toma `$f0`, `$f1`, `$f20`...; los FPR callee-saved en llamadas indican valores vivos entre llamadas.

[G2, «Instruments», «Local/global register allocation», «Float register order»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md).

### C2. Vida del puntero/cache de campo — **GT4**

```cpp
// A: el valor permanece vivo al cruzar call()
T *p = object->sub;
call();
use(p);

// B: se lee después de call()
call();
use(object->sub);
```

**No asumir equivalencia**: si la llamada puede mutar `object->sub`, A y B tienen resultados diferentes. Usar este cambio sólo cuando el comportamiento sea realmente el mismo o la fuente/datos demuestren el contrato. [G1, «Register allocation and temporaries»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md).

### C3. Un local adicional frente a asignación directa — **GT4**

```cpp
// A: una variable para el nodo siguiente
Node *next = n->next;
n = next;

// B: sin pseudo adicional de larga vida
n = n->next;
```

La versión A puede crear una cantidad adicional y desplazar otras asignaciones; CSE a veces las fusiona. [G1, líneas de «Register allocation»](https://raw.githubusercontent.com/gustavocanepa/gt4-decomp/master/knowledge/ee-gcc-2.96.md).

### C4. Helper inline para cambiar prioridades sin `register asm` — **GT4, `func_0055C398`: 8 diffs → MATCH**

```cpp
// A
set(mask, 2, target);

// B: la constante participa como parámetro del inline
static inline void set2(int n, int mask, Target *target) {
    set(mask, n, target);
}
set2(2, mask, target);
```

**Ejemplo pedagógico**, no transcripción literal del código GT4: la fuente afirma que pasar una constante como parámetro de helper inline cambió pseudo y prioridad; una función hermana no mejoró, lo que demuestra que no es universal. [G1, «Register allocation»](https://raw.githubusercontent.com/gustavocanepa/gt4-decomp/master/knowledge/ee-gcc-2.96.md).

### C5. Invertir índice de array frente a cursor — **GT4**

```cpp
// A
for (int i=0; i<n; ++i) sum += p[i];
// B (sólo equivalente si los límites/alias son seguros)
for (int i=0; i<n; ++i) sum += *p++;
```

La forma puede intercambiar qué valor queda en `$sN` como índice/cursor y cambiar el `addu`. Fuente: [G1, apartado bucles/registro](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md).

### C6. FPR: carga temporal y orden de muerte de argumentos — **GT4, `func_00423EE0`: MATCH y barrido de `func_0048D000`: MATCH**

```cpp
// A
float d = a->x*b->x + a->y*b->y;

// B: materializar lectura Y y cambiar su última utilización
float ay = a->y;
float d = a->x*b->x + ay*b->y;
```

GT4 muestra que `sched1` modifica los `REG_DEAD`, orden de cargas y prioridad de los FPR; para una función, un barrido de 119 variantes de temporales también terminó en matching. Son ejemplos `-O2`; bajo `-Os` hay que observar las cargas reales. [G2, «Float register order»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md).

### C7. Declaración, uso inicial y orden de argumentos — **Xenosaga, `-O2`**

Xenosaga documenta `short len = 0; char *text; while (text[len++] != 0) {}` con `len` en `$s0` y `text` en `$s1` en `cmdPrint`. Cambiar `for`/`while` y ubicación del init cambia además el *peeling*. La firma de una llamada, en especial mezcla de flotantes e enteros, controla el orden de preparación de argumentos y puede cambiar una sola instrucción programada. [X1, líneas 80–96](https://raw.githubusercontent.com/LinuxJessi/decomp-compat-kit/main/docs/MATCHING-PLAYBOOK.md).

### C8. Diagnóstico reproducible — **GT4 y herramienta propia de RoR**

GT4 usa `tools/rtl_dumps.py` y `tools/alloc_table.py`, que leen RTL, asignación, último uso y qué registro original difiere. El proyecto RoR ya cuenta con `tools/regalloc.py`, `tools/regalloc_triage.py` y `tools/match.py`; reutilizar **conceptos y pruebas**, sin reemplazar ni copiar su código automáticamente. Los nombres de pases más estables son `.lreg`, `.greg`, `.sched`, `.dbr`; sus prefijos numéricos difieren según compilador. [G2, «Instruments»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md).

## 5. Problema D — 1–2 instrucciones extra o faltantes

| Síntoma | Hipótesis prioritaria | Cambio mínimo que probar | Fuente y validez |
|---|---|---|---|
| `andi reg, 0xff` extra / ausente | parámetro de tipo `u8` vs `int`, conversión explícita | `void f(unsigned char b)` ↔ `void f(int b)` **si ABI/semántica permiten** | [G1, tipos](https://raw.githubusercontent.com/gustavocanepa/gt4-decomp/master/knowledge/ee-gcc-2.96.md), GT4 `-O2` |
| `sll 16; sra 16` | `short`/signed extension | `short` ↔ `int` con prototipo auditado | [X1, «Parameter width receipts»](https://raw.githubusercontent.com/LinuxJessi/decomp-compat-kit/main/docs/MATCHING-PLAYBOOK.md), Xenosaga `-O2` |
| `lb` vs `lbu`, `lh` vs `lhu` | signedness de miembro | revisar `signed char`/`unsigned char`, `short`/`unsigned short` | [X1, «Types, widths»](https://raw.githubusercontent.com/LinuxJessi/decomp-compat-kit/main/docs/MATCHING-PLAYBOOK.md) |
| move desde `$v0` adicional | callee declarado con retorno equivocado; temporal de retorno | `extern void f()` ↔ `extern int f()`, **sólo según definición real** | [G2, `$v0/$v1`](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) |
| `addu` operandos invertidos | acceso a array como byte arithmetic vs miembro tipado | `p->items[i]` ↔ puntero explícito con tipo correcto | [G1, «Register allocation»](https://raw.githubusercontent.com/gustavocanepa/gt4-decomp/master/knowledge/ee-gcc-2.96.md) |
| `lui/ori` vs `lui/addiu` | literal entero vs dirección simbólica relocada | `0xNNNNNNNN` ↔ `&D_symbol`, con símbolo/relocs correctos | [G1, «globals»](https://raw.githubusercontent.com/gustavocanepa/gt4-decomp/master/knowledge/ee-gcc-2.96.md) |
| `jal` + epílogo vs `j` | llamada normal vs tail/sibling call | `f(); return;` ↔ `return f();` según el retorno válido de f | [G1, «Tail calls»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| `sw` vs `swc1`/`mtc1` con 0 | asignaciones flotantes encadenadas vs separadas | `p->x=p->y=0.0f` ↔ dos stores | [X1, «Chained float assignment»](https://raw.githubusercontent.com/LinuxJessi/decomp-compat-kit/main/docs/MATCHING-PLAYBOOK.md) |
| carga repetida/evitada | alias, mutación por llamada, `-fno-strict-aliasing` | comprobar tipos verdaderos, duración de temporal, acceso tras llamada | [G1, scheduling](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| registro FPR desfasado tras llamada | retorno float y si se copia al temporal | comparar `float x=f();` vs uso inmediato, retorno real | [G1, «Floats»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| un `nop` que persiste | limitación/hazard del R5900, no necesariamente fuente asm | inspeccionar programa/slot/padding, **no insertar nop a ciegas** | [G1, «Basics»](https://raw.githubusercontent.com/gustavocanepa/gt4-decomp/master/knowledge/ee-gcc-2.96.md) |
| store order distinto | `sched1` y muertes de registros | reordenar stores *independientes* sin alterar alias | [X1, «Stores»](https://raw.githubusercontent.com/LinuxJessi/decomp-compat-kit/main/docs/MATCHING-PLAYBOOK.md) |
| expresión float es ±1 ULP | rounding de decimales del frontend antiguo | comprobar hex float literal con valor exacto | [G1, «Floats»](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md), requiere comprobar aceptación por `cc1` real |

**Semántica y matching:** cambios en firmas, aliasing, orden de llamadas, expresiones con overflow, lecturas después de una mutación y casts no son intercambiables por defecto. El juez de bytes confirma reproducción del objeto, **no** certifica que una función nueva sea semánticamente fiel en PC/PS Vita.

## 6. Matriz ejecutable para Orca (propuesta, sin tocar el repositorio)

**Entradas:** función, `src`/TU, original disassembly, flags efectivos, prototipos, relocs, primer diff.  
**Salida:** una ficha JSON/Markdown por intento: `symptom`, `root_cause`, `hypothesis`, `source_variant_hash`, `compiler_profile`, `diff_before`, `diff_after`, `diff_text`, `diff_rodata`, `diff_reloc`, `tu_regressions`, `confidence`, `semantic_review`.

| Clasificación | Qué medir primero | Hasta 3 cambios candidatos (no simultáneos) | Criterio de descarte |
|---|---|---|---|
| BRANCH_LIKELY | `.dbr`, slot, liveness, callees | `throw()` fundamentado; invertir brazos; retorno en bloque | no mejora o falla semántica |
| HI_HOIST | CSE/GCSE, relocs HI16/LO16 y llamadas | pointer local; acceso directo; helper inline | más registros `$s`/relocs falsos |
| GPR_SWAP | `.lreg/.greg`, refs/longitud, llamadas cruzadas | primera utilización; deshacer cache; inline helper | más diferencias o cambio ABI |
| FPR_SWAP | `.sched`, `REG_DEAD`, dependencias | temporal float; cambiar agrupación; evitar temp | `-Os` reordena igual |
| EXTRA_OP | tipo/width/operando/sign extend, return type | signedness real; estructura real; retorno correcto | sólo es «match» con cast artificial |

**Reglas de seguridad:** cada ensayo en archivo variante independiente; **no ejecutar `try_variants.py` sobre `src/` compartido mientras trabajan otros agentes** (la auditoría detectó riesgos de restauración destructiva); ningún `match` se publica si no pasa objeto + relocs + TU + SHA-1 final bajo el coordinador. No introducir `asm`, `volatile`, `register asm`, trampas de puntuación ni falsas firmas como solución final.

## 7. Tabla final pedida: problema → técnica → evidencia → URL

| Problema | Técnica | Evidencia | URL |
|---|---|---|---|
| likely/plain | callee `throw()` verificado | GT4 `-O2`, MATCH en caso concreto | [G1](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| likely/plain | invertir if/else | GT4 `-O2`, probes/casos | [G1](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| likely/plain | dos guardas vs `||` | GT4 `-O2`, resultado mixto | [G2](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) |
| likely/plain | cambiar ubicación de retorno `0` | GT4 `-O2`, MATCH de `$v0`/slot | [G2](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) |
| `%hi` reusado | puntero `&global` vivo por llamadas | GT4 `-O2`, regla observada | [G1](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| `%hi` adelantado | helper inline con puntero destino | GT4 `-O2`, función nominada | [G1](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| `%hi` rematerializado | investigar CSE/GCSE y validez de constante | GT4 `-O2`, prueba de pase | [G2](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) |
| `$s` rotados | modificar vida/refs del pseudo | GT4 `-O2`, doc allocator | [G2](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) |
| `$v0/$v1` | tipo real de retorno / lugar del guard | GT4 `-O2`, MATCH | [G2](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) |
| `$fN` | `REG_DEAD`, materializar un local float | GT4 `-O2`, MATCH | [G2](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/gcc296-codegen-map.md) |
| registros + loop | contador `short`, orden de decl y forma loop | Xenosaga `-O2`, `cmdPrint` | [X1](https://github.com/LinuxJessi/decomp-compat-kit/blob/main/docs/MATCHING-PLAYBOOK.md) |
| extra `andi` | ancho real `u8` vs `int` | GT4 `-O2`, probes | [G1](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |
| extra `sll/sra` | `short` vs `int` | Xenosaga `-O2`, `calcTakeEpGet` | [X1](https://github.com/LinuxJessi/decomp-compat-kit/blob/main/docs/MATCHING-PLAYBOOK.md) |
| load/store reordenado | tipos/alias y local | GT4 y Xenosaga `-O2`, varios casos | [G1](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md), [X1](https://github.com/LinuxJessi/decomp-compat-kit/blob/main/docs/MATCHING-PLAYBOOK.md) |
| `jal`/`j` | retorno tail correcto | GT4 `-O2`, probes | [G1](https://github.com/gustavocanepa/gt4-decomp/blob/master/knowledge/ee-gcc-2.96.md) |

## 8. Límites / cuestiones no confirmadas

- No se encontraron pruebas públicas de las cuatro familias de técnicas aplicadas con **exactamente** `-Os -G0 -fno-exceptions -fno-strict-aliasing` de RoR.
- No se ha validado la compatibilidad binaria de las flags/ABI de cada otro proyecto con todos los TUs de RoR. El mismo `cc1` no garantiza la misma emisión si cambian fuente, opciones, headers o ensamblador.
- La literatura pública de God Hand, SoTC, SMT3, Ratchet, Kingdom Hearts, Sly, Jak, Okami y Persona no equivale automáticamente a casos demostrados con *este* compilador. No se atribuyen resultados a proyectos sin una receta y compilación publicadas.
- Los ejemplos C++ aquí son **microvariantes ilustrativas**, no archivos completos que puedan compilarse por sí solos: sustituir tipos/prototipos reales antes de intentar compararlos.

**Criterio final:** estrategia de experimento guiado por síntomas, no una receta de «optimización milagrosa». Se recomienda entregar este archivo a Claude/Orca para comparar con `docs/DECOMPILING.md` y adaptar solamente las palancas no incorporadas todavía.
