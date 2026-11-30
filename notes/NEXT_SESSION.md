# Próxima sesión del coordinador

Reescrito el 2026-11-23 (tarde), a 40.33 %; puesto al día el 29 nov a 47.19 %. Las versiones anteriores
(12 al 15 de noviembre) están en el historial de git; lo que seguía vigente
de ellas está aquí. Léelo después de `CLAUDE.md`, `notes/PROJECT_STATE.md`
(sobre todo el último «Estado») y `docs/DECOMPILING.md`.

## Al abrir

Puesto al día el 29 nov (tarde), a 47.19 %. Tras un reinicio del PC:

1. Docker, `sh tools/orca/resume.sh` (comprueba candado, build, servidor de
   compilación y terminales), `tools/match.py --server start`.
2. Terminales de agentes: si no existen, `orca agent launch --agent
   antigravity|codex --worktree "path:<ruta ABSOLUTA>" --surface terminal
   --json` (con ruta relativa falla) y guardar el `HANDLE` en `<name>.env`;
   `sh tools/orca/switch_model.sh <name> "<modelo>" high`.
3. Pestaña «Progreso workers»: `orca terminal create --title "Progreso
   workers" --command 'tools\.venv\Scripts\python.exe tools\orca\bars.py
   --watch 20' --focus` (la última línea dice «actualizado HH:MM:SS»).
4. Despertador: `nohup tools/.venv/Scripts/python.exe tools/orca/tick.py
   --loop 600 >> build/workers/tick.out 2>&1 &` (reanuda ciclos parados por
   cuota, avisa a Neon/Codex tras su reinicio, lanza `nightly_check.sh` a
   las 3:00).
5. Hydrogen (gemini): `nohup sh tools/orca/next_batch.sh gemini --loop --max
   120 --names 6 --budget 400 --avoid
   mcd/mcdman,unk/TskEnemyMove,unk/0018BD94,unk/TskMsgMan >>
   build/workers/gemini-loop.log 2>&1 &`. **Un solo modelo de Antigravity a
   la vez**: Hydrogen y Carbon comparten cuota (prueba del 29 nov).
6. Informe de media hora (cron `7,37 * * * *`), con `tools/techniques.py
   --since "1 day ago"` y su sección «Only data alignment left».

Estado de tareas: G8 (mcdman, Neon), G10 (MnuRpk, Codex), G11, G13, G14
hechas; G9 (TskEnemyMove) con Neon a medias; G12 (TskMsgMan, segunda
pasada) pendiente. Codex pasa a GPT-6.2-Sol high (y prueba GPT-6.2-Astra en
casi difíciles) desde la ventana de las 19:00 del 29 nov.

Herramientas nuevas del 29 nov (revisión del sistema,
`notes/research/SYSTEM_REVIEW_2026-11-29.md`): `tools/verify_head.sh`
(comprobaciones de integración para commits a mano: úsalo siempre),
`tools/orca/task.sh` (barras de tareas), `tools/orca/tick.py`,
`tools/orca/make_brief.py` + `docs/briefs/` (briefs desde plantillas),
`docs/WORKER_CHEATSHEET.md` (lo que leen los workers), `tools/selftest.sh`,
`tools/nightly_check.sh`, `tools/docs_sync.py` (cifras del README antes de
un push), `match.py --diff` con resumen por bloques, `regalloc_triage.py`
con caché, `cpp_perm_queue.py` mide con match.py las salidas de Smoke de
puntuación 1-3 (`build/cpp_perm/leads.tsv`), `configure.py` alinea a 8 las
piezas `INCLUDE_RODATA` de dirección múltiplo de 8.

- Todo cambio que integre o haga el coordinador pasa `tools/verify_head.sh`
  (o `merge_worker.sh`), y se hace commit en el acto.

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
