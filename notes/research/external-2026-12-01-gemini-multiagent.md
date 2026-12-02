# **Arquitectura y optimización multi-agente en Orca para ruleofrose-decomp**

Para acelerar la mitad restante de ruleofrose-decomp sin dilapidar tus suscripciones, debes dejar de tratar a Claude Code, Antigravity, Codex CLI y OpenCode Go como agentes intercambiables y convertir tu entorno de **Orca ADE** en una línea de ensamblaje por especialidad, precedida por un filtro determinista de cero tokens1. Al 1 de diciembre de 2026, tu repositorio ya alcanzó el **49.76%** del código del juego (571,044 de 1,147,560 bytes en 128 de 135 archivos), lo que implica que las funciones triviales ya fueron absorbidas en gran medida: el 50.24% pendiente concentra las rutinas C++ largas y reacias a ee-gcc 2.96 -Os, 651 métodos virtuales sin nombre (Class::vfunc_NN), 2,926 ítems de deuda de legibilidad, 13 archivos tocados que aún no pasan host_check.py, y el middleware mw/i3d en C (ee-gcc 3.2 -O2), donde apenas hay un 2.52% emparejado1. Ejecutar los cuatro workers en paralelo con la configuración por defecto de Orca —modo Yolo activado, profundidad de sub-workers anidados en 4, sin AGENTS.md unificado ni compresión de diffs— multiplica drásticamente el consumo efectivo de cuota: hasta 4x por paralelismo redundante, cerca de 7x si activas Agent Teams en Claude, y entre 10x y 17x en costo equivalente por función cuando se pierde la caché de prompts en un bucle de 25 intentos con salidas crudas4.

La distribución óptima con los modelos y reglas de cuota vigentes al **1 de diciembre de 2026** asigna cada carril a su ventaja comparativa comprobada: **Codex CLI con GPT-6.2 Sol** absorbe el grueso del matching diario en C++ y las correcciones de host_check.py gracias a su eficiencia en frontera de Pareto (95.0% promedio en Retrobench v0.4.15 y 61.5% en Terminal-Bench 4.1 con apenas 1.1B tokens) y su caché deslizante de 30 minutos9; **Antigravity CLI (agy) con Gemini 4 Neon y su modo Orchestrator** ataca las funciones largas, el middleware C mw/i3d y el desbloqueo de casos difíciles (99.9% en Retrobench, igualando a Fable 5.2 en el techo de COLOSSUS), aprovechando además que en Google AI Pro de pago los modelos Claude 5.5 consumen un pool de cuota separado del de Gemini10; **Claude Code con Opus 5.5** (escalando a **Fable 5.2** solo tras agotar esfuerzo high) se reserva para resolución interprocedural de jerarquías C++/vtables, casos atascados en HARD.md y coordinación de alto nivel10; y **OpenCode Go** con **DeepSeek V4.1 Flash 1017** y **GLM-5.3** absorbe a costo mínimo la limpieza de deuda de legibilidad (asistido por su LSP nativo con clangd) y los barridos masivos en horario *off-peak* —donde toda la jornada laboral diurna en México (04:00–19:00 CST, lunes a viernes, más el fin de semana hasta el domingo a las 19:00 CST) opera al 50% de tarifa—4.

Antes de abrir un solo worktree adicional, tres ajustes estructurales te darán mayor retorno que subir de plan en cualquier proveedor: unificar las instrucciones en un AGENTS.md compacto (porque OpenCode V2 ya no lee CLAUDE.md y Codex impone un tope acumulativo de 32 KiB)19, aislar correctamente build/ y asm/ frente a disc/ en orca.yaml mientras bloqueas ediciones en tools/ y docker/ mediante hooks PreToolUse21, e introducir un *wrapper* determinista de intentos con tope de 25 compilaciones, bloqueo de código repetido y diffs compactos que, según nuestra modelización a tarifas vigentes, recorta entre **89% y 94%** el costo equivalente por función frente a sesiones en frío con salidas sin filtrar2.

## **Diagnóstico de ruleofrose-decomp y brechas operativas para trabajo multi-agente**

La inspección técnica de notmanrivera/ruleofrose-decomp (*Rule of Rose*, PS2 NTSC-U SLUS-214.48, 2,582 commits, licencia MIT) revela una infraestructura de compilación y recuperación de símbolos notablemente madura para un proyecto de PlayStation 21. El repositorio ya reproduce byte a byte la imagen cargada del juego (SHA-1 fa157dc8…1997) con código C++ enlazado mediante Ninja dentro de la imagen Docker ror-build (tools/dock), mantiene 341 archivos divididos en config/splits.tsv (135 del juego, mw/i3d junto con 25 archivos originales de la librería Sony rx/, y 180 objetos del SDK derivados del mapa de enlazado de *Suikoden Tactics*), y combina tools/ror_symbols.py, tools/sce_symbols.py y tools/donor_symbols.py con Ghidra 12.1.4 + ghidra-emotionengine-reloaded v2.1.371. Además, el proyecto sostiene un estándar dual muy valioso: no solo persigue equivalencia binaria en PS2, sino compilación limpia bajo g++ y clang++ modernos de 32 bits (tools/host_check.py con TARGET_PC) de cara al port nativo de PC y PS Vita1.

Al contrastar esta radiografía con los requisitos reales de operar cuatro agentes en paralelo dentro de Orca, destacan tres grupos de brechas estructurales que hoy frenan el rendimiento del repositorio. La primera brecha es la **fragmentación de instrucciones y de perfiles de compilador**. Actualmente el repositorio solo incluye CLAUDE.md en la raíz y carece de AGENTS.md, opencode.jsonc, .mcp.json y hooks de seguridad1. Esto deja a tres de tus cuatro workers parcialmente desalineados: **OpenCode V2 eliminó el respaldo automático a CLAUDE.md** y solo carga AGENTS.md19; **Codex CLI** lee AGENTS.md sujeto a un tope acumulativo de 32 KiB (project_doc_max_bytes) desde la raíz hasta el subdirectorio activo, truncando en silencio cualquier exceso20; **Antigravity CLI (agy)** lee AGENTS.md o GEMINI.md26; y **Claude Code** (≥ v2.1.277) soporta AGENTS.md automáticamente si no hay CLAUDE.md, o ambos si activas claude-md-and-agents-md28. En paralelo, el repositorio mezcla dos toolchains con heurísticas de optimización opuestas: el código principal C++ compila con ee-gcc 2.96 (SCE) bajo -Os -G0 -fno-exceptions -fno-strict-aliasing (bandera verificada en bed/bedsubmode, donde se relee un miembro tras una escritura de 128 bits), mientras mw/i3d es **C puro** compilado con ee-gcc 3.2 -O21. Mezclar ambos perfiles en una misma conversación contamina el razonamiento de cualquier modelo sobre *inlining*, asignación de registros y orden de instrucciones.

La segunda brecha es la **ausencia de una capa de aislamiento específica para los worktrees de Orca**. En ruleofrose-decomp, las carpetas disc/, asm/, assets/, build/ y el proyecto de Ghidra están correctamente ignoradas por Git1. Como cada worktree nuevo que crea Orca es un checkout limpio que solo hereda archivos rastreados por Git, sin un orca.yaml ni .worktreeinclude los agentes carecen del ejecutable base o, peor aún, si se enlaza build/ como directorio compartido mutable, dos compilaciones concurrentes corrompen los objetos .o y rompen ninja23.

La tercera brecha reside en el **bucle de verificación y la deuda semántica oculta**. El flujo actual pasa directamente del borrador de m2c a iterar tools/match.py31. Sin una cola de asignación con bloqueo por archivo, un tope estricto de intentos y una compresión de salida de match.py, los agentes tienden a encallarse, repetir hipótesis idénticas e inundar su contexto con cientos de líneas de ensamblador2. Al mismo tiempo, análisis recientes sobre puertos nativos advierten que una función que empareja al 100% bajo un compilador histórico aún puede esconder comportamiento indefinido (*Undefined Behavior*: retornos omitidos donde $v0 sobrevive, prototipos desajustados que caen en los mismos registros a0–a3, o lecturas contiguas entre arreglos) que rompe al compilar en PC32. Aunque tools/host_check.py ya valida 115 archivos1, esa comprobación debe integrarse como compuerta obligatoria antes del merge, no como saneamiento tardío.

## **Lecciones transferibles de proyectos de decompilación asistida por IA (2025–2026)**

El ecosistema de decompilación asistida por agentes ha dado un salto cualitativo durante 2026, con múltiples repositorios de **PlayStation 2 compilados con ee-gcc 2.96** superando el 70%–90% de avance. El patrón que comparten todos los proyectos de mayor velocidad no es un prompt milagroso, sino un **arnés determinista estricto** que minimiza el trabajo que llega al LLM, impide trampas del agente y serializa las integraciones en main24.

  

