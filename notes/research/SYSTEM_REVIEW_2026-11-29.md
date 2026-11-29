# Revisión del sistema de coordinación (2026-11-29)

Solo lectura: no se tocó nada más que este archivo. Datos: `git log` de 10
días (680 commits, 518 de funciones, 274 con línea `Technique:`/`Blocker:`),
`build/workers/stats.tsv` (264 tandas), logs de los ciclos, `tools/*` y
`docs/*`. Progreso hoy: **47.15 %** (541,128 de 1,147,560 B; `progress.py`).
Todo lo que sigue es propuesta; nada está implementado.

## A. Resumen (10 líneas)

1. El avance real viene de Hydrogen (778 de 843 funciones enviadas se
   integraron) y de los trabajos de cabeceras; el cuello de botella no es la
   herramienta de integración sino **la cuota** (Hydrogen trabaja ~2 h y espera ~3 h 20 min).
2. Las estadísticas que usamos para elegir modelo están **sesgadas**: el
   tiempo de una tanda incluye la espera de cuota (193 min en sndman, 4,241 en GotMain) y
   las funciones integradas se cuentan mal cuando otro integra a la vez (Carbon: 9 "integradas" de 2 enviadas).
3. Los atascos de integración vienen de un árbol principal "sucio": 5 esperas
   en `gemini-loop.log`; basta con vigilar solo `src/ include/ config/ symbols/`, no `notes/` ni `docs/`.
4. El ajuste manual de `.align` en `.rodata` (10 filas, 5 en los últimos 10 días)
   se puede **automatizar en `configure.py`** y ahorra una tarea del coordinador por cada archivo.
5. La atribución de modelo en `techniques.py` se arregla con una nota de git
   escrita al integrar (`git notes`), no adivinando por ramas.
6. Hydrogen y Carbon casi seguro **comparten cuota** (misma cuenta atrás a los 9 s: 3h23m23s y 3h23m32s);
   usar uno solo y rellenar los huecos con Codex/OpenCode (que hoy están parados).
7. Los bloqueos que más se repiten son de planificación de instrucciones, `bnel/beql`,
   y "tamaño distinto" (117 de 254 casi): para lo último falta una herramienta de diferencia por bloques.
8. Hay trabajo hecho a mano que se repite: 14 briefs `codex-brief-closeNN.txt` casi idénticos y un
   triage que se queda viejo (5 días, 60 archivos); hay que generarlos.
9. Documentación desfasada: README dice 45.10 %, NEXT_SESSION sigue en la pausa del 24 nov,
   DECOMPILING §6 contradice a `merge_worker.sh`, TECH_DEBT presenta los alias `X_` como convención
   (CLAUDE.md los prohíbe), 26 briefs viejos dicen "keep the asm("label") aliases".
10. Código muerto o dudoso: Sektor (`perm_official.py`, 968 líneas), Qwen (443), `move_funcs.py`,
    secciones de `bars.py` para cosas retiradas, `twin_sweep` (3 aciertos en 1,359 gemelos).

## B. Mejoras, por orden de ganancia/esfuerzo

Esfuerzo: S = menos de 1 h, M = unas horas, L = un día o más.

### B1. Herramientas / automatización

**1. El integrador espera por cambios que no le importan (S, bajo riesgo)**
- Problema: `tools/merge_worker.sh:44-50` espera hasta 1 h si *cualquier* archivo
  seguido está modificado. En `build/workers/gemini-loop.log` aparece 5 veces
  ("has uncommitted changes: waiting", líneas 579, 886, 1537, 1726, 2545).
  Editar `notes/` o `docs/` no cambia el build; sí `src/ include/ config/ symbols/ tools/configure.py`.
- Cambio: `dirty()` mira solo esas rutas (`git status --porcelain -- src include config symbols`).
  Y un aviso visible en `bars.py` ("integración esperando: árbol sucio") para que no pase inadvertido.
- Ganancia: menos paradas del ciclo (cada una frena a todos los workers). Riesgo: que un cambio
  en `tools/` sin commit rompa algo; mitigable incluyendo `tools/*.py` que usa el build.
