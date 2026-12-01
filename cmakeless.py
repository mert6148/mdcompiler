# cmakelessfile.py
from cmakeless import Project

project = Project("mygame", version="1.0.0", cpp_std=23, warnings="strict")

engine = project.add_library(
    "engine",
    sources=["src/engine/*.cpp"],  # globs expand in Python and are validated
    public_headers="include/",
    kind="static",  # "static" | "shared" | "header_only"
)

app = project.add_executable("mygame", sources=["src/main.cpp"])
app.link(engine)  # visibility inferred; no PUBLIC/PRIVATE guessing

project.build()