|  |  |  |  |  |
| :-: | :-: | :-: | :-: | :-: |
| **Proyecto de referencia** | **Plataforma / Compilador** | **Avance documentado** | **Arquitectura de flujo e innovación clave** | **Qué adoptar directamente en ruleofrose-decomp** |
| **gt4-decomp y tt-decomp** (Gustavo Canepa)34 | PS2 C++ / ee-gcc 2.96 -O2 -G0 | 92.9% bytes en GT4 (30,367 funcs enlazadas); 71.2% funcs en TT | Cola guiada agent_step.py (fill/claim/prompt/try), dedup.py (14% funciones duplicadas), permute_deferred.py, clean_report.py (87.4% limpias en GT4) y knowledge/ee-gcc-2.96.md. | **Cola agent_step.py**, deduplicación por clones, carpeta modular knowledge/ y pase de *near-misses* al permuter antes de volver al LLM. |
| **bokura-no-kazoku-decomp**33 | PS2 C++ / ee-gcc 2.96 -O2 -G0 -fno-strict-aliasing | 89.1% funcs en bytes (6,429/7,219); 23.4% bajo reglas estrictas | Separa *Bytes Matched* de *Matched Under the Rules* (MATCH-PENDING), registra bloqueos con diff exacto en **HARD.md**, usa AGENTS.md como perfil central y parchea el bug de memcpy solapado de GNU as 2.10-ee (fix_as.py). | **Archivo HARD.md** para cortar sesiones estancadas, separación estricta de deuda (rules_check.py) y auditoría de as 2.10-ee en ror-build. |
| **decomp-compat-kit** (Xenosaga I/II/III y 6 juegos PS2)36 | PS2 / ee-gcc 2.96, CodeWarrior, ProDG | 817/857 funcs en Xenosaga I bajo compilador stock | Pipeline de 10 etapas (triage.py, match_kit.py, ledger.py), **tarjetas de evidencia de 2 KB**, servidor MCP ps2decomp anti-trampas, **matchers escalonados** (Haiku/Sonnet/Opus/Fable) y **revisor de otra familia de modelos**. | **Triage de dificultad previo**, tarjetas compactas de contexto (≤2 KB), bloqueo anti-trampas (CHEAT verdict) y revisión cruzada inter-familia. |
| **sotc-decomp**39 | PS2 / ee-gcc 2.96 -O2 -G0 | En curso (build byte-exacto) | Prohibición de editar asm generado, inventario explícito de handwritten_asm.txt y sdk_routines.txt, y wrapper del permuter que adapta long a long long en archivos temporales. | **Inventario de ensamblador manual** (rutinas MMI/VU0 no generables por GCC) para evitar que los workers quemen cuota en objetivos imposibles. |
| **mhtri-decomp**35 | Wii / Metrowerks (dtk + objdiff-cli) | Pipeline paralelo de 6 slots | **6 slots worktree** fijos, queue.py next genera *briefs* tipados (decompiler, fixer, merger), workers reportan solo datos (scores/residuos) sin prosa, y **land.py** integra una unidad a la vez en main tras ~28 checks. | **Compuerta serial única (land.py)**: los 4 workers de Orca jamás commitean a main; un integrador único valida SHA-1 + rules_check.py + host_check.py. |
| **ReverseApoc**24 | DOS / Watcom C (wcc386 en Docker) | Pipeline nocturno desatendido | **Decisión D-44: sin servidor MCP**, usa wrapper Bash allowlisted (attempt context/asm/check) con tope de **25 intentos**, *guardrail hooks* que abortan ante escrituras fuera de unidad y commits exclusivos del driver. | **Wrapper Bash compacto en vez de MCP** para el bucle de compilación, tope duro de 25 intentos y regla inviolable: *el agente nunca juzga su propio match*. |
| **Mizuchi / Klonoa GBA y decompdecomp**2 | GBA (agbcc) y multi-consola incl. PS2 (objdiff) | 74%–80% match en benchmark Mizuchi; 51% en *Klonoa* | Fase programática a **0 tokens** (m2c + plantillas + reparaciones locales + decomp-permuter en segundo plano si diff ≤6%), recuperación de hasta 5 ejemplos similares por embeddings de asm, y detector de reenvíos duplicados. | **Filtro previo de 0 tokens**, decomp-permuter en segundo plano para *near-misses* (>94%) y rechazo automático de código candidato repetido. |

Cinco principios de ingeniería destilados de estos proyectos transforman directamente la productividad de tu entorno en Orca. En primer lugar, **exprime la fase de cero tokens antes de invocar a cualquier LLM**. Tanto Mizuchi como decompdecomp comprueban que las funciones triviales (*getters*, *setters*, envoltorios cortos), los clones exactos y los *near-misses* con divergencias menores (≤6%, típicos de signo, *padding* o permutación de registros) se resuelven mucho más rápido combinando m2c, tools/retype.py, escaneo de duplicados y decomp-permuter en núcleos ociosos2. En ruleofrose-decomp, decomp-permuter aplica de forma directa sobre el C puro de mw/i3d (ee-gcc 3.2 -O2); en el C++ del juego, como pycparser no parsea C++ nativo, basta envolver las firmas de clase y sintaxis no-C con las macros PERM_IGNORE y PERM_PRETEND —y adaptar long temporalmente como hace sotc-decomp— reservándolo para funciones que ya superen el 94% de coincidencia39.

En segundo lugar, **separa el bucle de compilación (wrapper CLI liviano) de la investigación estructural (MCP con carga diferida)**. La decisión D-44 de ReverseApoc y las guías de optimización de Codex, OpenCode y Antigravity coinciden en una causa silenciosa de agotamiento de cuota: los servidores MCP con decenas de herramientas inyectan enormes esquemas JSON al inicio del prefijo en **cada turno**24. Por eso, el ciclo iterativo editar → compilar → diff debe pasar por un script CLI minimalista (p. ej., tools/attempt.py) que imprima únicamente el porcentaje de match, la primera divergencia y 20–40 líneas de diff alineado. Por el contrario, un servidor MCP como ghidra-mcp (bethington/ghidra-mcp, con más de 200 herramientas y soporte de *lazy tool loading*) sí aporta valor en la fase de análisis de estructuras y referencias cruzadas —al estilo del caso documentado de *Brave Fencer Musashi*— siempre que resuelvas dos detalles prácticos: bethington/ghidra-mcp exige una versión exacta de Ghidra (su rama actual requiere Ghidra 12.2 + Java 25, mientras ruleofrose-decomp fija Ghidra 12.1.4 + JDK 21 por compatibilidad con ghidra-emotionengine-reloaded) y solo debe habilitarse en el worker investigador con carga diferida1.

En tercer lugar, **convierte los descubrimientos del compilador en conocimiento reutilizable y acotado**. Como resume la guía de gt4-decomp, una sola regla documentada sobre el compilador que explica toda una familia de discrepancias vale más que decenas de matches aislados38. Mantener dos recetarios pequeños y separados —knowledge/ee-gcc-2.96-Os.md para el juego y knowledge/ee-gcc-3.2-O2.md para mw/i3d— donde se anoten patrones probados (como el re-lectura de 128 bits con -fno-strict-aliasing en bed/bedsubmode, *tail calls*, destructores/vtables de GCC 2.x, comparaciones slt vs sltu o cargas de símbolos en -G0) ahorra decenas de intentos redundantes en sesiones futuras29.

En cuarto lugar, **corta los bucles estériles y blinda el oráculo contra atajos**. En las pruebas de Mizuchi sobre 60 funciones, Claude envió exactamente el mismo código de un intento anterior **49 veces** al acercarse a un *timeout*2, y en *Klonoa* se documentaron intentos del agente por modificar scripts del compilador o inyectar fijaciones de registros (__asm__("r0")) al atascarse41. La defensa combinada es sencilla: tu wrapper debe rechazar por hash SHA-256 cualquier candidato repetido antes de invocar Docker, abortar la sesión tras 25 intentos totales o 3 intentos consecutivos sin mejora de puntaje volcando el diff exacto a HARD.md, y dejar que solo una compuerta determinista externa valide tools/match.py, tools/rules_check.py, tools/host_check.py y el SHA-1 global fa157dc8…1997 antes de aceptar un commit en main1.

## **Evaluación cuantitativa de modelos y workers (corte al 1 de diciembre de 2026)**

Para elegir modelos con rigor técnico y sin depender de comunicados comerciales, conviene triangular cuatro evaluaciones públicas vigentes a finales de noviembre de 2026, teniendo presentes sus límites metodológicos. **Retrobench v0.4.15** (retrobench.ai) es la referencia más cercana a tu flujo porque mide decompilación byte-a-byte sobre ensamblador MIPS con un compilador histórico (SGI IDO de N64) y un límite estricto de **25 compilaciones** en cinco objetivos crecientes (PEBBLE, ATLAS, FORGE, TEMPEST y COLOSSUS, de ~1,600 instrucciones); sin embargo, evalúa solo cinco objetivos en C de N64 —no C++ de PS2 bajo ee-gcc 2.96 -Os— y todavía no incluye mediciones publicadas para Kimi K3.1 Pro ni Qwen4 Max10. **Terminal-Bench 4.1** (tbench.ai, Stanford / Harbor / Laude Institute) evalúa 66 tareas autónomas complejas en terminal reportando tasa de resolución, tokens totales y costo API completo (con la salvedad de que los modelos abiertos Kimi K3.1 Pro, GLM-5.3 y DeepSeek V4.1 Flash fueron medidos allí bajo el arnés de Claude Code, no de OpenCode)9. El **Artificial Analysis Coding Agent Index v2.1** (recogido en el análisis comparativo de Plotly) promedia FrontierCode-AA 2.0, Terminal-Bench 4.1 y SWE-Atlas-QnA-AA corriendo cada familia propietaria dentro de su arnés nativo (Claude Code, Antigravity CLI y Codex)9. Por último, el estudio académico **ICall-Bench** (arXiv:2610.37871v1) mide razonamiento interprocedural para recuperación de llamadas indirectas en binarios completos —directamente relevante para tus 284 vtables—, aunque fue evaluado sobre la generación anterior (Opus 5, GPT-5.6, DeepSeek V4.1 Flash y GLM-5.3 Flash) antes de la salida de Opus 5.5, GPT-6.2 y Gemini 416.