- Versión M (más robusta): el integrador trabaja en su propio checkout
  (`../ror-merge`, rama `pr-merge`) y el coordinador en una rama `coord`; el coordinador pasa sus commits
  por el mismo script (ver 3). Coste: otro `build/` y `asm/`; MAIN se deduce de `git-common-dir`,
  hay que revisar esa lógica en los 6 scripts.

**2. Estadísticas de tandas incorrectas (S)**
- Problema: `tools/orca/next_batch.sh:173` calcula `mins = ahora - SENT` en la *ronda siguiente*,
  después de `sleep $secs` de la cuota (línea 356): por eso sndman marca 193 min y GotMain 4,241.
  `ncommit` (línea 169) cuenta `git log H0..HEAD` con `H0` tomado antes del candado (línea 151):
  si otro integra mientras espera, se le suman sus commits (Carbon 11-29: sent 2, merged 9).
  Resultado: B/h y merges/h por modelo (`bars.py`, memoria "juzgar por merges") están mal; 23 tandas "sin
  integración" suman 7,403 min, casi todo espera.
- Cambio: guardar `ENDED=$(date +%s)` justo tras `watch_agent.sh` y usar `ENDED-SENT`; contar los commits
  con la línea "wt/X: N commits on" de `merge_worker.sh` (o `git cherry` dentro del candado). Añadir una
  columna `exact` (integradas sin `(NON_MATCHING)`): hoy "merged" mezcla ambas.
- Ganancia: decisiones de modelo con datos reales. Riesgo: ninguno; las filas viejas quedan como están.

**3. Pasar por las mismas comprobaciones al integrar a mano (S)**
- Problema: una integración manual se saltó `rules_check` y bloqueó las siguientes (punto 5 de la sesión).
  Además `config/rules_check.tsv` suma 1,012/3,044 y la realidad es 1,012/2,994: 50 alias de holgura que cualquier
  archivo puede "gastar" sin que se note.
- Cambio: `tools/merge_worker.sh --self <rev>` (o `tools/verify_head.sh`) que ejecuta `match.py`, `host_check`,
  `rules_check` y el cierre de cabeceras sobre `HEAD~n..HEAD`; un hook `post-commit` en `pr-merge` que lo avise.
  Tras cada integración, `rules_check --update` automático **solo hacia abajo** (ya aceptado por el script, líneas 138-147).
- Ganancia: se acaban los bloqueos por olvidos y la deuda se aprieta sola. Riesgo: bajo.

**4. `.rodata` desalineado: automatizar (M, riesgo medio)**
- Problema: 10 filas en `config/rodata_align_manual.tsv`, 5 en 10 días (EmyOut `31949b9`, magscenefocus `e470002`,
  maglifebwn `16eb5d3`, magscene, msgman `d921b15` pendiente). Cada una exige: bloqueo del worker, commit del coordinador,
  `configure`, build completo. Además `techniques.py` solo la ve si hay línea `Blocker:`; en `src/msg/msgman.cpp:1367`
  hay un comentario `// NON_MATCHING: fn MATCHes; needs D_002F7398 .align 3` que solo se detectó porque el commit
  también tenía el `Blocker`.
- Cambio: en `configure.py`, al emitir cada pieza `INCLUDE_RODATA` que sigue a `.rodata` compilado, añadir
  `.align N` con N = mayor potencia de 2 (máx. 16) que divide su dirección original. Por construcción no cambia
  el build solo-asm (SHA-1) y deja ya alineado lo que hoy se arregla a mano. Comprobar con build completo + `match.py`
  de los 127 archivos. Mientras tanto (S): `techniques.py` debe leer también los comentarios `// NON_MATCHING:` con
  `.align`/`fn matches` de `src/`, y `rodata_align_fix.py --all --apply` correr en el worktree `twin` tras cada integración.
- Ganancia: 1 tarea manual por cada archivo con `.rodata` mixto, y el "20 archivos con `.rodata` 8 desplazado" de la memoria.

