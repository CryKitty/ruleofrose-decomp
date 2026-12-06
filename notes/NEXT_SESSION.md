# Próxima sesión del coordinador

Reescrito el 2026-11-23 (tarde), a 40.33 %; puesto al día el 29 nov a 47.19 %. Las versiones anteriores
(12 al 15 de noviembre) están en el historial de git; lo que seguía vigente
de ellas está aquí. Léelo después de `CLAUDE.md`, `notes/PROJECT_STATE.md`
(sobre todo el último «Estado») y `docs/DECOMPILING.md`.

## Al abrir

**Piloto automático (6 dic).** Tras un reinicio basta `sh tools/orca/resume.sh
--start` (Docker, servidor de compilación, terminales, bucles y `tick.py`).
`tick.py` mantiene vivos el panel (http://127.0.0.1:8765), el bucle de
cabeceras de Neon (`tools/orca/header_loop.sh fable`: fusiona, cierra la tarea
de `build/workers/fable-tasks.tsv`, manda la siguiente o crea una con el
archivo de más desplazamientos crudos) y el de deuda de OpenCode
(`debt_loop.sh`); Codex sigue en su bucle de mw/i3d. Hydrogen en pausa (sus
tareas pasaron a Neon el 2 dic). Si una terminal de agente desaparece (un
reinicio las cierra), `orca agent launch --agent <codex|opencode|antigravity>
--worktree path:<wt> --surface terminal` y `resume.sh` la vuelve a encontrar.

**6 dic, al volver (51,81 % juego, 11,55 % middleware).** Fusionados a mano
con `merge_worker`: Codex (2 funciones de mw/i3d) y G28 de Neon
(`mag/magscenefocus`, 51,55 -> 51,81 %); los dos verificaron, incluidos todos
los archivos que incluyen `magscene.h`. Restos del permutador en
`ror-wt-sektor` descartados; Sektor sin relanzar hasta decidir `PERM_IGNORE`.
El fallo interno de ee-gcc al nombrar campos de `MagScene` (`task/tsk_scene`)
está en `notes/TECH_DEBT.md`. pr-merge sigue sin subir a origin/main.

**1 dic, tarde (sistema multiagente, tras `notes/research/external-2026-12-01-gemini-multiagent.md`).**
Nuevo: `AGENTS.md` (contrato corto para Codex/Antigravity/OpenCode);
`tools/attempt.py` (intento compacto: tope de 25, rechaza código repetido,
STOP tras 4 sin mejora y lo apunta en `build/workers/hard.tsv`);
`tools/hard.py` -> `notes/HARD.md`; `tools/impossible.py` ->
`config/impossible.tsv` + `notes/IMPOSSIBLE.md` (157 VU0, 161 COP0: backlog y
permutadores ya los saltan; 99 de las VU0 están en mw/i3d); Sektor
(`perm_official.py`) con modo C para mw/i3d, pesos según técnicas, filtro de
trampas, pines `PERM_GENERAL`, 4 min y pistas en `build/workers/sektor-leads.tsv`
(worktree `ror-wt-sektor`, log `perm-official.log`); panel web
`tools/orca/status.py` (http://127.0.0.1:8765, lo relanza `tick.py --loop 600`).
Hydrogen volvió el 1 dic ~20:00 (Antigravity avisa: Carbon y Argon ahora
cuentan en la cuota general). Codex en su bucle de mw/i3d, esperando su
renovación de las 23:03.

**Pausa del 30 nov, 23:15, a 49.76 % del juego y 6.14 % del middleware.**
Codex agotó su cuota de 5 h (y le queda ~15 % de la semanal, que se renueva
el 6 dic a las 13:49); Antigravity sigue sin cuota hasta el 6 dic. Todo
integrado; main limpio y sin subir desde 975a937b (push del 30 nov).

Hecho en la tarde del 30 nov: `mw/i3d` pasó de 108 a ~470 funciones (lotes
generados por forma: listas de 16 bytes; y Codex en ciclo con
`--file mw/i3d --max 80`); `configure.py` alinea a 8 el final del .text de
los archivos de gcc 3.2; `send_brief.sh` reenvía Enter si el brief queda
como borrador; `merge_worker` cuenta bytes de todo el código (middleware
incluido); objdiff (`tools/objdiff_report.sh`, `report.json`; decomp.dev ya
no admite proyectos nuevos); parches del port de Mac (dogactor PC, formato
RPK); R33 (`symbols/inferred_names.tsv`, 142 nombres deducidos);
`docs/briefs/files/mw/i3d.txt` (nota y técnicas para los lotes de i3d).

Para retomar Codex en i3d: quitar la pausa en `codex.env` y `nohup sh
tools/orca/next_batch.sh codex --file mw/i3d --max 80 --names 10 --budget 500
--tries 8 --loop >> build/workers/codex-loop.log 2>&1 &` (vaciar antes
`DROPPED` si contiene mw/i3d).

Al reanudar:

1. Docker, `sh tools/orca/resume.sh`, `tools/match.py --server start` (la
   imagen `ror-build` ya trae ee-gcc 3.2; un servidor de compilación
   arrancado antes de reconstruirla no lo tiene: reiniciarlo).
2. **Antigravity sin cuota hasta ~6 dic, 10:30**: todos los modelos Gemini
   (Hydrogen, Neon, Argon, Flash) dicen "Resets in ~144h". `gemini.env` y
   `fable.env` en `paused`. Al volver: Hydrogen con
   `nohup sh tools/orca/next_batch.sh gemini --loop --max 200 --names 4
   --budget 600 --avoid mcd/mcdman,unk/TskEnemyMove,unk/0018BD94,unk/TskMsgMan,unk/001FD424,mw/i3d
   >> build/workers/gemini-loop.log 2>&1 &`; Neon con G19 (cabecera de
   `game/gamman`, brief listo en `build/workers/fable-brief-header-*`).
3. Codex (GPT-6.2-Sol high) en `paused`; quitar la pausa en `codex.env` y
   darle cabeceras (`config/rules_check.tsv`: gamman, MnuPBook, MnuDiary,
   mnuSelectLanguage...) o casi resueltas (`make_brief.py near`). Astra
   solo para casi resueltas difíciles.
4. Smoke: segunda ronda interrumpida al empezar: `nohup
   tools/.venv/Scripts/python.exe tools/cpp_perm_queue.py --retry --minutes 20
   --max-off 12 --avoid mw/i3d >> build/workers/cpp-perm.log 2>&1 &` (ahora
   aplica también lo que match.py confirma aunque su puntuación sea 1-3).
5. Pestaña de barras, despertador (`tick.py --loop 600`) e informe de media
   hora como antes.

Hecho el 30 nov: el motor `mw/i3d` compila como C con ee-gcc 3.2 -O2
(`configure.py` FILE_TOOLCHAIN: compila a ensamblador y ensambla con el de
2.96), 108 funciones; donantes nuevos (Uo, Driver, Chicken Little, Ka 2,
Arc EoD, Fatal Frame 2, FSW/TOCA vía `.sndata`); herramientas
`ctxcard.py`, `sinit.py`, `seqdis.py` (scripts de eventos, R32);
cabeceras de Codex (mnuBase, Eff0, rxmpeg, sysnowloading, 001A6830,
TskMsgMan): 991 -> 587 desplazamientos, 2989 -> 2339 alias.

Siguiente en `i3d`: los grupos de accesores que quedan (otras formas,
`func_0022B370`/`B488` con otra base) y las funciones grandes, ahora con el
compilador correcto. BLOOD+ (`disc/bloodplus/`) comparte el 97 % del motor.

## Trabajo para el coordinador, de más a menos útil

1. **Decompilar la librería RX (`rx/`, 25 archivos, 0 %).** Ya tiene sus
   límites y nombres originales (R24 + la versión de depuración de Arc the
   Lad de 2002: `rxsnd.c`, `sndse.c`, `rxfile.c`...) y 580 funciones con
   nombre. Primero averiguar sus opciones de compilador
   (`tools/flag_sweep.py` en un archivo pequeño, como `rx/rxgsvs`): puede
   no ser `-Os` como el juego. Para el port, su API es la frontera: se
   puede reimplementar en nativo sin decompilar el driver IOP.
2. **Tipos de la librería RX (R25).** Del `.mdebug` (stabs) de
   `disc/arc_koga/DATAIMG_KOGA_MAIN.ELF`: structs y prototipos para las
   cabeceras de `rx/`. Solo derivar nombres/tipos; nada de su código.
3. **Donantes: búsqueda cerrada para la librería RX** (R26,
   `notes/research/R26-rx-donors.md`): diez discos revisados; solo
   PoPoLoCrois y el CD de 2002 escondido en Arc the Lad tienen símbolos.
   Para el código propio del juego no hay donante. Si llega un disco nuevo:
   `tools/disc_scan.py --deep <imagen>`.
4. **Pagar deuda de legibilidad** (2,385 desplazamientos): casi todos están
   en funciones con `int arg0` (borradores de m2c), así que antes hay que
   saber la clase (trabajo de las G); `tools/retype.py` hace lo mecánico
   después. Sin tocar los archivos reservados.
5. **Smoke tras R28:** si sigue sin cerrar, `--resume` en los parciales
   (MnuDiary vfunc_05, func_00198CA8, renderPreMain) y una herramienta
   pequeña que pruebe pines `PS2_REG` y declaraciones de funciones
   llamadas (`void`/`throw()`), que es lo que piden los casi atascados.
6. **Intentos cercanos de `unk/MnuDiary`**: `vfunc_05` (Smoke llegó a
   puntuación 4, `build/cpp_perm/MnuDiary__vfunc_05/`), `func_0019AFB0`,
   `func_0019BD6C`, `func_0019B384` (tamaño exacto, registros). Quedan 18
   funciones en asm, varias grandes (`func_0019E474`, 5.7 KB).

## Herramientas propias para después (inspiradas en RosePan, 30 nov)

RosePan (`wagrenier/RosePan`, sin licencia: solo ideas, nada de su código;
`notes/research/external-2026-11-30-rosepan-ror-ar.md`) tiene herramientas
que conviene rehacer a nuestra manera cuando lleguemos a su parte. Las de
decompilación (familias de `i3d`, tarjeta de contexto, inicializadores
estáticos, scripts de secuencia) se hacen ya; estas tres quedan para el port:

5. **Desensamblador de microcódigo VU** (idea de su `vudis.py`): sigue los
   códigos VIF MPG de una imagen de microprograma en el ELF e imprime las
   instrucciones superior | inferior hasta el bit [E]. Para reimplementar el
   dibujo de `i3d` en PC/Vita (la imagen VU0 de i3d está cerca de 0x2949F0).
6. **Lector de módulos IOP** (idea de `iop.py`/`iopdec.py`): los `.irx` e
   `IOPRP*.IMG` del disco (nombre, versión, imports por librería) y el
   controlador de sonido `RXSNDDRV`, para reimplementar el sonido RX.
7. **Volcado de tablas a C++ y TIM2 a PNG** (ideas de `datadump.py`,
   `tm2png.py`): tablas `.data`/`.rodata` como inicializadores de C++ host
   (punteros como símbolos) y texturas TIM2 para comparar pantallas.

## Pendientes antiguos que siguen vigentes

- `magscene.h` tiene su propio `MagLifePC` falso (0xE0 bytes, sin vtable)
  para `MagScene::m_pc` (+0x2ADC0); el real mide 0x220: unificarlo con
  `maglifepc.h` y rehacer el relleno de `MagScene` hasta +0x2BD20.
- El `.rodata` de `mag/maglifetest` (0x2ED3C8) empieza con los nombres RTTI
  que cierra `mag/maglifewindow` («10MagLifePos», «13MagLifeWindow»...): el
  límite está mal puesto, como estaba el de `maglifepc`.
- El constructor `func_0011A888` puede escribirse como constructor real de
  `MagLifeControlChara`.
- Un `context.c` con structs planos para que m2c escriba `this->m_x` en sus
  borradores (encaja con la regla de tipos).
- `merge_worker.sh`: integrar por archivo, para que uno malo no frene los
  demás.
- De sm64: una compilación NON_MATCHING enlazada que arranque en un
  emulador (el enlazado debe aceptar funciones de otro tamaño).