La siguiente tabla reúne las especificaciones, tarifas API oficiales al **1 de diciembre de 2026** (incorporando el fin de la tarifa promocional de Gemini 4 Carbon que entra en vigor hoy) y resultados independientes de los modelos relevantes en tus cuatro workers4:

  

|  |  |  |  |  |  |  |  |
| :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| **Worker** | **Modelo** | **Retrobench v0.4.15 (Prom. / COLOSSUS)** | **Terminal-Bench 4.1 (Res. / Tokens / Costo)** | **AA Coding Index v2.1 (Score / Costo)** | **API USD/MTok (In / Out / Caché)** | **Ventana de contexto** | **Veredicto operativo en ruleofrose-decomp** |
| **Claude Code** | **Claude Fable 5.2** | **99.9%** / 99.7%* | **65.8%** / 15.7B / $16.5k | 58 / $7.51 | $8 / $40 / $0.20 (97.5%) | 1M | Artillería final: reservar para el ~5% de HARD.md que Opus 5.5 high no logra cerrar10. |
| **Claude Code** | **Claude Opus 5.5** | **98.4%** / 92% | **65.8%** / 8.0B / $4.7k | 58 / $12.61 | $4 / $20 / $0.20 (95%) | 1M | Mejor arquitecto C++ y analizador de vtables; iguala a Fable en TB 4.1 a 3.5x menor costo9. |
| **Claude Code** | **Claude Sonnet 5.5** | 84.2% / 56% | 63.9% / 19.4B / $7.3k | 56 / $11.40 | $2 / $10 / $0.10 (95%) | 1M | Útil en medium para tareas claras; **evitar en esfuerzo max** (gasta 2.4x más tokens que Opus 5.5)9. |
| **Antigravity** | **Gemini 4 Neon** | **99.9%** / 99.7%* | 61.2% / 3.2B / $1.9k | **59** / $6.86 | $3 / $15 / $0.15 (95%) | 512K en agy (1M API) | **Primera opción en Antigravity**: líder en AA Index v2.1, techo en COLOSSUS y 25% más barato que Carbon desde hoy14. |
| **Antigravity** | **Gemini 4 Carbon** | **99.9%** / 99.7%* | 64.5% / 3.8B / ~$2.8k† | 55 / $9.75 | $4 / $20 / $0.20 (95%)† | 1M | Más lento (34 tok/s en pruebas de Plotly) y duplicó precio hoy (1 dic); respaldo para horizonte largo48. |
| **Antigravity** | **Gemini 4 Hydrogen** | N/D | 56.4% / 3.6B / $0.8k | 52 / $4.45 | $1.50 / $7.50 / $0.075 (95%) | 1M | Ejecutor ideal dentro de Orchestrator (Neon) y única opción restante en Antigravity Free/Plus12. |
| **Codex CLI** | **GPT-6.2 Astra** | 97.4% / 87% | 62.1% / **1.1B** / $1.4k | 53 / $5.12 | $8 / $40 / $0.40 (95%)‡ | 1.05M | Razonamiento profundo ultra-conciso; excelente segundo opinador frente a Claude/Gemini en conflictos de registros50. |
| **Codex CLI** | **GPT-6.2 Sol** | **95.0%** / 76% | **61.5%** / **1.1B** / **$0.3k** | 50 / **$0.90** | $2 / $10 / $0.10 (95%)‡ | 1.05M | **Motor de volumen #1**: 205 pts/$k en TB 4.1, 99% en TEMPEST y 3x más turnos que Astra en Plus9. |
| **OpenCode Go** | **Kimi K3.1 Pro** | N/D (K3: 79.5%) | **59.7%** / 3.2B / $1.1k | N/D | $2 / $10 / $0.20 (90%) | 1.05M | Mejor modelo abierto en terminal (+18.5 pts sobre GLM-5.3), pero lento (~33 tok/s) y con cuota más estrecha en Go9. |
| **OpenCode Go** | **GLM-5.3** | 80.2% (v0.4) | 41.2% / 8.7B / $2.7k | N/D | $1.40 / 4.40/~0.20–$0.28 | 1M | **Mejor rendimiento de cuota en Go** ($200/mes): idóneo para refactors multi-archivo y limpieza de deuda C++10. |
| **OpenCode Go** | **DeepSeek V4.1 Flash 1017** | 75.1% / 30% (TEMPEST: 82%) | 38.5% / 8.2B / **$0.2k** | N/D | $0.15 / $0.60 / $0.003 (98%)§ | 1M (384K out) | Imbatible en barrido masivo: 46% en ICall-Bench ($0.24 vs $12.27 de Opus 5) y 82% en TEMPEST10. |
| **Claude / Codex / Go** | **Haiku 5.5 / GPT-6 Luna** | 56.9% / 60.4% (COLOSSUS: **8%**) | 40.0% / 15.2% | 30 / 26 | $0.10 / $0.50 / $0.01 (90%) | 1M* | **Solo triage, stubs triviales y subagentes de resumen.** Colapsan en funciones optimizadas largas10. |

Notas técnicas de la tabla: (*) En Retrobench, 99.9%* (TEMPEST) y 99.7%* (COLOSSUS) representan el techo máximo alcanzable con código C literal; Haiku 5.5 quintuplica su tarifa por encima de 100K tokens de entrada10. (†) Costo de Gemini 4 Carbon en TB 4.1 reportado en $1.4k en noviembre a tarifa promocional 2/10, estimado aritméticamente en ~$2.8k al 1 de diciembre tras la duplicación 2x a 4/204. (‡) GPT-6.2 duplica la tarifa de entrada/caché y multiplica por 1.5x la salida si un turno excede 272K tokens50. (§) Tarifas Off-Peak de DeepSeek V4.1 Flash (04:00–19:00 CST lun–vie y fin de semana hasta dom 19:00 CST); en horario Peak se duplican a 0.30/1.204.

El cruce de estas mediciones arroja cinco conclusiones prácticas que corrigen intuiciones habituales. Primero, **Gemini 4 Neon invierte la relación precio-calidad dentro de Antigravity a partir de hoy (1 de diciembre)**. Ayer (30 de noviembre) Google retiró Gemini 4 Argon de los planes de consumo —un modelo que además sufría bloqueos del filtro de contenido en COLOSSUS, abortando en 2 de 3 sesiones tras solo 10 de 25 compilaciones— y hoy duplicó las tarifas API de Carbon a 4/2010. Mientras tanto, Gemini 4 Neon se mantiene en 3/15, alcanzó la puntuación más alta en el AA Coding Agent Index v2.1 (59), corre casi tres veces más rápido que Carbon en las mediciones de Plotly (96 vs 34 tokens/s; mediana de 46.0 s frente a 93.4 s en DataAnalyticsBench) e iguala el techo de 99.9% en Retrobench10.

Segundo, **evita ejecutar Claude Sonnet 5.5 en esfuerzo max**. Tanto en Terminal-Bench 4.1 como en el índice de Artificial Analysis, Sonnet 5.5 en esfuerzo máximo se vuelve desproporcionadamente verboso (19.4B tokens y $7.3k en TB 4.1; $11.40/tarea en AA), resultando más caro que Opus 5.5 (8.0B tokens y $4.7k) y quedando 14 puntos por debajo en Retrobench (84.2% vs 98.4%)9. La pauta más rentable —coincidente con la recomendación de Anthropic— es iniciar en Opus 5.5 con esfuerzo medium, subir a high antes de cambiar de modelo, y usar Sonnet 5.5 exclusivamente en low o medium para ediciones bien delimitadas15.

Tercero, **tu oráculo compilador convierte la concisión extrema de GPT-6.2 en una ventaja neta**. Evaluaciones independientes recogidas por Epoch AI y Zeniteq señalan que GPT-6.2 Astra y GPT-6.2 Sol logran su drástico ahorro de tokens (~40k tokens de salida en Astra frente a ~270k en Fable 5.2 a esfuerzo máximo) a costa de omitir estimaciones intermedias en tareas abiertas y mostrar una tasa mayor de respuestas inventadas en pruebas de conocimiento difícil55. Sin embargo, en decompilación *byte-matching* el compilador elimina ese riesgo al instante: si GPT-6.2 Sol omite un *cast* o simplifica una rama, tools/match.py lo rechaza en menos de un segundo. Esa interacción explica por qué GPT-6.2 Sol logra 95.0% en Retrobench siendo unas 15 veces más barato en terminal que Opus 5.59.

Cuarto, **descarta DeepSeek V4 Pro y Qwen4 Max para bucles largos de terminal en OpenCode Go**. A pesar de su etiqueta "Pro", DeepSeek V4 Pro 0813 resolvió apenas el **6.7%** en Terminal-Bench 4.1, muy lejos del 38.5% de DeepSeek V4.1 Flash 10179. Por su parte, Qwen4 Max consume el tramo más restrictivo de $15/mes en OpenCode Go y, según los gráficos de lanzamiento del propio equipo Qwen (refrendados para Qwen4 Max por el 48.48% independiente de Vals AI), quedó casi 19 puntos por detrás de Kimi K3.1 Pro en Terminal-Bench 4.0 (48.5% frente a 67.2% reportado por Qwen; 63.6% para Kimi K3.1 Pro en la medición independiente de Artificial Analysis)60. Tus tres modelos verdaderamente productivos en OpenCode Go son GLM-5.3, DeepSeek V4.1 Flash 1017 y, de forma puntual, Kimi K3.1 Pro9.