**5. Cuota y reanudación a mano (M)**
- Problema: `bars.py` lee `RESUME` de `<name>.env` (`bars.py:300`), que escribe el coordinador a mano
  (`codex.env`: `RESUME='~19:00 (ventana de 5 h)'`; Codex está `idle` desde hace horas y sin ciclo). `fable.env` tiene
  `FILE='G9: unk/TskEnemyMove'` escrito a mano y `codex-tasks.tsv`/`fable-tasks.tsv` también. Neon/Codex con tareas G
  no tienen ciclo y no reanudan tras el reset.
- Cambio: (a) `next_batch.sh` ya conoce `secs` al detectar cuota (líneas 326-355): escribir `RESUME` en el .env y una
  línea en `build/workers/quota.tsv` (hora, worker, modelo, segundos hasta reset, minutos trabajados desde el último
  reset), y borrar `RESUME` al enviar. (b) `tools/orca/task.sh start|done <id> "nota"` que actualice `*-tasks.tsv` y
  `FILE/STATUS` del .env. (c) `tools/orca/tick.sh` (cada 10 min, o con el cron del informe de media hora): para
  cada worker en `quota`/`paused` con `RESUME` pasado y sin ciclo vivo (`pgrep` vía `sh`), lanzar su ciclo
  (`LOOPARGS` ya está guardado) o el siguiente `todo` de su `tasks.tsv`.
- Ganancia: ~3 h de Codex/OpenCode que hoy se pierden, y barras siempre al día. Riesgo: lanzar un ciclo por error;
  con un `--dry-run` y la regla de "un solo ciclo por worker" (lock por nombre) es bajo.

**6. La puntuación de Smoke no es "ediciones" (S/M)**
- Problema: `cpp_perm_score.py` puntúa solo las palabras de `.text` de una función; las relocalizaciones se comparan
  por (tipo, símbolo) sin el addend; no ve `.rodata`/alineación; y `full_score` devuelve el menor entre el coste de
  difflib y "palabras distintas", así que 1 no es 1 edición en `match.py`. Hoy (`cpp-perm.log` 09:34) GrgMain
  `GrgOutDisappear__vfunc_03`: base 11, best 1, y no cerró (la cola solo aplica score 0).
- Cambio: tras cada ejecución, tomar la mejor salida con score <= 3 y medirla con `work.py` (ediciones reales);
  si baja respecto del intento actual, guardarla con `--keep` y anotarlo en el log
  ("score 1 -> N ediciones"). Incluir el addend en la clave de relocalización. R28 ya dice que no pasa de 2.5 min:
  usar `--minutes 3` (el cuadro de hoy usó 4).
- Ganancia: convierte los "casi" de Smoke en datos aprovechables por Codex/Hydrogen; hoy se tiran.

**7. `twin_sweep` rinde casi nada (S)**
- Problema: tras *cada* integración (`merge_worker.sh:204-206`) arranca; `twin-sweep.log` registra 166 barridos,
  3 aciertos de 1,359 gemelos, 882 líneas "does not compile". Además pide el candado de integración y el build
  completo cada vez que logra algo.
- Cambio: como máximo una vez por hora, y solo si la integración trajo una función nueva con gemelos
  (`twins.py` ya los cuenta); arreglar la causa de "does not compile" (cabeceras de clase faltantes) o bajar a
  una pasada diaria. Ganancia: menos CPU y menos disputa del candado. Riesgo: ninguno.

**8. El triage se queda viejo y los briefs se arman a mano (M)**
- Problema: `build/regalloc_triage.tsv` es del 24 nov 08:19 (254 filas); `progress.py` cuenta hoy 265 intentos; compila los
  60 archivos cada vez (sin caché). Los briefs `codex-brief-close9..22.txt`, `-regs*`, `-other*`, `-order*`, `-bnel*` (21
  archivos más 5 de OpenCode) se escriben a mano en `build/workers/` (sin versionar).
- Cambio: `regalloc_triage.py --incremental` (hash del bloque `NON_MATCHING` + archivo; solo recompila lo cambiado) que
  corra tras cada integración; `tools/orca/make_brief.py --worker codex --kind regs|order|bnel --n 3` que escriba el brief
  desde la plantilla y la lista del triage, y guarde las plantillas en `docs/briefs/` (versionadas). Incluir "bnel" (ver C).
- Ganancia: una tanda de Codex deja de costar 10 min de coordinador y trabaja siempre sobre la lista actual.

