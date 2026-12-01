from cmakeless import Project

project = Project("mdcompiler", version="0.1.0", cpp_std=20, warnings="strict")
project.add_executable("mdcompiler", sources=["src/main.cpp"])
project.build()
