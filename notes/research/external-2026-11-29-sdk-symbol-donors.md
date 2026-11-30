# Investigación externa 2 — Ejecutables PS2 con símbolos para nombrar SDK y middleware de Rule of Rose

**Fecha:** 29 de noviembre de 2026  
**Para:** Claude / Orca — proyecto de matching *Rule of Rose* (SLUS-21448)  
**Problema aportado:** aproximadamente 850 funciones de SDK y middleware sin nombre. Transferencia de símbolos por comparación de bytes con relocaciones enmascaradas.  
**Alcance legal:** sólo metadatos, catálogos técnicos y documentación de juegos/proyectos. **No se incluyen enlaces a ISOs, ROMs ni contenido comercial extraído.**  
**Método:** consulta de catálogos de debug/símbolos, páginas de demos, repositorios de descompilación y descripciones de prototipos. **No se dispuso de los ELF de los candidatos ni se leyó directamente su tabla de símbolos**.

## 0. Resumen ejecutivo

**Los cinco donantes a inspeccionar primero**, por su temporalidad y evidencia específica de símbolos, son:

1. **Suikoden Tactics USA `SLUS-21245`**, fecha del binario catalogada **2005-08-08**. Existe entrada explícita en un índice de archivos de símbolos PS2 (aprox. 7 MB); formato de símbolos y versión SDK **no verificados**. Útil para SDK/GCC 2005.
2. **Full Spectrum Warrior, demo de marzo de 2005 `SCED-53160`**: el inventario técnico afirma **19 690 nombres en `.sndata`**, SDK 3.0.0. Muy útil como experimento sobre formato de símbolos no estándar.
3. **Rumble Roses**, OPS2M demo 55 `SCED-52170` (enero 2005): **`.MAP` en disco**, SDK 3.0.1, según inventario que inspeccionó demos.
4. **Athens 2004**, OPS2M demo 56 `SCED-53122` (febrero 2005): **`.MAP` en disco**, SDK 3.0.0 según mismo inventario. **No confundir** con la demo japonesa `SCED-52491` ya descartada por el equipo.
5. **Driver: Parallel Lines (Driver 4)**, OPS2M demo 72 `SCED-54044` (mayo 2006): **`.MAP` dentro de `DRIVER4.IMG`**, SDK 3.0.0 según inventario.

