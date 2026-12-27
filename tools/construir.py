# -*- coding: utf-8 -*-
"""Compila UMVC2 para la consola: build\\umvc2.exe. No se ejecuta solo: lo llama compilar.ps1, con el entorno de Visual Studio.

  construir.py <raíz> [-j N]

UMVC2 solo se compila para 32 bits, porque el juego guarda direcciones en ranuras de 32 bits, y la consola solo acepta programas
de 64. Aquí:

  1. todo su C pasa por gcc -mx32 -mabi=sysv (instrucciones de 64 bits, punteros de 32) contra las cabeceras propias de
     x64/include, sin Windows ni Linux a la vista, y sale en COFF de x86-64;
  2. se une como en su CMakeLists.txt (gen_host.py, los dos bloques reubicables, objcopy) en un solo objeto;
  3. lo que ese objeto pide y no define (la biblioteca de C, los hilos, los archivos y SDL3) se renombra con el prefijo x32_, y
     lo pone la capa de 64 bits (x64/glue_*.c), compilada con clang contra las bibliotecas de la consola.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

VERSION = "0.3.3"               # la de UMVC2 que trae preparar.ps1
a = argparse.ArgumentParser()
a.add_argument("raiz", type=Path)
a.add_argument("-j", type=int, default=os.cpu_count())
OPCIONES = a.parse_args()
RAIZ = OPCIONES.raiz.resolve()
GAME = RAIZ / "src"             # la descompilación
PORT = GAME / "ports/port"
CAPA = PORT / "x64"             # la capa de 64 bits de este repositorio: la copia ahí preparar.ps1
SDL = RAIZ / "sdl3"
OUT = RAIZ / "build"
GEN = OUT / "gen"
BIN = RAIZ / "gcc/bin"
GCC, NM, OBJCOPY, OBJDUMP = (str(BIN / f"{n}.exe") for n in ("gcc", "nm", "objcopy", "objdump"))
GCC_INC = next((RAIZ / "gcc/lib/gcc/x86_64-w64-mingw32").glob("16.*")) / "include"
LLVM = RAIZ / "llvm/bin"
ENTORNO = dict(os.environ, PATH=str(BIN) + os.pathsep + os.environ.get("PATH", ""))

X32 = [
    # instrucciones de 64 bits y punteros de 32, con la convención de llamadas de System V (la única que GCC admite así) y sin
    # la zona roja, que Windows no respeta
    "-mx32", "-mabi=sysv", "-mno-red-zone",
    # ni Windows ni Linux: solo las cabeceras de x64/include
    "-nostdinc", "-isystem", str(CAPA / "include"), "-isystem", str(GCC_INC),
    "-U_WIN32", "-U__WIN32", "-U__WIN32__", "-UWIN32", "-U__WINNT", "-U__WINNT__", "-UWINNT", "-U__MINGW32__", "-U__MINGW64__",
    "-U_WIN64", "-U__MSVCRT__", "-DMVC2_X32=1",
    # sin las tablas .refptr: al unir dos objetos con el mismo nombre dentro, el enlazador se quedaba con una
    "-mcmodel=small", "-fno-pic",
    "-fno-stack-protector", "-fno-exceptions", "-fno-ident", "-mno-stack-arg-probe", "-ffp-contract=off",
    # un x86-64 con SSE3, y las copias de 16 bytes sin exigir que estén alineadas
    "-march=nocona", "-mtune=generic", "-Wa,-muse-unaligned-vector-move",
]
RAM = ["-DMVC2_RAM_BASE=0x0C000000", "-DMVC2_RAM_SIZE=0x02000000", "-DMVC2_DC_HOLD"]    # la de la consola, en su sitio
FLOAT = ["-mfpmath=sse", "-msse2"]
SIN_VECTOR = ["-fno-tree-vectorize"]        # el vectorizador de GCC 16.2 se cae con -mx32 -mabi=sysv
GAME_OPT = ["-std=gnu89", "-fwrapv", "-fno-strict-aliasing", "-fsigned-char", "-w", "-O1", "-fno-delete-null-pointer-checks",
            "-include", str(PORT / "include/port_prefix.h"), "-fno-toplevel-reorder", "-fno-zero-initialized-in-bss",
            "-malign-data=abi"] + FLOAT
PORT_OPT = ["-O2", *SIN_VECTOR, "-std=gnu17", "-fwrapv", "-fno-strict-aliasing", "-fsigned-char", "-Wall"] + FLOAT
FIGHTERS = ["kyosuke", "vega", "yun", "maki"]


def corre(argv):
    return subprocess.run([str(x) for x in argv], capture_output=True, text=True, encoding="utf-8", errors="replace", env=ENTORNO)


def exige(r, que):
    if r.returncode != 0:
        sys.exit(f"error: {que} ha fallado ({r.returncode}):\n{r.stdout[-3000:]}\n{r.stderr[-6000:]}")
    return r


def python(guion, *argumentos):
    return exige(corre([sys.executable, "-X", "utf8", guion, *argumentos]), Path(guion).name)


def escribe(ruta, texto):
    """Solo si cambia: lo que dependa de ese archivo no se vuelve a compilar."""
    ruta = Path(ruta)
    ruta.parent.mkdir(parents=True, exist_ok=True)
    if ruta.is_file() and ruta.read_bytes() == texto.encode("utf-8"):
        return
    parte = ruta.with_name(ruta.name + ".parte")
    parte.write_bytes(texto.encode("utf-8"))
    os.replace(parte, ruta)


# --- lo que se genera antes de compilar ------------------------------------------------------------------------------------

def genera():
    """Lo de su CMakeLists.txt, los sombreadores en DXIL y el asignador de memoria."""
    escribe(GEN / "fighter_catalog.inc", "".join(f"FIGHTER({k})\n" for k in FIGHTERS))
    python(PORT / "tools/ultimate.py", GEN / "ultimate.c", GAME / "docs/design/ultimate.glb")
    python(PORT / "tools/embed.py", PORT / "data/music_icons.png", GEN / "music_icons.inc")
    sombreadores()
    dlmalloc()


def sombreadores():
    """Los de la gráfica (rd_gpu*.hlsl) en DXIL, con el dxc del SDK de Windows: el controlador de la Xbox compila mal el de los
    píxeles si le llega en DXBC, que es como los trae UMVC2, y no se dibuja nada."""
    dxc = Path(os.environ["WindowsSdkVerBinPath"], "x64", "dxc.exe")
    if not dxc.is_file():
        sys.exit(f"error: falta {dxc}, que viene con el SDK de Windows")
    r = PORT / "render"
    lista = [("vs", "rd_gpu.hlsl", "vs_6_0", "vs_main", []), ("ps", "rd_gpu.hlsl", "ps_6_0", "ps_main", []),
             ("ps_exact", "rd_gpu.hlsl", "ps_6_0", "ps_main", ["-D", "EXACT_EDGES=1"]),
             ("full_vs", "rd_gpu_resolve.hlsl", "vs_6_0", "vs_full", []),
             ("resolve_ps", "rd_gpu_resolve.hlsl", "ps_6_0", "ps_resolve", []),
             ("most", "rd_gpu_count.hlsl", "cs_6_0", "cs_most", ["-D", "MOST=1"]),
             ("draws", "rd_gpu_count.hlsl", "cs_6_0", "cs_draws", ["-D", "DRAWS=1"])]

    def uno(t):
        n, f, perfil, entrada, mas = t
        o = GEN / f"{n}.dxil"
        exige(corre([dxc, "-nologo", "-T", perfil, "-E", entrada, "-O3", *mas, "-Fo", o, r / f]), f"dxc, con {n},")
        b = o.read_bytes()
        filas = "".join("    " + "".join(f"{x}," for x in b[i:i + 32]) + "\n" for i in range(0, len(b), 32))
        return f"static const unsigned char rd_gpu_{n}_dxil[] = {{\n{filas}}};\n"

    with ThreadPoolExecutor(OPCIONES.j) as ex:
        escribe(GEN / "rd_gpu_dxil.h", "/* rd_gpu*.hlsl en DXIL: lo escribe construir.py */\n" + "".join(ex.map(uno, lista)))


def dlmalloc():
    """El asignador de memoria de Doug Lea, de dominio público, sacado de la copia que trae SDL3. Sin su parte de Windows: de
    dónde sale la memoria lo dice glue_mem.c."""
    t = (SDL / "src/stdlib/SDL_malloc.c").read_text(encoding="utf-8")
    t = t[t.index("/*\n  This is a version (aka dlmalloc)"):t.index("#endif /* !HAVE_MALLOC */")]
    windows = "#ifndef WIN32\n#ifdef _WIN32\n"
    if t.count(windows) != 1:
        sys.exit("error: el dlmalloc de SDL3 no es el que se esperaba")
    escribe(GEN / "dlmalloc.inc", t.replace(windows, "#ifndef WIN32\n#if 0\n"))


# --- lo que se compila -----------------------------------------------------------------------------------------------------

class Unidad:
    def __init__(self, grupo, fuente, opciones, inc=(), defs=()):
        self.grupo, self.fuente = grupo, Path(fuente)
        self.opciones, self.inc, self.defs = list(opciones), list(inc), list(defs)
        nombre = re.sub(r"[^A-Za-z0-9_.]", "_", self.fuente.relative_to(RAIZ).as_posix())
        self.obj = OUT / "obj" / grupo / (nombre + ".o")


def fuentes_juego():
    """Las del programa de Dreamcast, en el orden de CMakeLists.txt, que decide la colocación de sus datos."""
    src = GAME / "src"
    fuera = {"shl23_00.c", "at02_scene.c", "pl_char.c"}
    cambia = {"set05_05.c": "set05_05_host.c", "sprite.c": "sprite_host.c", "disp.c": "disp_host.c"}
    solo_dc = [p for p in sorted((src / "dc").glob("*.c"), key=lambda p: p.as_posix()) if p.name != "strt2.c"]
    nombres_dc = {p.name for p in solo_dc}
    juego = [PORT / "game" / cambia[p.name] if p.name in cambia else p
             for p in sorted(src.glob("*.c"), key=lambda p: p.as_posix()) if p.name not in fuera]
    juego += [PORT / "game" / n for n in ("shl23_00_host.c", "at02_scene_host.c", "pl_char_host.c")]
    juego = [p for p in juego if not (p.parent == src and p.name in nombres_dc)] + solo_dc
    extra = [PORT / "game" / f"ultimate_{n}.c" for n in ("combat", "routes", "powers", "landing", "projectiles")]
    extra += [PORT / "game" / f"training_{n}.c" for n in ("damage", "inputs", "boxes", "replay", "tools")]
    # fmac.py saca una copia de algunos, con las multiplicaciones y el orden de los argumentos de la consola
    sitios = PORT / "data/fmac_dc.tsv"
    ediciones = [PORT / "data" / n for n in ("arg_order.tsv", "board_reads.tsv", "unset_locals.tsv")]
    modulos = {l.split("\t")[0] for t in [sitios, *ediciones] for l in t.read_text(encoding="utf-8").splitlines() if l}
    unidades, tareas = [], []
    for p in juego + extra:
        opc = list(GAME_OPT) + (["-std=gnu17"] if p in extra else [])
        defs = ["-DTARGET_DC", "-DBUILD_DATE=20000529"]
        inc = [GAME / "include", PORT / "include"]
        primero = [src] if p.name.endswith("_host.c") and p.parent == PORT / "game" else []
        if p == src / "main.c":
            defs.append("-Dmain=naomi_main")
        if p.name in ("dm0c_host.c", "dm0c_host_draw.c"):
            defs.append("-D__linux__=1")
        if p.name == "dm0c_host_draw.c":
            opc += ["-include", str(PORT / "sdl/win32/dm0c_host_draw.h")]
        fuente, modulo = p, re.sub(r"_host$", "", p.stem)
        if modulo in modulos:
            origen = p if modulo == p.stem else src / f"{modulo}.c"
            destino = GEN / "dc/fmac" / f"{modulo}.c"
            tareas.append((origen, destino))
            if modulo != p.stem:
                escribe(GEN / "dc/fmac" / p.name, p.read_text(encoding="utf-8"))
            fuente = GEN / "dc/fmac" / p.name
            primero = [p.parent, src]
        unidades.append(Unidad("dc_game", fuente, opc, primero + inc, defs))
    # solo las copias cuyo original, o cuyas tablas, hayan cambiado
    guion = PORT / "tools/fmac.py"
    tablas = max(p.stat().st_mtime for p in [sitios, *ediciones, guion, GAME / "symbols_dc.txt"])
    tareas = [(o, d) for o, d in tareas if not d.is_file() or d.stat().st_mtime < max(tablas, o.stat().st_mtime)]
    (GEN / "dc/fmac").mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(OPCIONES.j) as ex:
        list(ex.map(lambda t: python(guion, "rewrite", sitios, *t, f"--symbols={GAME / 'symbols_dc.txt'}", *ediciones), tareas))
    return unidades


def fuentes():
    P = PORT
    u = fuentes_juego()

    def pon(grupo, rutas, opciones, inc, defs=()):
        u.extend(Unidad(grupo, r, opciones, inc, defs) for r in rutas)

    pon("mvc2_lib", [GAME / "src/lib/libnaomi/nlmath.c", GAME / "src/lib/libnaomi/nlproj.c", P / "nl/nl_work.c", P / "nl/nl_matha.c"],
        GAME_OPT, [GAME / "src/lib/libnaomi", GAME / "include", P / "include"])
    for n in ["naomi/naomi_board.c", "sys/fmac_int.c", "naomi/nl_am.c", "nl/nl_xmtr.c", "nl/nl_tex.c", "nl/nl_lz.c", "nl/nl_sprite.c",
              "nl/nl_strip.c", "nl/nl_fog.c", "nl/nl_sys.c", "nl/nl_obj.c", "render/rd.c", "snd/arm7.c", "snd/aica.c",
              "snd/aica_dsp_jit.c", "snd/snd_drv.c", "snd/snd_nl.c", "render/rd_soft.c", "render/rd_gpu.c"]:
        inc = [P / "include", P / "sys", P / "render", P / "nl", P / "snd", SDL / "include"]
        inc = ([GAME / "include"] if n == "naomi/nl_am.c" else []) + inc + ([GEN] if n == "render/rd_gpu.c" else [])
        pon("mvc2_port", [P / n], PORT_OPT, inc, ["-DRD_SDL3"] + ["-DMVC2_LOCAL_COLORS"] * (n in ("nl/nl_tex.c", "nl/nl_obj.c")))
    pon("mvc2_menu_type", [P / "sdl/menu_type.c", P / "sdl/disc_type.c"], ["-O2", "-Wall", *SIN_VECTOR, *FLOAT],
        [P / "include", P / "render"])
    for n in ["dc/dc_board.c", "dc/dc_gd.c", "dc/dc_shinobi.c", "dc/dc_adx.c", "dc/dc_vmu.c", "game/port_session.c", "game/port_menu.c",
              "game/team_roster.c", "game/team_rules.c", "game/team_select.c", "game/team_match.c", "game/team_cpu.c",
              "game/fighter_cpu.c", "dc/dc_image.c"]:
        pon("mvc2_dc", [P / n], PORT_OPT, [P / "include", GAME / "include", P / "snd"], ["-D__linux__=1"] * (n == "dc/dc_adx.c"))
    pon("mvc2_sys", [CAPA / "coro_x32.c", CAPA / "fmt_x32.c", P / "naomi/naomi_state.c", P / "naomi/state_min.c", P / "naomi/state_undo.c",
                     P / "sys/state_watch.c"], ["-O2", "-std=gnu17", "-Wall", *SIN_VECTOR, *FLOAT],
        [P / "include", P / "sys", CAPA, SDL / "include"])
    pon("span", [P / "game/span_begin.c", P / "game/span_end.c"], ["-O2"], [P / "include"])
    chd = P / "ext/libchdr"
    pon("mvc2_chdr", sorted((chd / "src").glob("*.c")) +
        [chd / "deps/lzma-26.02/src/LzmaDec.c", chd / "deps/miniz-3.1.2/miniz.c", chd / "deps/zstd-1.5.7/zstddeclib.c"],
        ["-O2", "-w", *SIN_VECTOR, *FLOAT], [chd / "include", chd / "deps/lzma-26.02/include", chd / "deps/miniz-3.1.2",
                                             chd / "deps/zstd-1.5.7", chd / "src", chd / "deps"],
        ["-DMINIZ_NO_ARCHIVE_APIS", "-DMINIZ_NO_DEFLATE_APIS", "-DMINIZ_NO_STDIO", "-DMINIZ_NO_TIME", "-DWANT_RAW_DATA_SECTOR=0",
         "-DWANT_SUBCODE=0", "-DVERIFY_BLOCK_CRC=0", "-DLOWRAM_TARGET=0"])
    frente = [CAPA / "save_replace_x32.c", *(P / "sdl" / f"{n}.c" for n in (
        "main_sdl hunt start input_sdl menu_sdl options_host lobby_kit sdl_audio sdl_save menu_font diag update_check disc_hold "
        "setup_screen setup_view ultimate stage_mods stage_pack stage_audio stage_audio_vfs fighter_mods fighter_pack fighter_audio "
        "fighter_art team_hud team_cursor training_hud training_inputs_hud training_boxes_view color_store color_preview "
        "color_display color_editor color_ui color_portrait color_pick music_menu").split()), CAPA / "stage_music_x32.c",
        *(P / "sdl" / f"{k}.c" for k in FIGHTERS), *(P / "game" / f"{n}.c" for n in (
            "stage_wide stage_fill_desert stage_fill_factory stage_fill_carnival stage_fill_swamp stage_fill_cave stage_fill_river "
            "stage_fill_ship training_menu stage_fill_cvs2 stage_fill_fire stage_fill_cvs2training stage_fill_shanghai "
            "stage_fill_osaka stage_fill_kinderdijk stage_fill_barentsburg stage_fill_newyork stage_fill_osakastorm "
            "stage_fill_nairobi stage_fill_london fighter_roster").split()),
        *(P / n for n in ("dc/dc_vfs.c", "dc/dc_vfs_image.c", "dc/setup_discs.c", "sys/restart.c", "naomi/state_syms.c")),
        GEN / "ultimate.c", CAPA / "gl_none_x32.c"]
    for f in frente:
        inc = [P / "include", P / "render", P / "snd", GEN, P / "sdl", P / "dc", CAPA, SDL / "include", chd / "include"]
        inc = [GAME / "include"] * (f.name in ("color_store.c", "color_preview.c", "color_portrait.c")) + inc
        pon("frente", [f], ["-O2", "-std=gnu17", "-Wall", *SIN_VECTOR, *FLOAT], inc,
            ["-DMVC2_DC", f'-DUMVC2_VERSION="{VERSION}"', "-DMVC2_SDL3", "-DRD_SDL3"])
    for x in u:
        if x.fuente.name in ("libchdr_flac.c", "stage_music_x32.c"):       # el FLAC, con su caché de 64 bits: las instrucciones lo son
            x.defs.append("-D_LP64=1")
    return u


def fijos():
    """Las variables del juego que están en una dirección fija de la RAM de la consola: {nombre: dirección}. La lista sale de los
    objetos del juego, así que la primera vez, sin nada compilado, todavía no la hay (ver main)."""
    f = GEN / "dc/host_defsyms.rsp"
    return dict(re.findall(r"--defsym,(?:dc\.)?(\S+)=(0x[0-9a-fA-F]+)", f.read_text(encoding="utf-8"))) if f.is_file() else {}


def absolutas(u, argv, nombres):
    """El mismo archivo, pasando por ensamblador, con esas variables como dirección absoluta: GCC las pide relativas al programa, y
    una aplicación de la Tienda, también en la consola, se carga en otro sitio aunque se le pida que no."""
    s = Path(str(u.obj) + ".s")
    r = corre([s if x == str(u.obj) else "-S" if x == "-c" else x for x in argv if x not in ("-MMD", "-MF", str(u.obj) + ".d")])
    if r.returncode != 0:
        return r
    texto = s.read_text(encoding="utf-8", errors="surrogateescape")
    texto = re.sub(r"\b(%s)((?:[+-]\d+)*)\(%%rip\)" % "|".join(map(re.escape, nombres)), r"\1\2", texto)
    s.write_bytes(texto.encode("utf-8", "surrogateescape"))
    return corre([GCC, "-Wa,-muse-unaligned-vector-move", "-c", s, "-o", u.obj])


def al_dia(obj):
    d = Path(str(obj) + ".d")
    if not obj.is_file() or not d.is_file():
        return False
    t = obj.stat().st_mtime
    texto = d.read_text(encoding="utf-8", errors="replace").replace("\\\n", " ")
    for dep in re.split(r"(?<!\\)\s+", texto.split(": ", 1)[1].strip()):
        p = Path(dep.replace("\\ ", " "))
        if not p.is_file() or p.stat().st_mtime > t:
            return False
    return True


def compila(unidades, forzar=False):
    """Compila lo que haya cambiado, por las dependencias que escribe -MMD, y devuelve cuántas eran. Si alguna falla, se para."""
    nombres = sorted(fijos())
    usa_fijos = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, nombres)))
    pendientes = []
    for u in unidades:
        u.obj.parent.mkdir(parents=True, exist_ok=True)
        argv = [GCC, *X32, *RAM, *u.opciones, *u.defs]
        for i in [PORT / "sdl/win32", *u.inc]:          # delante de todas, como en CMakeLists.txt
            argv += ["-I", str(i)]
        argv += ["-MMD", "-MF", str(u.obj) + ".d", "-c", str(u.fuente), "-o", str(u.obj)]
        orden, texto = Path(str(u.obj) + ".orden"), "\n".join(argv)
        if forzar or not al_dia(u.obj) or not orden.is_file() or orden.read_text(encoding="utf-8") != texto:
            pendientes.append((u, argv, orden, texto))

    def una(t):
        u, argv, orden, texto = t
        r = corre(argv)
        if r.returncode == 0 and nombres and u.grupo.startswith("dc_") and usa_fijos.search(corre([NM, "-u", u.obj]).stdout):
            r = absolutas(u, argv, nombres)
        if r.returncode == 0:
            orden.write_text(texto, encoding="utf-8")
        else:
            orden.unlink(missing_ok=True)
        return u, r

    fallos = 0
    with ThreadPoolExecutor(OPCIONES.j) as ex:
        for u, r in ex.map(una, pendientes):
            if r.stderr.strip():
                print(f"### {u.fuente}\n{r.stderr}")
            fallos += r.returncode != 0
    if fallos:
        sys.exit(f"error: {fallos} archivos no se han podido compilar")
    return len(pendientes)


# --- un solo objeto con el juego y el port ---------------------------------------------------------------------------------

def rsp(ruta, objs):
    escribe(ruta, "".join('"%s"\n' % Path(o).as_posix() for o in objs))
    return "@" + str(ruta)


def datos_del_juego():
    """Lo que el port saca de los objetos del juego: host_data.c, host_stubs.c y las direcciones fijas."""
    python(PORT / "tools/gen_host.py", GAME, NM, GEN / "dc", *(OUT / "obj" / g for g in ("dc_game", "mvc2_port", "mvc2_lib", "mvc2_dc",
                                                                                          "mvc2_menu_type")),
           "--program=dc", "--prefix=dc", "--ram-base=0x0C000000")


def une(unidades):
    """El programa del juego y las capas de la placa, cada uno en un objeto entre sus marcas, y todo en uno."""
    por = {}
    for u in unidades:
        por.setdefault(u.grupo, []).append(u.obj)
    dc = GEN / "dc"
    datos_del_juego()
    extra = [Unidad("dc_gen", f, ["-w"], [PORT / "include"], ["-DPROGRAM=dc_program"])
             for f in (dc / "host_data.c", dc / "host_stubs.c", PORT / "game/program.c", PORT / "game/draw_wrap.c")]
    compila(extra, True)
    inicio, fin = por["span"]
    exige(corre([GCC, "-r", "-nostdlib", "-Wl,-d", "-Wl,--wrap=SysTrans,--wrap=SysTrans2,--wrap=SysTransSet",
                 rsp(dc / "objetos.rsp", [inicio, *por["dc_game"], *(u.obj for u in extra), fin]), "-o", dc / "all.o"]), "unir el juego")
    exporta = ["-G", "dc_program", "-G", "host_fighter_id"]
    for k in FIGHTERS:
        exporta += ["-G", f"{k}_tbl_set", "-G", f"{k}_cpu"]
    exige(corre([OBJCOPY, f"--redefine-syms={dc / 'host_rename.txt'}", *exporta, dc / "all.o", OUT / "dc.o"]), "objcopy, con el juego,")
    exige(corre([GCC, "-r", "-nostdlib", rsp(GEN / "placa.rsp", [inicio, *por["mvc2_port"], *por["mvc2_lib"], *por["mvc2_dc"], fin]),
                 "-o", GEN / "placa_all.o"]), "unir la placa")
    marcas = []
    for s in ("data_begin", "data_end", "bss_begin", "bss_end"):
        marcas += ["--redefine-sym", f"span_{s}=host_span_{s}"]
    exige(corre([OBJCOPY, *marcas, GEN / "placa_all.o", OUT / "placa.o"]), "objcopy, con la placa,")
    exige(corre([GCC, "-r", "-nostdlib", rsp(GEN / "todo.rsp", [OUT / "placa.o", *por["mvc2_sys"], OUT / "dc.o", *por["mvc2_menu_type"],
                                                                 *por["frente"], *por["mvc2_chdr"]]), "-o", GEN / "todo.o"]), "unirlo todo")


def sin_32s(objeto):
    """Las direcciones absolutas de 32 bits con signo (tipo 0x11, solo de GNU) pasan a ADDR32 (2), que lld conoce: por debajo de
    2 GB valen lo mismo."""
    b = bytearray(objeto.read_bytes())
    maquina, n_sec, _, _, _, opc, _ = struct.unpack_from("<HHIIIHH", b, 0)
    if maquina != 0x8664:
        sys.exit(f"error: {objeto} no es COFF de x86-64")
    for i in range(n_sec):
        s = 20 + opc + 40 * i
        donde, = struct.unpack_from("<I", b, s + 24)
        n, = struct.unpack_from("<H", b, s + 32)
        marcas, = struct.unpack_from("<I", b, s + 36)
        if marcas & 0x01000000 and n == 0xFFFF:         # más de 65.535: el número, en la primera
            n, = struct.unpack_from("<I", b, donde)
        for r in range(donde, donde + 10 * n, 10):
            if struct.unpack_from("<H", b, r + 8)[0] == 0x11:
                struct.pack_into("<H", b, r + 8, 2)
    objeto.write_bytes(b)


def objeto_del_juego():
    """El objeto x32 con lo que pide renombrado a x32_*, y sus direcciones fijas de la RAM de la consola."""
    r = exige(corre([NM, "-u", GEN / "todo.o"]), "nm")
    pide = sorted({n for l in r.stdout.splitlines() if l.strip() for n in l.split()[-1:] if not n.startswith("dc.")})
    escribe(OUT / "sin_definir.txt", "\n".join(pide) + "\n")
    escribe(GEN / "renombra.txt", "main port_main\n" + "".join(f"{s} x32_{s}\n" for s in pide))
    # y de lo suyo solo se ve la entrada: también define printf, snprintf… (fmt_x32.c), que la capa cogería por las de Windows
    exige(corre([OBJCOPY, f"--redefine-syms={GEN / 'renombra.txt'}", "-G", "port_main", GEN / "todo.o", OUT / "juego64.o"]), "objcopy")
    direcciones = {"dc." + n: v for n, v in fijos().items()}
    escribe(GEN / "fijos.s", "".join(f'\t.globl "{n}"\n\t.set "{n}", {v}\n' for n, v in direcciones.items()))
    sin_32s(OUT / "juego64.o")
    r = exige(corre([OBJDUMP, "-r", OUT / "juego64.o"]), "objdump")
    malas = [l for l in r.stdout.splitlines() if "REL32" in l and l.split()[-1].split("+")[0].split("-")[0] in direcciones]
    if malas:                                           # ninguna puede quedar relativa al programa (absolutas)
        sys.exit("error: direcciones fijas relativas al programa:\n" + "\n".join(malas[:20]))
    exige(corre([GCC, "-c", GEN / "fijos.s", "-o", OUT / "fijos.o"]), "las direcciones fijas")
    return len(pide)


# --- la capa de 64 bits y el programa --------------------------------------------------------------------------------------

def enlaza():
    print(python(Path(__file__).with_name("glue_sdl_gen.py"), SDL / "include", OUT / "sin_definir.txt", CAPA / "glue_sdl.c",
                 GEN / "glue_sdl_auto.inc").stdout.strip())
    clang = [LLVM / "clang.exe", "--target=x86_64-pc-windows-msvc", "-fms-compatibility-version=19.44", "-fms-runtime-lib=dll", "-O2",
             "-g", "-gcodeview", "-fno-strict-aliasing", "-Wall", "-Wno-unused-function", "-Wno-pragma-pack",
             "-DWINAPI_FAMILY=WINAPI_FAMILY_APP", "-D_WIN32_WINNT=0x0A00", "-DUNICODE", "-D_UNICODE", "-D_CRT_SECURE_NO_WARNINGS",
             "-D_CRT_NONSTDC_NO_WARNINGS", f'-DUMVC2_VERSION="{VERSION}"', "-I", CAPA, "-I", GEN, "-I", SDL / "include"]
    objs = []
    for n in ("glue_mem.c", "glue_crt.c", "glue_sdl.c", "uwp/glue_uwp.cpp"):
        como = ["--driver-mode=g++", "-std=gnu++17", "-fno-exceptions"] if n.endswith(".cpp") else ["-std=gnu17"]
        objs.append(OUT / (Path(n).stem + ".obj"))
        r = exige(corre([*clang, *como, "-c", CAPA / n, "-o", objs[-1]]), n)
        if r.stderr.strip():
            print(r.stderr)
    sdl = SDL / "VisualC-WinRT/x64/Release/SDL-UWP"
    r = exige(corre([
        LLVM / "ld.lld.exe", "-flavor", "link", "/nologo", "/machine:x64", "/subsystem:windows,10.0", "/appcontainer", "/nxcompat",
        # el código x32 lleva las direcciones del programa en 32 bits: su sitio es fijo y bajo. Y sin /largeaddressaware la consola
        # no lo arranca (0x8027025B)
        "/base:0x10000000", "/dynamicbase:no", "/highentropyva:no", "/largeaddressaware",
        "/nodefaultlib:libcmt", "/nodefaultlib:libcpmt", "/debug", f"/pdb:{OUT / 'umvc2.pdb'}", f"/map:{OUT / 'umvc2.map'}",
        OUT / "juego64.o", OUT / "fijos.o", *objs, sdl / "SDL3.lib", "WindowsApp.lib", "OneCore.lib", "msvcrt.lib", "msvcprt.lib",
        "vcruntime.lib", "ucrt.lib", f"/out:{OUT / 'umvc2.exe'}"]), "enlazar")
    if (r.stdout + r.stderr).strip():
        print(r.stdout + r.stderr)
    shutil.copy2(sdl / "SDL3.dll", OUT / "SDL3.dll")


def main():
    t0 = time.time()
    GEN.mkdir(parents=True, exist_ok=True)
    genera()
    unidades = fuentes()
    faltan = [str(u.fuente) for u in unidades if not u.fuente.is_file()]
    if faltan:
        sys.exit("error: no están:\n" + "\n".join(faltan))
    primera = not fijos()
    n = compila(unidades)
    if primera:                                         # ya se sabe cuáles son las fijas: el juego, otra vez con ellas
        datos_del_juego()
        n += compila([u for u in unidades if u.grupo.startswith("dc_")], True)
    print(f"{len(unidades)} archivos, {n} compilaciones, {time.time() - t0:.0f} s")
    une(unidades)
    print(f"unidos; piden {objeto_del_juego()} cosas al sistema, {time.time() - t0:.0f} s")
    enlaza()


main()