**9. Comprobaciones previas a editar scripts / generador (M)**
- Problema: los tres fallos de build de hoy y del 24 nov (`BUILD_FAILED`: 07:23 del 24, 10:44 del 29 dos veces) aparecieron
  *después* de integrar: cabecera indirecta, `D_00301AF8` sin definir en el configure nuevo. Los ciclos usan copias de
  los scripts (`run/`), así que un error en el script sale horas después.
- Cambio: `tools/selftest.sh` (`sh -n` de todos los `.sh`, `py_compile` de los `.py`, `configure.py` en un directorio vacío
  + `ninja` solo de dos objetos, `merge_worker.sh --check` sobre una rama trivial) y una vez al día un
  `nightly_check.sh` en el worktree `twin`: configure *desde cero* + build completo, para detectar la deriva del generador.
- Ganancia: encuentra de noche lo que hoy rompe a media tarde. Riesgo: bajo (usa el worktree `twin`).

**10. Integración por archivo (M, ya anotado en NEXT_SESSION)**
- `merge_worker.sh` rechaza *todo* si un archivo falla. En los logs actuales hay 0 "not merged" y 1 "refusing", así que
  hoy no duele; dejarlo para cuando haya varios workers en el mismo ciclo.

### B2. Aprendizaje de los workers (técnicas, briefs)

**11. La segunda promoción de técnicas lleva 5 días de retraso (S)**
- Problema: la última promoción a `docs/EE_GCC_TECHNIQUES.md` fue el 24 nov. Desde entonces hay unas 200 líneas
  `Technique:` nuevas. Contándolas por palabras clave (208 líneas de 10 días): "order" 27, ayudante `inline` 25
  (`getgamsnd`, `getsctmap`, `abs_f(wrap_angle(...))`, `gettaskbase`), `switch` 21 (un solo switch, caso con fallthrough,
  switch sin signo), `first draft` 17, `early return` 16, bucles naturales / contador descendente / `i--` 13,
  `PS2_REG` 11; `nothrow` solo 2.
- Además `techniques.py` mezcla familias: "nothrow / calls" da 39 por las palabras `call|extern|inline|declar`,
  pero casi todo es "ayudante inline". "branches / loops" (55) junta switch + bucles + early return + cualquier
  "if/for/return" del texto.
- Cambio: separar familias (ayudante inline, forma del switch, early return/etiqueta final, forma del bucle, ancla
  de dirección global `%hi`, ancho/tipo, orden de declaración); añadir `techniques.py --digest` que imprima las frases
  más repetidas con un commit de ejemplo; promover los 5 primeros a `EE_GCC_TECHNIQUES.md` y a la "hoja corta" (13).

**12. Vocabulario fijo para `Blocker:` y datos automáticos (S)**
- Problema: 13 de 69 Blockers caen en "other" y varios no describen la diferencia sino la zona
  ("command dispatch...", "snapshot member-address preparation", 11 de Carbon en gamsnd). Los workers también calculan a
  mano las "ediciones".
- Cambio: `Blocker: <kind>: <detalle>` con kind en `sched | regs | bnel | hi16 | align | size | other` y que
  `work.py --keep`/`--done` imprima la línea completa lista para pegar (`-m "Blocker: regs: ..." -m "Edits: 4/51"`).
  `techniques.py` lee el kind exacto; el kind `align` dispara el arreglo automático (4).
- Ganancia: el escaneo "Only data alignment left" no depende de palabras sueltas; el triage sabe qué casi son de qué tipo sin recompilar.

**13. Hoja corta para los workers (S)**
- Problema: cada sesión nueva (cada 4 tandas o al 60 % de contexto) relee `DECOMPILING.md` (764 líneas) y
  `EE_GCC_TECHNIQUES.md` (244). En el log de Hydrogen se ve `rg "^##? " docs/DECOMPILING.md` fallar y "31 more actions (21 reads...)"
  antes de la primera edición. Eso gasta cuota que hoy es el recurso escaso.
- Cambio: `docs/WORKER_CHEATSHEET.md` de menos de 120 líneas (comandos, 20 técnicas más rentables, reglas de legibilidad, cómo
  salir de un atasco) y que el brief apunte solo a ella. Medirlo con la columna nueva de 2: funciones exactas por 100 min de cuota.