[Fuente base de los demos: RetroReversing, «PS2 Demo Disks with Debug Symbols»](https://www.retroreversing.com/ps2-demos/).  
[Archivo de metadatos de símbolos: debugging.games — PlayStation 2](https://www.debugging.games/PlayStation%202).

**Aviso crítico:** `.MAP` puede contener solamente los símbolos del lanzador/ejecutable de demo o de una biblioteca parcial; `.sndata` no equivale por sí solo a `.symtab`/DWARF; un título de archivo de metadatos no certifica que su contenido nombre `libgraph`, `libdma` o `libmpeg`. Cada caso necesita auditoría local.

## 1. Escala de certeza usada

- **E1, verificado por un inventario que declara haber inspeccionado disco/ELF:** el sitio documenta `.MAP`, `.sndata`, `.mdebug`, DWARF o conteo específico. No es verificación independiente nuestra de los bytes.
- **E2, indexado con indicación de formato:** el archivo de metadatos está etiquetado `DWARF`, `MDEBUG`, `MAP`, etc.; falta comprobar los datos internos.
- **E3, indexado como un archivo de símbolos pero sin especificar formato:** hay un candidato verificable por título/serial/fecha, pero no se sabe qué símbolos reales contiene.
- **E4, sólo demo/prototipo existente:** **NO** consta que tenga símbolos; no presentarlo como donante confirmado.
- **Control del proyecto:** los ELF y comparaciones que ya comprobó Orca; no repetir la descarga/adquisición.

No se han inferido versiones SDK a partir del año de lanzamiento; cuando el catálogo no afirma una versión concreta, se indica **desconocida**.

## 2. Tabla principal, ordenada por utilidad prevista

| Orden | Juego / variante | Región / serial | Año / tipo | Símbolos (y grado) | SDK reportado | Archivo dentro del disco | Bibliotecas documentadas | Por qué interesa / fuente |
|---|---|---|---|---|---|---|---|---|
| 1 | **Suikoden Tactics** | USA `SLUS-21245` | binario fechado 2005-08-08; retail | **E3:** archivo de símbolos indexado, ~7 MB; **formato sin verificar** | desconocido | **no documentado**; buscar `SLUS_212.45`, `SYSTEM.CNF` | **no comprobadas** | Fuente de nombres Sony/GCC de 2005 sugerida por Reddit, [catálogo](https://www.debugging.games/PlayStation%202) |
| 2 | **Full Spectrum Warrior**, OPS2M demo 57 | EUR disco `SCED-53160` | marzo 2005, demo | **E1:** 19 690 símbolos reportados en `.sndata` | **3.0.0**, catálogo | nombre del ELF por inspeccionar; localizar sección/cadena `.sndata` | no enumeradas por fuente | [RetroReversing demos](https://www.retroreversing.com/ps2-demos/) |
| 3 | **Rumble Roses**, OPS2M demo 55 | EUR disco `SCED-52170` | enero 2005, demo | **E1:** `.MAP` reportado | **3.0.1**, catálogo | mapa exacto por localizar, no inventarlo | no enumeradas | [RetroReversing demos](https://www.retroreversing.com/ps2-demos/) |
| 4 | **Athens 2004**, OPS2M demo 56 | EUR disco `SCED-53122` | febrero 2005, demo | **E1:** `.MAP` reportado | **3.0.0**, catálogo | mapa exacto por localizar | no enumeradas | [RetroReversing demos](https://www.retroreversing.com/ps2-demos/) |
| 5 | **Driver: Parallel Lines**, OPS2M demo 72 | EUR disco `SCED-54044` | mayo 2006, demo | **E1:** `.MAP` en `DRIVER4.IMG` | **3.0.0**, catálogo | `DRIVER4.IMG` **contenedor**, ruta de mapa interna pendiente | no enumeradas | [RetroReversing demos](https://www.retroreversing.com/ps2-demos/) |
| 6 | **Sakura Taisen 3: Paris wa Moeteiru ka**, primera tirada | JP `SLPM-65900` | binario 2005-01-12; retail edición inicial | **E2:** indexado explícitamente **DWARF** | desconocido | ejecutable ELF no documentado por índice; verificar `SYSTEM.CNF` | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202), [serial](https://serialstation.com/games/73c355a4-d2e2-4cd1-9be5-01e91f824349) |
| 7 | **Front Mission Online**, beta | JP `SLPM-68514` | 2004/05, beta | **E2:** indexado **DWARF**, 2004-09-18 | desconocido | no documentado; comprobar binario principal y otros ELFs | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202), [PCSX2](https://wiki.pcsx2.net/Front_Mission_Online) |
| 8 | **Steamboy**, retail | JP `SLPS-25502` | 2005, retail | **E2:** indexado **DWARF**, fecha de binario 2005-04-24 | desconocido | no documentado | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202), [ficha serial](https://psxdatacenter.com/psx2/games2/SLPS-25502.html) |
| 9 | **Steamboy**, taikenban | JP `SLPM-60265` | 2005, demo | **E2:** indexado **DWARF**, fecha de binario 2005-03-31 | desconocido | no documentado | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202), [PCSX2 demos](https://wiki.pcsx2.net/Complete_List_of_Demos_and_Tool_Discs) |
| 10 | **Front Mission 4**, demo de Square Enix Sampler Vol. Two | USA `SLUS-29098` | 2004, demo | **E2:** indexado **DWARF**, binario 2004-03-10 | desconocido | no documentado | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202), [PCSX2 demos](https://wiki.pcsx2.net/Complete_List_of_Demos_and_Tool_Discs) |
| 11 | **Rakugaki Oukoku 2 / Graffiti Kingdom**, Dengeki PS2 D72 | JP juego `SLPM-65637`; **serial del disco D72 por verificar** | 2004, demo en disco revista | **E2:** indexado `MAP` | desconocido | `.MAP`, ruta por verificar | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202), [juego](https://psxdatacenter.com/psx2/games2/SLPM-65637.html) |
| 12 | **Meiwaku Seijin Panic Maker**, Dengeki PS2 D72 | JP juego `SLPM-65642`; **serial del disco D72 por verificar** | 2004/05, demo | **E2:** indexado `SNDATA` | desconocido | sección/archivo `.sndata` por verificar | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202) |
| 13 | **WWE SmackDown! vs. Raw 2006** | USA `SLUS-21286` | 2005, retail | **E3:** archivos de símbolos indexados para builds 2005-07-22 y 23, **formato no indicado** | desconocido | no documentado | no enumeradas | [Catálogo debugging.games](https://www.debugging.games/PlayStation%202) |
| 14 | **007: Nightfire** | USA `SLUS-20579` | 2002, retail | **E1/E2:** `ACTION.ELF` reportado sin strip, con miles de funciones; SDK anterior | **2.4.3**, catálogo | **`ACTION.ELF`** (no confundir con `DRIVING.ELF`) | SDK genérico no enumerado | [RetroReversing unstripped](https://www.retroreversing.com/ps2-unstripped/), [análisis de motor](https://github.com/YodaMMM/NightfirePort) |
| 15 | **The Mark of Kri**, OPS2M demo 31 | EUR disco `SCED-51529` | marzo 2003, demo | **E1:** 7 387 símbolos **y `.MAP`** | **2.5.4**, catálogo | mapa exacto por localizar | no enumeradas | [RetroReversing demos](https://www.retroreversing.com/ps2-demos/) |
| C1 | **PoPoLoCrois: Tsuki no Okite no Bouken** | JP `SCPS-15063` | binario 2004-02-19, retail | **control del proyecto:** DWARF1 y 35 122 entradas en `.symtab`, `mwcats`, 313 nombres RX ya recuperados según Orca | desconocido | `SCPS_150.63` según proyecto | **RX confirmado por matching del proyecto** | [RetroReversing unstripped](https://www.retroreversing.com/ps2-unstripped/); no gastar otra campaña de búsqueda en lo ya medido |
| C2 | **Arc the Lad: Twilight of the Spirits**, build temprano | JP/USA, **serial del build específico no verificado** | 2002-08-22, prototipo | **control del proyecto:** build usado para transferencia; inspeccionar si quedan nombres nuevos | desconocido | no documentado aquí | RX según proyecto | [Hidden Palace, inventario PS2](https://hiddenpalace.org/Prototypes_by_system/PlayStation_2) |
| V1 | **Saru Get You! Million Monkeys**, demo | JP `PCPX-98041` | 2006, taikenban | **E4 / NO CONFIRMADO**: existencia del demo, **no existe aquí prueba pública de `.symtab`**; en una investigación anterior del proyecto se consideró sin símbolos | desconocido | `SYSTEM.CNF`/EE ELF por comprobar en otra revisión | i3d/RX no confirmados | [PCSX2](https://wiki.pcsx2.net/Ape_Escape%3A_Million_Monkeys), [Redump, metadatos](https://redump.info/) |
| V2 | **Ape Escape 3** | JP `SCPS-15096` y demo `PCPX-96657` | 2005, retail/demo | **E4**, no hay símbolos EE verificados | desconocido | no documentado | archivos de formato `.i3d` compartido con RoR; **código i3d idéntico no probado** | [ResHax](https://reshax.com/topic/406-ape-escape-3rule-of-rose-i3d-file/), [PCSX2](https://wiki.pcsx2.net/List_of_games) |
| V3 | **Rule of Rose**, prototipo 2006-07-19 | build de localización, serial por inspeccionar | 2006, prototipo | **E4**: existencia documentada, **sin prueba pública localizada sobre `.symtab`/`.MAP`** | desconocido | EE ELF por revisar | bibliotecas del propio juego | [Hidden Palace](https://hiddenpalace.org/Rule_of_Rose_%28Jul_19%2C_2006_prototype%29) |

**Cómo leer la columna «año»**: fechas exactas entre corchetes en archivos de análisis pueden ser de construcción del ejecutable, no de comercialización. `SCED-...` identifica el **disco recopilatorio**, no necesariamente el ELF interno del título. El nombre de `SYSTEM.CNF` determina el ELF de arranque y **no debe inferirse** de la etiqueta del disco.

### Bibliotecas efectivamente documentadas

**No encontré una enumeración fiable, por título, de qué versiones de `libgraph`, `libdma`, `libvu0`, `libpad`, `libmc`, `libcdvd`, `libsd`, `libmpeg`, `libipu`, SIF o libgcc enlaza cada candidato**. RetroReversing cataloga la versión de SDK para algunos *demos*, pero esa versión no prueba que cada biblioteca esté enlazada, mucho menos que coincidan los bytes. La única evidencia directa de RX compartido aquí procede de las comparaciones del propio proyecto con PoPoLoCrois.

Esto significa que la tabla es una **cola de inspección**, no una tabla de matches ya realizados.

## 3. Qué contienen los formatos: no confundir «nombres» con «relocaciones matching»

| Evidencia | Qué contiene generalmente | Qué NO garantiza |
|---|---|---|
| ELF `.symtab` + `.strtab` | función/dato, nombre, dirección, tamaño si registrado | tipos de parámetros, source path, coincidencia con RoR |
| `.mdebug` / ECOFF | símbolos/variables/tipos/líneas según presencia de tablas | que no esté parcialmente recortado; cargador capaz de resolverlo |
| DWARF `.debug`, `.line`, `.debug_info` | tipos, rutas, funciones, líneas según variante | que cada biblioteca está con símbolos o que la versión sea idéntica |
| `.MAP` externo | según linker: símbolos, direcciones, archivos, orden/objetos | que mapa corresponda exactamente al ELF de demo en disco |
| `.sndata` (SN Systems) | formato específico de la toolchain; el inventario reporta miles de símbolos | que sea una ELF `.symtab` estándar; se necesita parser propio/compatible |
| `.mwcats` (Metrowerks) | datos relacionados con herramientas CodeWarrior | que el SDK Sony de ese juego fuese compilado por CodeWarrior |
| cadenas `.gnu.linkonce` | información nominal parcial en nombres de sección | tabla de símbolos completa ni límites exactos de funciones |

Fuentes para estas distinciones: [RetroReversing unstripped](https://www.retroreversing.com/ps2-unstripped/), [RetroReversing demos](https://www.retroreversing.com/ps2-demos/), [PS2Recomp, ELF format](https://github.com/ran-j/PS2Recomp/wiki/PS2-ELF-Files).

## 4. Inventario de discos de demo 2003–2006 con evidencia inusualmente útil

| Disco | Contenido señalado | Valor y cautelas |
|---|---|---|
| `SCED-51529` OPS2M 31, marzo 2003 | *The Mark of Kri*: 7 387 símbolos y MAP; también *Grand Prix Challenge* 14 342 símbolos, SDK 2.5.4 | **Más antiguo que el rango óptimo**, pero buen control de parser/matching |
| `SCED-52170` OPS2M 55, enero 2005 | *Rumble Roses*: MAP; SDK 3.0.1 | **Pedir primero**; inspeccionar qué imagen ELF corresponde al mapa |
| `SCED-53122` OPS2M 56, febrero 2005 | *Athens 2004*: MAP; SDK 3.0.0 | **Pedir primero**, variante distinta de demos ya probadas |
| `SCED-53160` OPS2M 57, marzo 2005 | *Full Spectrum Warrior*: 19 690 símbolos en `.sndata`; SDK 3.0.0 | **Muy prioritario para extracción de SNData** |
| `SCED-53162` OPS2M 59, mayo 2005 | *Enthusia*: símbolos en nombres de segmentos | **Parcial**, no equivalente a debug completo |
| `SCED-53186` OPS2M 65, noviembre 2005 | *Need for Speed: Most Wanted*: algunos nombres de función/clase en formato inusual | SDK 2.8.0; quizás útil para libgcc pero desconocido |
| `SCED-54044` OPS2M 72, mayo 2006 | *Driver: Parallel Lines*: MAPs dentro de `DRIVER4.IMG` | **Muy prioritario por fecha y contenedor identificado** |
| disco de revista **Dengeki PS2 PlayStation D72** | *Graffiti Kingdom* demo: MAP; *Meiwaku Seijin Panic Maker*: SNDATA | **Serial del disco no comprobado**; no confundir con seriales del juego |

Fuente: [RetroReversing demos](https://www.retroreversing.com/ps2-demos/) y [índice de material de depuración PS2](https://www.debugging.games/PlayStation%202). La tabla de RetroReversing también especifica *TimeSplitters Future Perfect* (SDK 3.0.2, sólo algunas referencias de fuente) y *TOCA Race Driver 3* (SDK 3.0.2, pequeña `.sndata`): están por debajo de los ejemplos completos.

## 5. Prototipos documentados, pero sin verificación de símbolos

**Hidden Palace es una lista de existencia de builds, no un certificado de ELF sin strip.** Su [inventario de prototipos PS2](https://hiddenpalace.org/Prototypes_by_system/PlayStation_2) contiene, entre otros:

- *Rule of Rose*, 19 de julio de 2006 (la pregunta sobre `.symtab`, `.mdebug` o `.MAP` sigue abierta hasta leer ese ELF).
- *Arc the Lad: Twilight of the Spirits*, 22 de agosto de 2002, 24 de febrero y 1 de abril de 2003, 18 de noviembre de 2003: los builds deben tratarse por fecha y hash, no como una sola versión.
- *God Hand*, 20 de junio y 9 de agosto de 2006.
- *Shadow of the Colossus*, varias compilaciones de julio a diciembre de 2005.
- *Wild Arms: Alter Code F*, 13 de abril de 2005.
- *SMT III: Nocturne / Maniax*, prototipos 2002–2004.
- *Gran Turismo 4*, prototipos 2004–2006.
- *Jak 3* y *Jak X*, prototipos 2004–2005.

**No se confirmó la presencia de símbolos SDK 3.0.x en ninguno de esos prototipos por el solo hecho de aparecer en Hidden Palace.** Si el proyecto ya inspeccionó un build, se respeta su descarte sin reabrirlo por una etiqueta de año.

### Sly 2/3: advertencia contra un falso positivo

Un perfil público menciona poseer builds Sly 2/3 sin strip, pero un proyecto dedicado a Sly también solicita expresamente que le informen si alguien conoce un build Sly 2/3 con símbolos. **No he verificado los ELF; no catalogar un Sly 2/3 como «confirmado» basándose sólo en un perfil o comentario**. Fuentes: [perfil SlyCooperReloadCoded](https://github.com/SlyCooperReloadCoded) y [ProjectCane](https://github.com/theclub654/ProjectCane). Para Sly 1 existen referencias mejor documentadas, pero es anterior al SDK objetivo.

## 6. ¿Mismo middleware 3D / i3d que Rule of Rose?

- **Confirmado a nivel de formato:** la comunidad de ResHax/ZenHAX documenta archivos `.i3d` en *Ape Escape 3* y en *Rule of Rose*, y existen lectores de modelos. Fuente: [ResHax «Ape Escape 3/Rule of Rose .i3d file»](https://reshax.com/topic/406-ape-escape-3rule-of-rose-i3d-file/).
- **No confirmado a nivel binario:** que ambos ejecutables contengan el mismo paquete de funciones `i3d` de SCE Japón, ni que dichas funciones conserven las mismas direcciones, símbolos o cuerpos. El formato puede ser común aun con bibliotecas de distinta versión.
- **Sin donante nuevo validado:** para la biblioteca i3d, el primer objetivo es identificar firmas de funciones y cadenas/ABI en *Ape Escape 3*, no afirmar de antemano coincidencias exactas. El proyecto reporta que sus variantes inspeccionadas no entregaron símbolos.
- No localicé una publicación completa del código fuente matching del paquete `i3d` que se pudiera incorporar directamente.

## 7. Protocolo de cribado propuesto para `tools/donor_symbols.py`

### Fase A: inventariar sin importar nada

```
1. Obtener del disco propio la ruta del ELF usando SYSTEM.CNF, no adivinarlo.
2. Registrar title, disc serial, edition, file path, ELF SHA-256, ELF build date si aparece.
3. readelf -h -S -W /path/to/EE.ELF
4. readelf -s -W /path/to/EE.ELF    # solo si hay .symtab
5. Buscar .mdebug, .debug*, .line, .sndata, .mwcats y ficheros *.MAP/*.SYM.
6. Extraer lista ordenada de símbolos + origen (Elf|Map|SNData|DWARF) sin mezclarlos.
7. Consultar cadenas PsIIlib*, SDK_VERSION, rutas GCC/lib y llamadas SCE.
```

Para archivos contenedores como `DRIVER4.IMG`, examinar directorio interno o contenedor con herramientas adecuadas antes de suponer que contiene un ELF o mapa directo. Registrar tanto hash del contenedor como del archivo extraído.

### Fase B: coincidencia conservadora

El comparador debe aceptar nombres **sólo cuando haya una igualdad robusta de código y contexto**. Clasificaciones recomendadas:

- `EXACT_ALL_BYTES`: bytes idénticos, rangos validados, sin relocaciones desconocidas.
- `EXACT_RELOC_MASKED`: mismas instrucciones fuera de campos de relocación **confirmados**, destinos coherentes, longitud idéntica.
- `LIKELY_SDK_SAME_FAMILY`: similaridad estructural/firmas, **nombre provisional**, no integrado en símbolos de verdad.
- `UNKNOWN`: archivo/función no verificable; no transferir.

Controles imprescindibles: (a) 20 funciones Sony previamente conocidas con verdaderos positivos; (b) controles negativos del juego y de otras bibliotecas; (c) detección de funciones triviales idénticas de 1–3 instrucciones; (d) comparación de llamadas vecinas, cadenas, layout y módulos; (e) no transferir por nombre de sección solamente. Los SDK de 2.4, 2.5, 3.0.0, 3.0.1, 3.0.2 pueden compartir módulos, pero **una versión similar no es una equivalencia binaria**.

### Fase C: entregables para auditoría de Orca

TSV sugerido:

```text
donor_title\tdonor_serial\tdonor_variant\telf_sha256\telf_path\tsymbol_format\tlabel\tlabel_type\tsource_addr\tsize\tRoR_addr\tmatch_kind\tmasked_byte_count\tcallgraph_support\tconfidence\treview_status
```

**No insertar automáticamente resultados** en `ror_symbols.py` ni `sce_symbols.py` por una mera similitud de bytes en funciones muy cortas. Pedir revisión humana cuando existe ambigüedad de versiones, nombres duplicados o coincidencias por texto/datos.

## 8. Callejones sin salida y hallazgos negativos

| Suposición | Resultado de esta búsqueda | Decisión |
|---|---|---|
| «Todos los juegos de 2005 con SDK 3.0 tienen símbolos» | Falso: los inventarios dicen que fueron más raros que en SDK 2.x | No comprar por año/SDK solamente |
| «`.MAP` dentro de un disco prueba que el código de RoR coincida» | No: puede ser de otra demo, librería o binario | Validar nombre, build ID y direcciones |
| «`PCPX-98041` tiene `.symtab`» | No apareció prueba pública que lo establezca; demo sí documentada | No tratar como confirmado; ya revisado previamente según proyecto |
| «Ape Escape 3 tiene i3d, por tanto es el mismo binario» | Confirmado formato, no identidad del código | No asignar nombres por formato |
| «Todos los builds de Hidden Palace llevan símbolos» | No | Verificar cada ejecutable específico |
| «Sly 2/3 unstripped confirmado» | Fuentes públicas contradictorias/insuficientes | Dejar como rumor |
| «Suikoden Tactics tiene DWARF 1» | El catálogo indexa material de símbolos, pero **no especifica DWARF** | Primer chequeo ELF local |
| «`SLPM-65637` es el serial del disco Dengeki D72» | Corresponde al juego; **serial de portada del demo D72 desconocido** | No comprar usando ese serial como si fuera el recopilatorio |
| «Los 7 MB de Suikoden son 7 MB de `.symtab`» | Es el tamaño del paquete en el índice | No inferir tamaño ni número de funciones |

## 9. Orden de adquisición / inspección de archivos

**Sin comprar todavía:** preguntar a Orca cuáles candidatos ya están presentes en `disc/` o pueden revisarse desde discos propios; no repetir los descartados de la investigación R26.

1. `SLUS-21245` *Suikoden Tactics*: empezar por el ELF principal indicado en `SYSTEM.CNF`; `readelf -SW`, `.symtab/.mdebug/.debug`, y prueba de comparador SDK/GCC. **Primero** por su temporalidad y pista específica de 2005.
2. `SCED-53160` *Full Spectrum Warrior*, demo 57: localizar el ELF y la sección `.sndata`; **priorizar parser** en lugar de intentar interpretar como `.symtab`.
3. `SCED-52170` *Rumble Roses*, demo 55: buscar todos los `*.MAP` y correlacionar con el ejecutable concreto.
4. `SCED-53122` *Athens 2004*, demo 56: ídem; no reutilizar el descarte de una demo **distinta**.
5. `SCED-54044` *Driver: Parallel Lines*, demo 72: abrir **`DRIVER4.IMG`** y extraer lista `*.MAP`, luego correlación con ELF y SDK.
6. `SLPM-65900` *Sakura Taisen 3* y `SLPM-68514` *Front Mission Online* (beta): revisar DWARF si falla el bloque inicial de 2005.
7. `SLPS-25502` / `SLPM-60265` *Steamboy*: retail y demo diferenciados; pueden aportar símbolos complementarios.
8. `SLUS-29098` *Front Mission 4* (demo): DWARF documentado, SDK sin verificar.
9. Disco **Dengeki PlayStation D72**: localizar MAP/SNDATA de dos juegos; no confundir serial de título con disco revista.
10. Sólo después, evaluar prototipos de Hidden Palace o variantes no investigadas con un motivo concreto (SDK version, cadena i3d, módulos compartidos).

## 10. Referencias documentales verificadas

1. [RetroReversing — PS2 Games with Debug Symbols (Unstripped)](https://www.retroreversing.com/ps2-unstripped/). Inventario retail y explicación `.mdebug`.
2. [RetroReversing — PS2 Demo Disks with Debug Symbols](https://www.retroreversing.com/ps2-demos/). Lista de demos, SDK y clase de información de depuración; tablas de 2005/2006 particularmente útiles.
3. [debugging.games — PlayStation 2](https://www.debugging.games/PlayStation%202). Índice de materiales de símbolos: nombres con serial, fecha y, en ciertos casos, formato etiquetado. **Metadatos solamente**.
4. [PCSX2 — lista de demos y discos de herramientas](https://wiki.pcsx2.net/Complete_List_of_Demos_and_Tool_Discs). Confirmación de seriales de títulos y demos.
5. [Hidden Palace — prototipos PS2](https://hiddenpalace.org/Prototypes_by_system/PlayStation_2). Existencia de builds, no certifica símbolos.
6. [Hidden Palace — Rule of Rose, 19 de julio de 2006](https://hiddenpalace.org/Rule_of_Rose_%28Jul_19%2C_2006_prototype%29).
7. [ResHax — formatos i3d en Ape Escape 3 / Rule of Rose](https://reshax.com/topic/406-ape-escape-3rule-of-rose-i3d-file/).
8. [PS2Recomp — PS2 ELF Files](https://github.com/ran-j/PS2Recomp/wiki/PS2-ELF-Files).
9. [NightfirePort — investigación del ejecutable de Nightfire](https://github.com/YodaMMM/NightfirePort).
10. [Sly ProjectCane README](https://github.com/theclub654/ProjectCane), contraste negativo de Sly 2/3.

### Veredicto final

**No se ha recuperado ningún símbolo adicional directamente en esta investigación.** Se han identificado **cuatro demos con evidencia pública relevante del SDK 3.0.0–3.0.1**, varios ejecutables con DWARF explícitamente catalogado, y un procedimiento conservador para demostrar si aportan nombres nuevos. La prioridad no debe ser contar juegos encontrados, sino cuántos nombres **nuevos y aceptados por comparación binaria en RoR** aporta cada disco, diferenciando evidencia del SDK, del compilador GCC y del motor i3d.
