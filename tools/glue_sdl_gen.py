# -*- coding: utf-8 -*-
"""Escribe las envolturas x32_ de las funciones de SDL3 que no llevan punteros dentro de sus estructuras.

Uso:  glue_sdl_gen.py <carpeta include de SDL3> <sin_definir.txt> <glue_sdl.c> <salida.inc>

De cada SDL_* que pide el objeto x32 y que glue_sdl.c no define a mano se saca el prototipo de las cabeceras de SDL. Los
parámetros que son punteros llegan como números de 32 bits; lo que se devuelve pasa por LOW() (o por zone_string(), si es
un texto, porque muchos son constantes de la DLL). Si alguna función lleva un tipo que no es seguro pasar tal cual, se
para: hay que escribirla a mano.
"""
import re
import sys
from pathlib import Path

# estructuras que llevan punteros dentro (o que los cuentan): pasarlas tal cual estaría mal
CON_PUNTEROS = {
    "SDL_GPUShaderCreateInfo", "SDL_GPUGraphicsPipelineCreateInfo", "SDL_GPUComputePipelineCreateInfo",
    "SDL_GPUBufferBinding", "SDL_GPUTextureSamplerBinding", "SDL_GPUStorageBufferReadWriteBinding",
    "SDL_GPUStorageTextureReadWriteBinding", "SDL_GPUColorTargetInfo", "SDL_GPUDepthStencilTargetInfo",
    "SDL_GPUTransferBufferLocation", "SDL_GPUTextureTransferInfo", "SDL_GPUBufferRegion", "SDL_GPUTextureRegion",
    "SDL_GPUTextureLocation", "SDL_GPUBlitInfo", "SDL_GPUBlitRegion", "SDL_GPUBufferLocation", "SDL_VirtualJoystickDesc",
    "SDL_DialogFileFilter", "SDL_MessageBoxData", "SDL_MessageBoxButtonData", "SDL_IOStreamInterface",
    "SDL_StorageInterface", "SDL_Vertex", "SDL_GPURenderStateCreateInfo",
}
# iguales en los dos lados: solo números, o lo que SDL reserva y el lado x32 no mira por dentro
OPACOS = {
    "SDL_Window", "SDL_Renderer", "SDL_Texture", "SDL_Gamepad", "SDL_Joystick", "SDL_GPUDevice", "SDL_GPUCommandBuffer",
    "SDL_GPUCopyPass", "SDL_GPURenderPass", "SDL_GPUComputePass", "SDL_GPUFence", "SDL_GPUBuffer", "SDL_GPUTexture",
    "SDL_GPUSampler", "SDL_GPUShader", "SDL_GPUGraphicsPipeline", "SDL_GPUComputePipeline", "SDL_GPUTransferBuffer",
    "SDL_Mutex", "SDL_Condition", "SDL_Semaphore", "SDL_Thread", "SDL_IOStream", "SDL_AudioStream", "SDL_Surface",
    "SDL_Rect", "SDL_FRect", "SDL_AudioSpec", "SDL_PathInfo", "SDL_Event", "SDL_GPUTextureCreateInfo",
    "SDL_GPUBufferCreateInfo", "SDL_GPUSamplerCreateInfo", "SDL_FColor", "SDL_RendererLogicalPresentation",
    "SDL_DisplayMode", "SDL_AudioDeviceID", "SDL_JoystickID", "SDL_DisplayID", "SDL_BlendMode", "SDL_ScaleMode",
    "SDL_Color", "SDL_Palette", "SDL_GPUViewport",
}
SIMPLES = {"void", "char", "int", "float", "double", "bool", "Uint8", "Uint16", "Uint32", "Uint64", "Sint16", "Sint32",
           "Sint64", "size_t", "unsigned"}


def prototipos(inc):
    p = {}
    for h in sorted(Path(inc, "SDL3").glob("*.h")):
        t = h.read_text(encoding="utf-8", errors="replace")
        t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
        t = re.sub(r"//[^\n]*", " ", t)
        for m in re.finditer(r"extern\s+SDL_DECLSPEC\s+([^;{}#]*?)SDLCALL\s+(SDL_\w+)\s*\(([^;{}]*?)\)([^;{}()]*(?:\([^;{}]*\))?[^;{}]*);",
                             t, flags=re.S):
            p[m[2]] = (" ".join(m[1].split()), " ".join(m[3].split()))
    return p


