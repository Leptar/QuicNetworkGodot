#!python
import os
import sys

env = SConscript("godot-cpp/SConstruct")

quic_sources = SConscript(
    "thirdparty/QuicNet/SConscript",
    variant_dir="build/thirdparty/QuicNet",
    duplicate=0,
    exports="env",
)

env.Append(CPPPATH=["src/"])
sources = Glob("src/*.cpp") + Glob("src/*/*.cpp") + quic_sources

# Compilation de la bibliothèque partagée (gère automatiquement l'extension .so ou .dll)
library = env.SharedLibrary(
    "demo/bin/libnetwork_RAN{}{}".format(env["suffix"], env["SHLIBSUFFIX"]),
    source=sources,
)
Default(library)