**14. Los ayudantes que cierran funciones deben vivir en la cabecera (M)**
- Problema: el mismo ayudante se vuelve a descubrir cada vez (`getgamsnd` ×3, `getsctmap` ×4, "for natural con arreglo 0x1c" ×3).
- Cambio: regla de brief "si un ayudante inline cierra una función, añádelo a la cabecera de la clase" y que `merge_worker`
  admita ese cambio (ya acepta `src/*.h`); `header_brief.py` lo lista para el siguiente worker.

**15. Briefs viejos con una regla contraria a CLAUDE.md (S)**
- 26 de los briefs guardados en `build/workers/` dicen "keep the asm("label") aliases" (por ejemplo
  `opencode-brief-order5.txt`, que `NEXT_SESSION` quiere reenviar). Reescribirlos o borrarlos; mover las plantillas vivas a `docs/briefs/`.

### B3. Uso de modelos y cuotas

**16. Hydrogen y Carbon comparten cuota (decisión, S)**
- Evidencia: el 29 nov a las 12:12 los dos fallaron con "Resets in 3h23m23s" (`gemini-loop.log:2618`) y "3h23m32s"
  (`carbon-loop.log:71`); nueve segundos de diferencia equivale a un solo reloj. Ventana sola de Hydrogen: 15:15 -> 17:22 (2 h 07 min)
  frente a 10:25 -> 12:12 (1 h 47 min, con 36 min de Carbon): la cuota gastada es la misma.
- Propuesta: un solo modelo de Antigravity por ventana (Hydrogen mientras rinda mejor por función exacta; Carbon solo para
  funciones grandes, no en paralelo), y en los ~3 h 20 min de espera ejecutar Codex/OpenCode con el `tick.sh` de 5.
  Datos de Carbon: 1 tanda (836 B en 36 min), insuficiente para concluir que supera a Hydrogen.

**17. Marcador por modelo con el dato corregido y dejar de probar lo que no rinde (S)**
- Con los datos actuales (tras restar el sesgo de 2 habría que recalcular): Hydrogen 606 exactas de 778 integradas
  (172 `NON_MATCHING`), 138,988 B; GPT-6.1-Sol (default+high) 51 exactas de 183 integradas, 27,204 B, pero 1,886-2,265 B/h
  sobre funciones grandes; DeepSeek Free 29 exactas de 48 enviadas y 10 merges/h (gratis, útil de relleno).
  Kimi K3.1 (0 de 16, 25 min), GLM-5.3 (1 de 11, 337 min), Gemini 3.8 Flash (2 de 14, 481 min), MiniMax (0 de 4),
  Qwen3.8 Max (2 de 5, 325 min): unas 20 h de tandas sin resultado; no reintentarlos.
- Propuesta: tabla "exactas por hora de cuota" en `bars.py` (ya muestra algo parecido, pero con el tiempo mal medido) y
  reparto: Hydrogen para volumen de funciones pequeñas, Codex 6.2 para 1-3 casi difíciles por tanda (memoria: cuota 3 %
  por tanda), DeepSeek Free de relleno en los huecos.

**18. Tamaño de tanda y trabajo cortado por la cuota (S)**
- 5 veces hoy un `Resets in...` cortó una tanda; el ciclo guarda lo que puede (`saved after the quota cut`). Mejora barata:
  si `quota.tsv` (5) dice que quedan menos de 20 min de ventana, enviar tandas de 2-3 funciones en vez de 6; al
  empezar ventana, las más grandes. Ganancia pequeña pero sin coste.

### B4. Documentación

**19. Un script que rellene los números (S)**
- `README.md:21` dice 45.10 % / 517,524 B; real: 47.15 % / 541,128 B. `PROJECT_STATE.md` y `NEXT_SESSION.md` hablan de
  deuda 1,976/3,225 y 2,385; hoy 1,012/2,994 (se redujo a la mitad en 5 días). La memoria exige refrescar el README antes de
  cada push. `tools/docs_sync.py` que lea `progress.py` y sustituya la fila del README y una sección "Estado (fecha)" de
  PROJECT_STATE. Añadir ahora la sección del 29 nov y reescribir "Al abrir" de `NEXT_SESSION.md`.