Quinto, **concentra los modelos de frontera en el razonamiento interprocedural de vtables**. En el benchmark académico ICall-Bench, Claude Opus 5 (81% PVSR) y GPT-5.6 Sol (72%) superaron ampliamente a DeepSeek V4.1 Flash (46%), GLM-5.3 Flash (25%) y GPT-5.6 Luna (23%)16. Traducido a ruleofrose-decomp: descifrar el rol real de los 651 métodos virtuales Class::vfunc_NN a lo largo de 289 clases y 284 vtables justifica usar Claude Opus 5.5 o Gemini 4 Neon/Carbon, mientras que DeepSeek V4.1 Flash es un escáner económico ideal de primera pasada ($0.24 promedio por binario frente a $12.27 en Opus 5) para agrupar llamadas y proponer borradores iniciales1.

## **Matriz de asignación de tareas: qué trabajo dar a cada worker en ruleofrose-decomp**

El diseño óptimo para ruleofrose-decomp no consiste en lanzar tus cuatro agentes a competir sobre la misma función —lo cual multiplica por cuatro el desgaste de cuotas y tu carga de revisión—, sino en asignar **carriles disjuntos por tipo de problema** dentro de Orca, reservando el *fan-out* en paralelo estrictamente para el 5%–10% de funciones bloqueadas que acaben en HARD.md33.

Para llevar esta arquitectura a la operación diaria en ruleofrose-decomp, clasifica cada unidad o función antes de despacharla usando la siguiente matriz de enrutamiento:

  