def quita_macros(s):
    s = re.sub(r"SDL_(OUT|IN|INOUT)_(BYTECAP|Z_CAP|Z_BYTECAP)\s*\([^)]*\)", " ", s)
    s = re.sub(r"\bSDL_(MALLOC|PRINTF_FORMAT_STRING|SCANF_FORMAT_STRING|RESTRICT|ANALYZER_NORETURN|NORETURN)\b", " ", s)
    s = re.sub(r"SDL_ALLOC_SIZE2?\s*\([^)]*\)", " ", s)
    return " ".join(s.split())


def una(nombre, vuelta, params):
    vuelta, params = quita_macros(vuelta), quita_macros(params)
    entra, pasa = [], []
    if params not in ("", "void"):
        for i, q in enumerate(params.split(",")):
            q = q.strip()
            m = re.match(r"^(.*?)(\w+)?(\[\d*\])?$", q)
            tipo, arr = m[1].strip(), m[3]
            tipo = tipo + " *" if arr else tipo
            base = re.sub(r"\b(const|struct|enum)\b|\*", " ", tipo).split()
            if not base:
                raise SystemExit(f"{nombre}: no entiendo el parámetro «{q}»")
            if "*" in tipo:
                if base[0] in CON_PUNTEROS or tipo.count("*") > 1 and base[0] not in ("char",):
                    raise SystemExit(f"{nombre}: lleva {tipo}; hay que escribirla a mano en glue_sdl.c")
                if base[0] not in OPACOS | SIMPLES:
                    raise SystemExit(f"{nombre}: tipo sin revisar: {tipo}")
                entra.append(f"P32 a{i}")
                pasa.append(f"AT({tipo}, a{i})")
            else:
                if re.search(r"Callback|Function|Pointer|Filter$|Cleanup", base[-1]):
                    raise SystemExit(f"{nombre}: lleva una función ({tipo}); hay que escribirla a mano en glue_sdl.c")
                entra.append(f"{tipo} a{i}")
                pasa.append(f"a{i}")
    llama = f"{nombre}({', '.join(pasa)})"
    firma = f"x32_{nombre}({', '.join(entra) or 'void'})"
    if vuelta == "void":
        return f"SYSV void {firma} {{ {llama}; }}\n"
    if "*" in vuelta:
        base = re.sub(r"\b(const|struct)\b|\*", " ", vuelta).split()[0]
        if vuelta.count("*") > 1 or base not in OPACOS | SIMPLES:
            raise SystemExit(f"{nombre}: devuelve {vuelta}; hay que escribirla a mano en glue_sdl.c")
        if base == "SDL_Surface":
            return f"SYSV P32 {firma} {{ return surface_out({llama}); }}\n"
        if base == "char":
            return f"SYSV P32 {firma} {{ return zone_string({llama}); }}\n"
        return f"SYSV P32 {firma} {{ return LOW({llama}); }}\n"
    return f"SYSV {vuelta} {firma} {{ return {llama}; }}\n"


def main(inc, lista, a_mano, salida):
    protos = prototipos(inc)
    hechas = set(re.findall(r"\bx32_(SDL_\w+)\s*\(", Path(a_mano).read_text(encoding="utf-8")))
    hechas |= {"SDL_malloc", "SDL_free"}                    # glue_mem.c
    out, faltan = [], []
    for n in Path(lista).read_text(encoding="utf-8").split():
        if not n.startswith("SDL_") or n in hechas:
            continue
        if n not in protos:
            faltan.append(n)
            continue
        out.append(una(n, *protos[n]))
    if faltan:
        raise SystemExit("sin prototipo en las cabeceras: " + " ".join(faltan))
    t = "/* escrito por glue_sdl_gen.py: no se edita */\n" + "".join(out)
    s = Path(salida)
    if not s.is_file() or s.read_text(encoding="utf-8") != t:
        s.write_text(t, encoding="utf-8", newline="\n")
    print(f"{len(out)} envolturas de SDL escritas, {len(hechas)} a mano")


if __name__ == "__main__":
    main(*sys.argv[1:])