**20. Reglas que se contradicen (S)** (detalle en D).

## C. Qué dicen los datos de Technique/Blocker

Alcance: 10 días, 518 commits de función, 274 con etiqueta (194 Technique, 66-80 Blocker según el filtro).
La atribución a modelo de `techniques.py` es poco fiable (ver 2/B4); lo de abajo es lo que sale hoy.

**Técnicas por modelo (MATCH, familias de `techniques.py`)**
- Hydrogen (173): ramas/bucles 40, nothrow/llamadas 36, orden de sentencias 34, locales 20.
- Carbon (26): ramas/bucles 13, orden 5, primer borrador 3. Neon (6) y GPT-6.1-Sol (3) con pocos datos, porque Codex apenas pone la línea.
- Por palabras clave reales (208 líneas): orden de almacenamientos/declaraciones, ayudante inline por familia
  (`getgamsnd`, `getsctmap`, `abs_f(wrap_angle())`), un solo `switch` con la salida compartida, retorno anticipado o
  etiqueta final común, bucle `for` natural con contador descendente / `i--`, `PS2_REG`. "nothrow" aparece solo 2 veces
  en Hydrogen (el cierre típico de Codex: 5 de las 28 coincidencias del 22 nov, R23).

**Bloqueos que se repiten y lo que una herramienta podría hacer**

| Bloqueo | Cuántos | Ejemplos | Herramienta posible |
|---|---|---|---|
| Solo falta `.align` del `.rodata` | 5 en 10 días (todos cerrados a mano) | EmyOut, magscenefocus, maglifebwn, magscene, msgman | Automático en `configure.py` (B4) y `techniques.py` sin palabras clave |
| Planificación/orden de pares de instrucciones (`sched1`) | 19 ("statement order") | `xori` vs `sltiu`, intercambio de `t4/t5`, `sh/sw` | Ya en cpp_permuter (`move_stmt`, peso 6) y `permute.py`; falta puntuar con ediciones reales (6) |
| Rama probable `bnel/beql` frente a `bne/beq` (y ranura de retardo) | al menos 8 (PigMain x2, 001D3B44 x2, maglifepcbtl, DwfOutAtkFar, GrgMain, 001D1BEC) | "bnel emitted instead of bne" | Barrido dedicado: poner `ASM_NOTHROW` en cada llamada de la función, local `bool`, invertir `if/else`, forma `goto`. Codex lo resolvió 4/4 y 2/8 el 22 nov con ese método usando un `bl_scan.py` que **no está en el repo** (solo existe `build/branch_likely_scan.tsv`). Versionarlo en `tools/` y añadir un paso `nothrow-all` a `permute.py` (ya tiene `nothrows()`) |
| `%hi(D_...)` subido o no a un registro ("hoisted to s1 across ror_assert", "not hoisted/split") | 3 (`75b1ac1`, `9fff560`, `2a3faab`) | magscene, msgman | Paso nuevo: sacar o meter `&D_xxx` en un local, y alternar la forma de `ror_assert` |
| Rotación de registros guardados (`s2/s3`, `s4/s6`, `t4/t5`) | 10 ("register hint") | mnusvld, 001A6830 | `regalloc.py --compare` ya existe; la regla del dueño mantiene los `PS2_REG` |
| **Tamaño distinto** | 117 de 254 casi del triage (46 %), más 83 "other" | 117 `size`, 83 `other`, 37 `order`, 11 `regs`, 1 `likely`, 2 `fn_match` | Es la clase mayor y la menos atendida. Diferencia por **bloques básicos** en `work.py` (qué bloque falta o sobra, no instrucción a instrucción) para que un worker vea el `if` que no está |
| "other" sin describir | 13 | gamsnd (11 de Carbon), 002043DC `main` | Vocabulario fijo (12); `__main` sin nombre en `symbol_addrs` (`592da3b`) es solo una línea de configuración |

## D. Cosas que parecen mal o muertas