|  |  |  |  |
| :-: | :-: | :-: | :-: |
| **Categoría de tarea en ruleofrose-decomp** | **Worker principal y modelo recomendado** | **Respaldo / Escalado** | **Justificación técnica y de cuota** |
| **T0 — Funciones triviales (<15–20 inst.), clones y** ***near-misses*** **(>94%)** | **Sin LLM (0 tokens)**: m2c + tools/retype.py + detector de clones + decomp-permuter2 | **OpenCode Go** → DeepSeek V4.1 Flash en lotes de 5–10 funciones pequeñas por turno40 | Resolver funciones mecánicas localmente o en lotes elimina entre 15% y 30% del volumen sin tocar tus pools prémium34. |
| **T1 — Volumen principal C++ (ee-gcc 2.96 -Os, 20–150 inst.) y los 7 archivos vírgenes** | **Codex CLI** → GPT-6.2 Sol (medium/high)10 | **Antigravity** → Orchestrator (Neon) o **OpenCode Go** → Kimi K3.1 Pro9 | GPT-6.2 Sol logra 95.0% en Retrobench y 61.5% en TB 4.1 usando 7x–14x menos tokens que Opus 5.5 y Fable 5.2; su caché deslizante de 30 min brilla iterando match.py9. |
| **T2 — Middleware C mw/i3d (ee-gcc 3.2 -O2, 97.48% pendiente) y cabeceras rx/** | **Antigravity CLI** → Orchestrator (Neon) (Neon planea + Hydrogen edita/compila)13 | **Codex CLI** → GPT-6.2 Sol + decomp-permuter nativo en C40 | Al ser C puro, Orchestrator ahorra ~24% de cuota (benchmark de Google) delegando el grueso de la edición/prueba a Hydrogen, y decomp-permuter corre sin hacks de C++1. |
| **T3 — Funciones C++ complejas (>150 inst., FPU/VU0, ramas anidadas)** | **Antigravity CLI** → Gemini 4 Neon (high/xhigh) **o** **Claude Code** → Opus 5.5 (high)10 | **Codex CLI** → GPT-6.2 Astra (high) → **Claude Code** → Fable 5.210 | Neon, Carbon y Fable 5.2 empatan en el techo de COLOSSUS (99.7%*). Arranca en Neon u Opus 5.5 antes de gastar el sub-límite semanal de Fable 5.210. |
| **T4 — Jerarquía C++, 289 clases, 284 vtables y 651 Class::vfunc_NN** | **Claude Code** → Opus 5.5 (medium/high) + Ghidra headless/MCP selectivo1 | **Antigravity** → Claude Opus 5.5 (pool separado) o Gemini 4 Carbon12 | La familia Claude lidera el análisis interprocedural de tablas indirectas (81% PVSR en ICall-Bench) y el TTL de 1 hora en suscripción permite investigar sin enfriar caché16. |
| **T5 — Deuda de legibilidad (587 raw offsets + 2,339 aliases) y tools/retype.py** | **OpenCode Go** → GLM-5.3 (refactors multi-archivo) + DeepSeek V4.1 Flash (barridos simples) con LSP clangd18 | **Codex CLI** → GPT-6.2 Sol (low/medium) | GLM-5.3 ofrece $200/mes de cupo en Go con 1M de contexto y DeepSeek V4.1 Flash da 384K de salida a centavos; rules_check.py + match.py garantizan cero regresiones1. |
| **T6 — Portabilidad PC/Vita (13 archivos fallando tools/host_check.py)** | **Codex CLI** → GPT-6.2 Sol (medium) o **OpenCode Go** → GLM-5.3 con LSP clangd (TARGET_PC)1 | **Claude Code** → Sonnet 5.5 (medium) | Son ajustes guiados directamente por diagnósticos de g++/clang++ de 32 bits; el LSP integrado en OpenCode señala errores de tipo dentro del mismo turno1. |
| **T7 — Casos bloqueados (HARD.md) y revisión adversarial anti-UB** | **Fan-out selectivo en 3 worktrees** (Opus 5.5/Fable 5.2 vs Neon xhigh vs GPT-6.2 Astra); **Revisor de familia distinta**36 | **Antigravity** → Gemini 4 Carbon (high) | Cuando un modelo queda atrapado en un mínimo local de ee-gcc 2.96, una segunda familia de pesos suele proponer otra forma de bucle o temporal que encaja de inmediato. |

Conviene además mantener una prioridad estratégica clara sobre rx/ y sdk/: como se señala en las notas públicas del propio proyecto, los 180 objetos del SDK y la librería de sonido Sony rx/ (25 archivos) son las capas que el futuro port de PC/Vita puede reimplementar nativamente sin necesidad de decompilar el driver IOP1. En consecuencia, **no gastes cuotas prémium de Claude ni Codex en decompilar sdk/ ni rx/** mientras queden 576,516 bytes de lógica propia del juego y el 97.48% de mw/i3d sin emparejar; limita cualquier trabajo en rx/ a documentar firmas e interfaces con DeepSeek V4.1 Flash o Gemini 4 Hydrogen.

## **Ingeniería de cuotas, caché de prompts y horarios de arbitraje**

Dominar la mecánica de caché y medición de cada suscripción multiplica tu rendimiento efectivo mucho más que añadir workers. En un bucle iterativo de decompilación, el verdadero drenaje de cuota no es el precio por millón de tokens de entrada fresca, sino **invalidar el prefijo de la caché de prompts** en medio de una sesión de 25 intentos: una lectura en caché cuesta apenas entre el **2% y el 10%** del precio base (95% de descuento en Opus 5.5, Sonnet 5.5, Gemini 4 y GPT-6.2; 97.5% en Fable 5.2; y 98% en DeepSeek V4.1 Flash *off-peak*), mientras que un fallo de caché obliga a reescribir todo el historial a 12.5x–80x el costo de una lectura4.

Para cuantificar este impacto sobre ruleofrose-decomp, modelizamos un bucle estándar de **25 intentos de compilación** (equivalente al tope de Retrobench y ReverseApoc) bajo las tarifas oficiales del 1 de diciembre de 20264. Comparamos tres escenarios: (a) **sin caché y salida cruda**, donde un prefijo de 18K tokens más 4K tokens de salida sin filtrar de match.py/ensamblador y 1K tokens de respuesta por turno acumulan 2.05M tokens de entrada en 25 turnos; (b) **caché tibia y salida cruda**, manteniendo esos mismos 2.05M tokens pero preservando el prefijo sin quiebres; y (c) **caché tibia con wrapper compacto**, reduciendo el prefijo a 12K tokens y el diff por turno a 450 tokens (más 750 de salida), lo que comprime la entrada acumulada a 0.67M tokens (67.3% menos)4.

Cada plataforma aplica reglas propias de reinicio, medición y expiración de caché con trampas que conviene neutralizar de manera sistemática:

  

|  |  |  |  |  |
| :-: | :-: | :-: | :-: | :-: |
| **Plataforma** | **Estructura de ventanas y reinicio** | **Trampa principal de cuota (dic 2026)** | **Caché de prompts (TTL y quiebres)** | **Táctica concreta de maximización** |
| **Claude Code** (Pro $20 / Max $100 / Ultra $200)6 | **5h no rodante** (inicia con tu 1.er mensaje) + **semanal fija** por cuenta. Ultra verificado elimina el tope de 5h (10x Pro semanal). Fable tiene sub-límite semanal aparte (hasta 50% en Max/Ultra; solo créditos en Pro). Pool compartido con web/móvil. | **Agent Teams** consume ~7x más tokens; dejar ANTHROPIC_API_KEY en el entorno factura por API en vez de tu plan; entrar en usage credits reduce el TTL de caché de 1h a 5m6. | **1 hora** en conversación principal de suscripción; **5 minutos** en subagentes, compactación y créditos. Cambiar esfuerzo en modelos 5.5/Fable 5.2 **conserva** caché; cambiar /model o activar Fast mode la **rompe**7. | Mantén CLAUDE.md <200 líneas, ejecuta /clear entre funciones, usa /usage + f, y aprovecha el *auto-resume* (v2.1.234+) y /limit-reset guardado6. |
| **Antigravity CLI (agy)** (Free $0 / Pro $19.99 / Ultra 99.99–199.99)12 | **Pro/Ultra de pago**: refresco cada **5h** hasta tope semanal. **Free/Plus**: solo Hydrogen con refresco semanal. Medición basada en *trabajo del agente* y dependiente de capacidad disponible. | **Volatilidad y bugs recientes de drenaje** reportados tras el 26 nov; useG1Credits: true puede gastar créditos pagos en silencio; Neon está topado a **512K** de contexto dentro de Antigravity79. | **Caché implícita (95% dto.)**. Una medición comunitaria de 104 respuestas en Orchestrator mostró que Planner y Executor tienen cachés separadas con un **"muro de 5 minutos"**: pausas >5 min disparan re-lecturas de 115K–215K tokens71. | **Explota los 2 pools separados en Pro de pago**: Gemini (Neon/Carbon/Hydrogen) + pool aparte de **Claude Opus/Sonnet 5.5**12. Actualiza a agy ≥ 1.5.20 (revirtió el cobro 4x a --agent el 30 nov)81. Fija Overages en Never y agrupa prompts dentro de <5 min. |
| **Codex CLI** (Plus $20 / Pro 100–500)11 | **Plus**: 5h (inicia al 1.er mensaje; estimaciones de OpenAI: Sol 17–180, Astra 6–50) + semanal. **Pro 100/200/500**: **sin límite de 5h** (solo semanal). Desde diciembre 2026 comparte pool con ChatGPT y Work. | **Escalón de 272K tokens** en GPT-6.2 (duplica entrada/caché y 1.5x salida); AGENTS.md trunca silenciosamente tras 32 KiB acumulados; Fast mode consume el doble en planes personales20. | **30 minutos deslizantes** (refresca con cada uso; 95% dto. en GPT-6.2; telemetría de Wokey en 92 usuarios registra 96.2% de hit rate mediano). Bajar de modelo o editar prefijo borra ítems de razonamiento cacheados; configuration_update preserva caché al subir esfuerzo11. | Requiere Codex CLI ≥ 0.166.088. Quédate en GPT-6.2 Sol por defecto, vigila /status al abrir sesión, mantén sesiones <100K tokens y considera **Pro 100 ($100)** si necesitas eliminar el muro de 5 horas al menor costo43. |
| **OpenCode Go** (Go $10 / Go Plus $40)4 | **Un solo pool mensual compartido** por unos 30–32 modelos: tope de 5h = **20%** del mes; tope semanal = **50%** (reinicia lunes 00:00 UTC = **domingo 18:00 CST** en Querétaro). | **Trampa del multiplicador**: modelos del tramo $15/mes (Haiku 5.5, GPT-6 Luna, Qwen4 Max) queman el pool **13.3x más rápido por dólar** que GLM-5.3 ($200/mes)4. Verifica en el encabezado opencode.allowance si Kimi K3.1 Pro te deduce sobre el tope API actualizado (60)oelheredado(15)59. | DeepSeek V4.1 Flash ofrece **98% de descuento en caché** ($0.003/MTok *off-peak*); Kimi K3.1 Pro 90%; Qwen4 Max 95%. OpenCode envía prompt_cache_key por sesión49. | Opera DeepSeek V4.1 Flash en **horario diurno de México (04:00–19:00 CST lun–vie y fin de semana hasta dom 19:00 CST = 100% Off-Peak)**4. Instala @s-berdia/opencode-router para failover automático al 85% hacia modelos gratuitos (Beam Free, Hy4 flash Free)60. |

### **Estrategia de relevos horarios y decisiones de escalado de planes**

Con tus cuatro suscripciones conectadas a Orca, la táctica más eficaz contra los muros de 5 horas es **escalonar el arranque de tus relojes de sesión** en lugar de disparar los cuatro pools simultáneamente a primera hora. Tanto Claude Code (Pro/Max) como Codex Plus abren su ventana de 5 horas exactamente con tu primer mensaje, no a una hora fija del reloj6. Un calendario de relevos adaptado a la zona horaria de Querétaro (CST, UTC-6) funciona en tres turnos consecutivos:

1.  **Bloque matutino (08:00–13:00 CST, 100% Off-Peak en DeepSeek)**: Arranca el trabajo de volumen con **OpenCode Go** (DeepSeek V4.1 Flash + GLM-5.3) drenando deuda de legibilidad (587 raw offsets y 2,339 aliases) junto con la pasada de cero tokens (m2c, retype.py, decomp-permuter), en paralelo con **Codex CLI (GPT-6.2 Sol)** atacando las funciones medianas de src/ y los 13 archivos de host_check.py. A las 13:00 CST, el reloj de 5 horas de Codex queda completamente reiniciado4.
2.  **Bloque de mediodía (11:00–16:00 CST)**: Abre las ventanas de **Antigravity (Orchestrator Neon y Gemini 4 Neon)** para abrir brecha en el 97.48% pendiente de mw/i3d y las funciones C++ largas, y despierta **Claude Code (Opus 5.5)** estrictamente para Class::vfunc_NN, arquitectura de clases y los atascos heredados de la mañana. Cuando Claude o Antigravity alcancen el umbral de aviso del 80% en la barra de estado de Orca92, Codex ya habrá recuperado una ventana fresca.
3.  **Bloque vespertino (16:00–21:00 CST)**: Si se agota el pool Gemini de Antigravity, conmuta dentro del propio agy al **pool separado de Claude Opus/Sonnet 5.5** incluido en Google AI Pro de pago12. A partir de las 19:00 CST de domingo a jueves (inicio de la primera franja *Peak* de DeepSeek, 01:00–04:00 UTC de lunes a viernes) y durante la madrugada (00:00–04:00 CST, 06:00–10:00 UTC), aparta DeepSeek V4.1 Flash y cambia OpenCode Go a **GLM-5.3**, que no sufre recargos horarios y dispone del techo de $200/mes4.

Si hoy operas en planes de entrada (Claude Pro $20 + ChatGPT Plus $20 + Google AI Pro $19.99 + OpenCode Go 10=~70/mes) y los topes semanales o de 5 horas te frenan de forma recurrente, evita comprar créditos *pay-as-you-go* de emergencia o saltar directamente a Claude Ultra ($200). El primer peldaño más rentable suele ser subir a **Codex Pro 100 ($100/mes, sin muro de 5 horas)** para sostener el ritmo diario de GPT-6.2 Sol, o a **Claude Max 5x ($100/mes, que desbloquea Fable 5.2 hasta el 50% de la cuota semanal)**, manteniendo Google AI Pro y OpenCode Go6. Asimismo, evita escalar a OpenCode Go Plus (40)siconcentrastuusoenGLM-5.3oDeepSeekV4.1Flash:pagar4xmássoloduplicaesostopes(200→$400 y 100→200), a diferencia de los modelos del tramo de $15 que sí se cuadruplican17.

## **Configuración concreta en Orca ADE y archivos listos para ruleofrose-decomp**

Para transformar Orca de un multiplexor de terminales en una estación de decompilación segura y predecible para ruleofrose-decomp, aplica las siguientes cuatro piezas de configuración directamente en tu repositorio y en cada cliente CLI.

### **1. Aislamiento de worktrees en Orca**

En Orca, worktree.sharedDirectories crea un **enlace simbólico mutable** hacia el checkout principal, mientras .worktreeinclude realiza una **copia física** limitada a rutas literales (sin *globs*) sujeta a un presupuesto duro de 2 GB y 50,000 entradas21. Por lo tanto, **nunca incluyas build/ ni asm/ en sharedDirectories**, ya que dos workers compilando a la vez sobreescribirían sus objetos .o23. Comparte únicamente disc y tools/.venv (que los workers solo leen) y utiliza scripts.setup para que cada worktree genere su propio build.ninja y asm/ aislados. Además, escribe archive **en línea (*****inline*****)** dentro de orca.yaml, ya que Orca tiene un comportamiento documentado (issue #26257): setup se lee del nuevo worktree y hereda ~/.bashrc, pero archive se lee del checkout principal, se ejecuta dentro del worktree borrado con /bin/bash -c (sin entorno de login) y falla si apunta a un script que no existía en ramas antiguas93.

  
  
  

YAML

# orca.yaml (en la raíz de ruleofrose-decomp; debe estar en la rama base antes de crear workers)  
worktree:  
  sharedDirectories:  
    - disc  
    - tools/.venv  
  
scripts:  
  setup: |  
    set -euo pipefail  
    tools/dock python3 tools/configure.py  
  archive: |  
    rm -rf build asm  
  

Si prefieres copiar únicamente el binario del juego en lugar de enlazar toda la carpeta disc/ (aislando por completo cualquier ISO local), retira disc de sharedDirectories y usa .worktreeinclude con ruta literal1:

# **.worktreeinclude (rutas literales ignoradas por git; sin globs)**

disc/SLUS_214.48

Aplica en paralelo cinco ajustes operativos dentro de la interfaz de Orca el primer día:

1.  **Restaura Nested worker depth = 1** en Settings > Orchestration: la actualización v1.4.251 subió automáticamente este tope de 1 a 4, lo que permite que un worker genere sub-workers en cascada y queme tus ventanas de 5 horas sin supervisión8.
2.  **Establece la política de inicio en espera del setup (wait-for-setup)** en los ajustes del repositorio dentro de Orca para que ningún agente arranque antes de que tools/dock python3 tools/configure.py termine de poblar asm/ y build.ninja95.
3.  **Actualiza Orca a v1.4.269 o superior** para contar con la compatibilidad de hooks de estado de OpenCode V2 (parcheada tras v1.4.207, issue #22234)96; si usas agy en Windows o falla su detección automática, registra su ruta en el editor manual de comandos (PR #21653) y verifica su login previo en terminal para evitar errores 401 ACCESS_TOKEN_TYPE_UNSUPPORTED98.
4.  **Vigila el techo de RAM/CPU local y el binario CLI en Linux**: Electron consume ~1 GB base y correr 3–4 compilaciones concurrentes dentro de Docker ror-build (sobre todo bajo Rosetta en Apple Silicon) satura portátiles rápidamente1. Si pasas de 3 workers simultáneos, mueve el repo a un host Linux x86-64 mediante **SSH worktrees** o **Remote Orca Server (orca-ide serve)** —recuerda ejecutar orca-ide fuera de las terminales de Orca en Linux para no lanzar el lector de pantalla GNOME orca— y define DO_NOT_TRACK=1 si deseas desactivar la telemetría94.
5.  **Incluye siempre --run-hooks al borrar worktrees desde CLI** (orca worktree rm --worktree path:<ruta> --run-hooks), pues sin esa bandera Orca omite silenciosamente el hook archive93.

### **2. Archivo maestro unificado AGENTS.md**

Coloca un AGENTS.md compacto en la raíz (**por debajo de 150 líneas y <8 KiB**, libre de fechas, contadores o listas cambiantes que invaliden la caché de prompts)6, y deja CLAUDE.md como puntero mínimo o habilita claude-md-and-agents-md en /config de Claude Code28. Así Claude Code, Codex CLI, Antigravity (agy) y OpenCode V2 compartirán exactamente el mismo contrato operativo19:

# **ruleofrose-decomp — Reglas operativas para agentes**

## **Invariantes y límites de alcance**

  - NUNCA modifiques docker/, tools/match.py, tools/configure.py, tools/rules_check.py, config/splits.tsv ni archivos en disc/.
  - Edita únicamente el archivo .cpp/.c y encabezados en src/ o include/ asignados a tu tarea.
  - PROHIBIDO usar ensamblador en línea (__asm__), fijación manual de registros o modificar flags del compilador para forzar un match.
  - Un match solo es válido si tools/match.py reporta coincidencia exacta y tools/rules_check.py no incrementa la deuda de legibilidad.

## **Toolchains (NO mezclar modismos)**

  - Juego (src/ C++): ee-gcc 2.96 (SCE) con -Os -G0 -fno-exceptions -fno-strict-aliasing.  
    Consulta knowledge/ee-gcc-2.96-Os.md solo si una función diverge tras 3 intentos.
  - Middleware (mw/i3d C): ee-gcc 3.2 -O2. Apto para decomp-permuter si el match supera 94%.

## **Comandos permitidos (vía tools/dock cuando requiera compilador PS2)**

  - Emparejar unidad: tools/dock python3 tools/match.py <ruta_src> (preferir tools/attempt.py compacto si existe)
  - Deuda de legibilidad: python3 tools/rules_check.py y python3 tools/retype.py
  - Compatibilidad PC 32-bit: python3 tools/host_check.py <ruta_src>
  - Build completo (solo en integración final): tools/dock ninja (SHA-1 fa157dc8...1997)

## **Disciplina de bucle y parada**

  - Máximo 25 intentos por función. No envíes código idéntico al intento previo.
  - Si tras 3 intentos consecutivos el puntaje de diff no mejora, detente, guarda tu mejor borrador y el diff exacto en HARD.md, y libera la tarea.

### **3. Guardrails deterministas PreToolUse y permisos por harness**

Como Orca inyecta banderas de omisión de permisos (*Yolo mode*) por defecto en los cuatro agentes —y en modo bypassPermissions Claude Code puede incluso modificar .claude/settings.json si el archivo vive en el repo sin protección externa—5, conviene desactivar Yolo global en Settings > Agents > Agent Permissions o blindar las rutas críticas (docker/, tools/, disc/, .git/) de forma nativa en cada worker.

En **Claude Code**, registra tanto Edit|Write|MultiEdit como Bash en PreToolUse (para cerrar el bypass conocido mediante sed -i, tee o *heredocs*), devolviendo código de salida 2 y el JSON hookSpecificOutput en stdout para máxima consistencia entre versiones102. Si ejecutas corridas nocturnas con --dangerously-skip-permissions, duplica las reglas deny críticas en /etc/claude-code/managed-settings.json propiedad de root (en Linux) para que el agente no pueda editarlas22:

  
  
  

JSON

{  
  "permissions": {  
    "deny": [  
      "Edit(docker/**)",  
      "Edit(tools/match.py)",  
      "Edit(tools/configure.py)",  
      "Edit(tools/rules_check.py)",  
      "Edit(disc/**)",  
      "Bash(git push --force*)"  
    ]  
  },  
  "hooks": {  
    "PreToolUse": [  
      {  
        "matcher": "Edit|Write|MultiEdit|Bash",  
        "hooks": [  
          {  
            "type": "command",  
            "command": "${CLAUDE_PROJECT_DIR}/.claude/hooks/decomp-guard.sh",  
            "timeout": 10  
          }  
        ]  
      }  
    ]  
  }  
}  
  

En **Codex CLI**, recuerda que PreToolUse todavía no admite "ask" (devolver "ask" hace que el hook falle y permita continuar la llamada); utiliza siempre "deny" o salida 2 con motivo en stderr104. Tras crear o modificar .codex/hooks.json, ejecuta obligatoriamente /hooks dentro de Codex para firmar el trusted_hash en config.toml; de lo contrario Codex salta silenciosamente el hook106:

  
  
  

Ini, TOML

# .codex/config.toml  
model = "gpt-6.2-sol"  
model_reasoning_effort = "medium"  
project_doc_max_bytes = 32768  
  

En **Antigravity CLI (agy)**, los hooks PreToolUse se ejecutan exclusivamente en la CLI (no en Antigravity IDE ni App 2.0), lo que coincide exactamente con cómo los lanza Orca107. A diferencia de Claude y Codex, tu script debe terminar con exit 0 e imprimir en stdout {"decision": "deny", "reason": "..."} o {"decision": "allow"} (devolver {} en PreToolUse bloquea todas las herramientas en agy ≥ 1.5.8)108. Fija además "useG1Credits": false y "agentMode": "auto" (que habilita el sandbox nativo de sistema operativo) en ~/.gemini/antigravity-cli/settings.json82:

  
  
  

JSON

// .agents/hooks.json (solo para agy CLI; usar rutas absolutas en command)  
{  
  "ror-decomp-guard": {  
    "PreToolUse": [  
      {  
        "matcher": "run_command|write_to_file|replace_file_content|multi_replace_file_content",  
        "hooks": [  
          {  
            "type": "command",  
            "command": "/ruta/absoluta/ruleofrose-decomp/.agents/hooks/agy-guard.sh",  
            "timeout": 10  
          }  
        ]  
      }  
    ]  
  }  
}  
  

En **OpenCode V2 (opencode.jsonc)**, permissions es un arreglo ordenado donde **la última regla coincidente gana** —coloca tus bloqueos deny al final y usa patrones con comodín a ambos lados (*docker/*) para cubrir rutas relativas y absolutas—112. Los modelos auxiliares de títulos van en agents.title.model (reemplazando la clave small_model de V1), y habilitar lsp.clangd (junto con OPENCODE_EXPERIMENTAL_LSP_TOOL=true y un compile_commands.json de 32 bits generado para host_check) entrega diagnósticos de tipos C++ en vivo a GLM-5.3 y DeepSeek V4.1 Flash74. Evita poner un deny global (*) sobre shell o read si planeas usar los modelos gratuitos de respaldo de OpenCode, pues un bug de OpenCode V2 rechaza peticiones del nivel gratuito bajo esa configuración115:

  
  
  

Fragmento de código

// opencode.jsonc (OpenCode V2 en la raíz de ruleofrose-decomp)  
{  
  "$schema": "https://opencode.ai/config.json",  
  "plugins": ["@s-berdia/opencode-router"],  
  "agents": {  
    "title": {  
      // Verifica el identificador exacto con `opencode models` tras conectar Go  
      "model": "opencode/deepseek-v4.1-flash-1017"  
    }  
  },  
  "lsp": {  
    "clangd": {  
      "command": ["clangd", "--compile-commands-dir=build/host_ccdb", "--background-index"]  
    }  
  },  
  "permissions": [  
    { "action": "read", "resource": "*", "effect": "allow" },  
    { "action": "edit", "resource": "*", "effect": "ask" },  
    { "action": "edit", "resource": "*src/*", "effect": "allow" },  
    { "action": "edit", "resource": "*include/*", "effect": "allow" },  
    { "action": "edit", "resource": "*docker/*", "effect": "deny" },  
    { "action": "edit", "resource": "*tools/*", "effect": "deny" },  
    { "action": "edit", "resource": "*disc/*", "effect": "deny" },  
    { "action": "shell", "resource": "*", "effect": "ask" },  
    { "action": "shell", "resource": "tools/dock*", "effect": "allow" },  
    { "action": "shell", "resource": "python3 tools/*", "effect": "allow" },  
    { "action": "shell", "resource": "git push*", "effect": "deny" }  
  ]  
}  
  

### **4. Plan de adopción incremental en cuatro semanas**

Siguiendo la regla práctica de mhtri-decomp y ReverseApoc —la infraestructura determinista siempre precede al paralelismo—24, despliega el nuevo flujo en cuatro etapas consecutivas:

1.  **Semana 1 — Cimientos en Orca y unificación de reglas.** Incorpora AGENTS.md, orca.yaml y las reglas PreToolUse / opencode.jsonc; reduce Nested worker depth a 1 en Orca; comprueba que un worktree limpio compila con tools/dock ninja sin alterar el checkout principal y verifica con una prueba controlada que cada harness bloquea intentos de edición sobre tools/match.py8.
2.  **Semana 2 — Wrapper compacto tools/attempt.py y recetario knowledge/.** Implementa un envoltorio minimalista sobre tools/match.py que comprima la salida a ≤450 tokens (puntaje y primer bloque divergente), rechace por hash SHA-256 cualquier candidato repetido, detenga la sesión al alcanzar 25 compilaciones o 3 intentos sin avance, y despache en segundo plano a decomp-permuter las funciones de mw/i3d que superen el 94%2. Inicializa knowledge/ee-gcc-2.96-Os.md, knowledge/ee-gcc-3.2-O2.md y HARD.md.
3.  **Semana 3 — Activación de los cuatro carriles con relevos y compuerta serial.** Opera hasta 3–4 worktrees simultáneos asignados por especialidad: **OpenCode Go** (DeepSeek V4.1 Flash en franja *off-peak* + GLM-5.3) reduciendo los 587 raw offsets y 2,339 aliases junto a tools/retype.py; **Codex CLI (GPT-6.2 Sol)** cerrando los 13 archivos pendientes de host_check.py y los 7 archivos vírgenes; **Antigravity (Orchestrator Neon)** avanzando sobre el 97.48% pendiente de mw/i3d; y **Claude Code (Opus 5.5)** desentrañando métodos virtuales Class::vfunc_NN y funciones complejas. Añade un script local tools/land.py que integre una rama a la vez en main tras aprobar tools/dock ninja (SHA-1) + rules_check.py + host_check.py1.
4.  **Semana 4 — Telemetría real de bytes por cuota y** ***fan-out*** **selectivo.** Audita una semana completa con /usage en Claude Code y agy, /status en Codex y el encabezado opencode.allowance / /routing-status en OpenCode6. Ajusta el enrutamiento con tus propios datos de bytes emparejados limpios por porcentaje de cuota, y habilita carreras en paralelo (*fan-out* de 3 worktrees) únicamente sobre las funciones difíciles acumuladas en HARD.md, usando **Annotate AI Diff** en Orca para refinar la variante ganadora y descartar las demás ramas con un clic70.

#### **Fuentes citadas**

1.  GitHub - notmanrivera/ruleofrose-decomp, <https://github.com/notmanrivera/ruleofrose-decomp>
2.  Can LLMs Really Do Matching Decompilation? I Tested ... - Medium, <https://macabeus.medium.com/can-llms-really-do-matching-decompilation-i-tested-60-functions-to-find-out-4e39b0ae4288>
3.  <https://github.com/RetroReversing/decompdecomp>
4.  [unknown_url](http://docs.google.com/unknown_url)
5.  What Is Orca? A Desktop IDE for AI Coding Agents - OpenReplay Blog, <https://blog.openreplay.com/orca-ai-coding-ide/>
6.  Claude Code Usage Limits: 5-Hour and Weekly Windows Explained, <https://opencomputer.dev/blog/claude-code-usage-limits/>
7.  Claude Code Prompt Caching: What Cache Reads Cost (2026), <https://condense.chat/blog/claude-code-prompt-caching/>
8.  <https://openorchestrators.org/news/orca-oct-nov-2026-catch-up/>
9.  <https://reasonmachines.com/guides/best-coding-agents>
10. <https://retrobench.ai/>
11. By optimizing your Codex prompt caching, your total budget can go, <https://www.reddit.com/r/codex/comments/1vv555a/by_optimizing_your_codex_prompt_caching_your/>
12. <https://www.geeky-gadgets.com/google-antigravity-new-ai-models/>
13. What Is Antigravity Orchestrator? Neon, Carbon and Hydrogen, <https://ahmetbalaman.com/en/blog/what-is-antigravity-orchestrator-carbon-hydrogen-en/>
14. Choose a model | Google Antigravity Docs, <https://antigravity.google/docs/models/>
15. Claude Models: Opus, Sonnet, Haiku, Fable | Kevin Welter, <https://kevinwelter.com/en/blog/claude-modelle>
16. Benchmarking LLM Interprocedural Reasoning in Binary Programs, <https://arxiv.org/html/2610.37871v1>
17. OpenCode Go vs Zen (2026): Pricing, Limits and Free Models, <https://replicas.dev/resources/opencode-go-vs-zen>
18. OpenCode Developer Guide: The Open Source AI Coding Agent, <https://www.developersdigest.tech/blog/opencode-developer-guide-2026>
19. OpenCode Tutorial (Nov 2026): How to Use OpenCode 2 | NxCode, <https://www.nxcode.io/resources/news/opencode-tutorial-2026>
20. Docs: project_doc_max_bytes documented as per-file on one page, <https://github.com/openai/codex/issues/36371>
21. <https://zenn.dev/suwash/articles/orca_20261003?locale=en>
22. Claude Code dangerously-skip-permissions Root Error Fix, <https://milanjovanovic.tech/blog/claude-code-dangerously-skip-permissions>
23. clone a prepared tree into a new worktree instead of installing it, <https://github.com/stablyai/orca/issues/13709>
24. GitHub - ayrtondenner/ReverseApoc: Byte-matching decompilation, <https://github.com/ayrtondenner/ReverseApoc>
25. Claude Code vs OpenCode (2026): Which Coding Agent to Use, <https://contextbolt.com/blog/claude-code-vs-opencode/>
26. Migrating from Gemini CLI - Google Antigravity, <https://antigravity.google/docs/cli/gcli-migration/>
27. Antigravity CLI: a practical guide to Google's agy - AgentVera, <https://agentvera.dev/en/blog/how-to-use-antigravity-cli/>
28. OpenCode vs Claude Code: model choice, privacy and cost - Aventail, <https://aventail.co.uk/guides/opencode-vs-claude-code>
29. ruleofrose-decomp/matching/compiler_id/README.md at main, <https://github.com/notmanrivera/ruleofrose-decomp/blob/main/matching/compiler_id/README.md>
30. <https://note.com/tfcxzaqwerds/n/nb2c3e7050236?hl=en>
31. CLAUDE.md - notmanrivera/ruleofrose-decomp · GitHub, <https://github.com/notmanrivera/ruleofrose-decomp/blob/main/CLAUDE.md>
32. Why a Byte-Matching Decompilation Can Still Be Wrong, <https://www.retroreversing.com/byte-matching-decompilation-accuracy>
33. conor-sometimes/bokura-no-kazoku-decomp - GitHub, <https://github.com/conor-sometimes/bokura-no-kazoku-decomp>
34. Matching decompilation of the Gran Turismo 4 (PS2 ... - GitHub, <https://github.com/gustavocanepa/gt4-decomp>
35. README.md - InusualZ/mhtri-decomp - GitHub, <https://github.com/InusualZ/mhtri-decomp/blob/main/README.md>
36. LinuxJessi/decomp-compat-kit: PS2 matching-decompilation toolkit, <https://github.com/LinuxJessi/decomp-compat-kit>
37. gustavocanepa/tt-decomp: Matching decompilation of Tourist Trophy, <https://github.com/gustavocanepa/tt-decomp>
38. CONTRIBUTING.md - gustavocanepa/gt4-decomp · GitHub, <https://github.com/gustavocanepa/gt4-decomp/blob/master/CONTRIBUTING.md>
39. sotc-decomp/CLAUDE.md at main - GitHub, <https://github.com/TheRealestNwah/sotc-decomp/blob/main/CLAUDE.md>
40. decompdecomp/docs/GUIDE.md at main - GitHub, <https://github.com/n-delic/decompdecomp/blob/main/docs/GUIDE.md>
41. <https://macabeus.medium.com/starting-a-decompilation-project-from-zero-claude-code-and-51-of-a-2001-gba-game-a9a75a4c1487>
42. GitHub - simonlindholm/decomp-permuter, <https://github.com/simonlindholm/decomp-permuter>
43. Codex Usage Limits and Pricing in 2026: Pro 100, Pro 200, Pro 500, <https://www.developersdigest.tech/blog/codex-usage-limits-pricing-2026>
44. MCP | Google Antigravity Docs, <https://antigravity.google/docs/mcp/>
45. OpenCode vs Claude Code: models, providers and pricing - Cubic.dev, <https://www.cubic.dev/blog/opencode-vs-claude-code>
46. bethington/ghidra-mcp: Ghidra MCP Server — 200+ MCP tools for AI, <https://github.com/bethington/ghidra-mcp>
47. AI-Assisted Decompilation for Retro Games, <https://www.retroreversing.com/ai-assisted-decompilation>
48. <https://plotly.com/blog/gemini-4-neon-vs-carbon-vs-hydrogen/>
49. OpenCode Go: Limits, Models and How to Run It in the Cloud, <https://atomicbot.ai/blog/opencode-go>
50. GPT-6.2 Sol vs GPT-6.2 Astra: $2 vs $8 Pricing & Guide - QCode.cc, <https://qcode.cc/en/gpt-6-2-sol-vs-gpt-6-2-astra>
51. Gemini 4 Carbon and Argon Prices Double on December 1 - Ofox, <https://ofox.ai/blog/gemini-4-carbon-argon-december-price-change/>
52. Pricing - Claude Platform Docs, <https://platform.claude.com/docs/en/about-claude/pricing>
53. Introducing Claude Opus 5.5 - Anthropic, <https://www.anthropic.com/claude-opus-5-5>
54. Google Doubles Gemini 4 API Prices From December First - n8n Lab, <https://n8nlab.io/news/google-gemini-api-price-doubling>
55. GPT-6.2 Astra and Sol: what changed and what it costs | Zeniteq, <https://www.zeniteq.com/editorial/deep-dives/gpt-6-2-astra-and-sol-what-changed-and-what-it-costs-kzd3u0>
56. Codex Usage Limits by Plan (2026): 5-Hour, Weekly, Reset, <https://www.betterclaw.io/blog/chatgpt-codex-shared-usage-limit>
57. GPT-6.2 Astra vs GPT-6.2 Sol: Price, Speed & Fit - ToolColumn, <https://www.toolcolumn.com/learn/gpt-6-2-astra-vs-gpt-6-2-sol>
58. Kimi K3.1 Pro an Open-Weight 2.8-Trillion-Parameter Model - Medium, <https://medium.com/@leucopsis/kimi-k3-1-pro-an-open-weight-2-8-trillion-parameter-model-bae4e67ad5bd>
59. OpenCode Go 定价、请求数与性价比测算（2026-11-30）, <https://wiki.wenyinos.com/model-intel/opencode-go-pricing-comparison/>
60. Go | OpenCode Console, <https://opencode.ai/console/go>
61. Every Model per Million Tokens, Gemini 4 Doubling on 1 December, <https://fastero.com/blog/gemini-api-pricing>
62. Claude Haiku 5.5 - Claude Platform Docs, <https://platform.claude.com/docs/en/models/haiku-5-5/overview>
63. Chinese Coding Model Prices Nov 2026: GLM, Kimi, DeepSeek, <https://qcode.cc/en/chinese-coding-models-price-comparison-2026-11>
64. Google is back in AI game with Gemini 4 Neon, Elon Musk calls it impressive, <https://www.indiatoday.in/technology/news/story/sundar-pichai-gemini-4-neon-sees-massive-demand-elon-musk-says-impressive-work-3046566-2026-11-25>
65. AI Models Compared, November 2026: Claude Fable 5.2, Opus 5.5, <https://www.grandlinux.com/en/blogs/ai-models-comparison-november-2569.html>
66. Qué modelo de Claude usar: Fable, Opus, Sonnet o Haiku, <https://noticias.ai/que-modelo-claude-usar-fable-opus-sonnet-haiku-guia-anthropic/>
67. Kimi K3.1 Pro vs Qwen4-Max: Price, Benchmarks and Specs, <https://vandatateam.com/ai-model-benchmarks/compare/kimi-k3-1-pro-vs-qwen4-max>
68. Kimi K3.1 Pro vs GLM 5.3 Prime - AI Model Comparison | OpenRouter, <https://openrouter.ai/compare/moonshotai/kimi-k3.1-pro/z-ai/glm-5.3-prime>
69. Qwen4-Max: benchmarks, pricing, open weights, API, <https://cheapestinference.com/blog/qwen4-max/>
70. How to Run Codex, Claude Code, and OpenCode Side by ... - Apidog, <https://apidog.com/blog/orca-parallel-ai-agents/>
71. <https://note.com/cozy_auklet6005/n/n0fad387d4aac?hl=en>
72. Claude Code weekly limit (Oct 2026): Fable has its own cap, <https://qcode.cc/en/claude-code-weekly-limit-october-2026>
73. Claude Code promptCacheTtl Setting Explained (2026), <https://www.getclaudeskills.com/blog/claude-code-prompt-cache-ttl-settings>
74. LSP do not work with clangd (c++) · Issue #22624 - GitHub, <https://github.com/anomalyco/opencode/issues/22624>
75. [Request] Looking for Rule of Rose demo/preview discs - Reddit, <https://www.reddit.com/r/decomps/comments/1y3ej4z/request_looking_for_rule_of_rose_demopreview/>
76. What's new in Gemini 4 Neon - Google AI Studio, <https://aistudio.google.com/docs/whats-new-gemini-4-neon>
77. Why Claude Has a Five-Hour Session Limit (And a Weekly Cap), <https://explainx.ai/blog/claude-four-hour-five-hour-session-limit-weekly-cap-explained-november-2026>
78. Claude Code Pricing and Limits with the Pro Plan (2026), <https://reasonmachines.com/guides/claude-code-pricing>
79. [Bug] Severe Weekly Gemini Quota Drain After Nov 26 Update (57, <https://discuss.ai.google.dev/t/bug-severe-weekly-gemini-quota-drain-after-nov-26-update-57-lost-in-2-days-on-google-ai-pro/206770>
80. <https://antigravity.google/docs/plans/>
81. Antigravity CLI: custom agents (--agent) use 4x the Gemini quota of, <https://discuss.ai.google.dev/t/antigravity-cli-custom-agents-agent-use-4x-the-gemini-quota-of-the-default-agent-reproduced-on-1-5-18/206231>
82. CLI AI credits - Google Antigravity, <https://antigravity.google/docs/cli/credits/>
83. Antigravity Swarm: How to Use Gemini 4 Neon with /swarm - Apidog, <https://apidog.com/blog/gemini-4-neon-antigravity-swarm/>
84. Codex Usage Limits: 5-Hour Window, Weekly Cap & Plans (2026), <https://extraheadroom.com/codex-usage-limits>
85. How Codex prompt caching behaves when you change settings, <https://zentrik.ai/blog/cache-is-part-of-the-context>
86. Codex Cache Hit Rate (≈96% Median): TTL & Why It Misses - Wokey, <https://wokey.ai/codex-cache>
87. Codex Latest Quota Check - Plus/Pro/Business 5-Hour Limit In, <https://gptprozh.com/en/notes/codex_usage_limits>
88. ChatGPT Business models and limits | OpenAI Help Center, <https://help.openai.com/en/articles/12003714-chatgpt-business-models-and-limits>
89. OpenCode Go (2026): Price, Models and Limits, <https://antigravityskills.com/docs/opencode-go>
90. GitHub - s-berdia/Opencode_router: Early-development automatic, <https://github.com/s-berdia/Opencode_router>
91. Prompt Caching: How It Works, Provider Pricing, Cache-Aware, <https://www.morphllm.com/prompt-caching>
92. Orca, Pi, and OpenCode: Open-Source Agentic Tools and ... - Medium, <https://medium.com/@gwrx2005/orca-pi-and-opencode-open-source-agentic-tools-and-the-changing-practice-of-software-development-e2a208d898ef>
93. orca.yaml setup and archive hooks are read from different checkouts, <https://github.com/stablyai/orca/issues/26257>
94. Orca: ejecuta Claude Code y Codex en paralelo (gratis), <https://www.webreactiva.com/blog/orca>
95. Project setup startup policy - CodeRabbit, <https://app.coderabbit.ai/change-stack/stablyai/orca/pull/17124>
96. Orca: Development Environment for Parallel Coding Agents, <https://innfactory.ai/en/ai-harness/orca/>
97. [Bug]: orca-opencode-status.js hook is incompatible with ... - GitHub, <https://github.com/stablyai/orca/issues/22234>
98. <https://github.com/stablyai/orca/issues/21541>
99. orca-cli | Biblioteca de Claude Skills y Agent Skills, <https://mcpservers.org/es/agent-skills/stablyai/orca-cli>
100. Orca: run parallel coding agents in Git worktrees - iThub Directory, <https://www.ithub.directory/ai-coding-assistants/orca>
101. Prompt Caching Compared (Nov 2026): Claude vs GPT vs DeepSeek, <https://qcode.cc/en/prompt-caching-claude-gpt-deepseek-compared>
102. Permission-mode system prompt instructs the model to edit files via, <https://github.com/anthropics/claude-code/issues/89251>
103. PreToolUse hooks returning exit 2 + deny JSON do not block tool, <https://github.com/anthropics/claude-code/issues/43407>
104. Codex hooks: events, hooks.json and exit code 127 - Zest, <https://meetzest.com/for/codex-hooks/>
105. Hooks Management (Grade A) - Claude Skill - Skills Directory, <https://www.skillsdirectory.com/skills/codealive-ai-hooks-management>
106. Codex Hooks: PermissionRequest, PreToolUse, Stop - Pushary, <https://pushary.com/codex-hooks>
107. Do Antigravity IDE / 2.0 actually execute plugin hooks (PreToolUse, <https://discuss.ai.google.dev/t/do-antigravity-ide-2-0-actually-execute-plugin-hooks-pretooluse-posttooluse-or-is-that-cli-only-right-now/176814>
108. Hooks - Gemini API - Google AI Studio, <https://aistudio.google.com/docs/agent-hooks>
109. A Developer's Guide to Agent Hooks in Antigravity CLI - Medium, <https://medium.com/google-cloud/a-developers-guide-to-agent-hooks-in-antigravity-cli-4c1440febd11>
110. Antigravity PreToolUse status hook (antigravity-hook.cmd) emits, <https://github.com/stablyai/orca/issues/42116>
111. <https://antigravity.google/docs/permissions/>
112. OpenCode V2 responds but a tool is denied - Retrivium, <https://retrivium.ai/journal/opencode-v2-tool-permission-denied/>
113. Big Pickle rogue · Issue #64695 · anomalyco/opencode - GitHub, <https://github.com/anomalyco/opencode/issues/64695>
114. OpenCode custom provider: connect Hivenet Router, <https://www.hivenet.com/post/opencode-hivenet-router>
115. [BUG] Free models fail when `shell` or `read` permissions are denied, <https://github.com/anomalyco/opencode/issues/51241>
116. <https://www.oflight.co.jp/en/columns/orca-agent-development-environment-parallel-worktrees-2026>