**Contradicciones entre documentos**
- `docs/DECOMPILING.md` §6: "`config/`, ..., shared headers, `notes/` y `docs/` cambian solo en el checkout principal" y
  "refuses commits outside `src/*.cpp`"; `merge_worker.sh` (líneas 80-81) acepta `src/*.h`, `include/*.h`, `docs/*.md` y
  `config/rules_check.tsv`. El §6 tampoco menciona `--defer`, `BUILD_FAILED`, cuotas ni `stats.tsv`.
- `docs/WORKER_BRIEF.md` (Coordinator loop, punto 4): reiniciar sesión "al pasar un tercio" del contexto; `next_batch.sh`
  usa 60 % (líneas 249-250).
- `notes/TECH_DEBT.md`: los alias `X_..` como "convención de todo el proyecto (68 archivos)", y "unos 50" intentos
  `NON_MATCHING`; CLAUDE.md prohíbe los alias y `progress.py` cuenta 265 intentos y 2,994 alias.
- `notes/NEXT_SESSION.md`: "Al abrir" es la pausa del 24 nov (Hydrogen "se paró por cuota a las 13:00", Codex "5 % hasta el 29"),
  ya no vale; dice "2,385 desplazamientos" (hoy 1,012). `README.md:21`: 45.10 %.
- 26 briefs de `build/workers/` mandan conservar los alias `asm("label")`; el de OpenCode `-order5` está marcado para reenviar.
- Mensaje de commit "Typed members rule and tools/offset_check.py": `offset_check.py` no existe (ahora `rules_check.py`).
- CLAUDE.md dice que "Smoke = cpp_permuter (main)" y la memoria "Sektor retirado", pero `tools/perm_official.py` (968 líneas)
  y su sección en `bars.py` (`perm_official()`) siguen.

**Herramientas probablemente sin uso**
- `tools/move_funcs.py`: 0 referencias en docs, notas y otros scripts.
- `tools/perm_official.py` (Sektor, retirado), `perm_report.py`, `qwen_names.py`, `qwen_variants.py` (veredicto de la memoria:
  "no es una ayuda de decompilación"; 443 líneas), `try_variants.py`, `build/workers/mnudiary_perm.sh`: cada uno aparece en 1-2 archivos.
- `bars.py` (914 líneas) mantiene secciones para `qwen`, `qwen_names`, `flag_sweep`, `perm_official`, `mnudiary_perm`, `auto_m2c`: ruido
  en la pestaña de progreso.
- `tools/auto_m2c.py` (1,778 líneas): su última ejecución ("auto-run.log") dio "0 bytes newly matching" y casi todo es "nothing new".
- `tools/twin_fill.py`/`twin_sweep.sh`: 3 aciertos en 1,359 (7).
- `tools/auto_setup.sh` (octubre) y `tools/header_brief.py` (una sola referencia) comprobar si siguen sirviendo.
- `bl_scan.py`: **usado y no versionado** (vive fuera del repo; el resultado está en `build/branch_likely_scan.tsv`).

**Estado de ramas y árboles**
- Ramas `wt/gemini-asm-backup`, `wt/gemini-asm-backup2`, `wt/opencode-trial`, `review-base`, `review-tools`, worktrees `oc2` y `perm`,
  `build/workers/oc2.env.off`, `*-wip-*.patch`: limpiar o documentar su motivo.
- `build/workers/` mezcla estado (`*.env`, `stats.tsv`) con documentos que valdría la pena versionar (briefs, tareas G).
  Si se pierde la carpeta se pierde la historia de briefs y de decisiones de reparto.

**Fragilidades**
- `merge_worker.sh:106`: `match.py --server start` con `|| true`; si el servidor no arranca, `verify` falla con "MISMATCH" engañoso.
- `merge_worker.sh`: si la compilación diferida falla, los commits quedan en `pr-merge` (solo se escribe `BUILD_FAILED`); hasta que
  el coordinador lo resuelve, `pr-merge` no cumple "build/ok".
- Triage: `regalloc_triage.tsv` (5 días) y `build/regalloc_triage*.tsv` con 6 copias distintas (2026-11-19, 11-23, all, gamsnd...): ruido.
- Precisión de `stats.tsv` (ver 2): cualquier conclusión sobre "B/h" actual debe tomarse con cautela hasta corregirlo.
