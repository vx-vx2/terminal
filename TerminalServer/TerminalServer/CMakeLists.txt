# CMakeList.txt: CMake-Projekt für "TerminalServer". Schließen Sie die Quelle ein, und definieren Sie
# projektspezifische Logik hier.
#

# Fügen Sie der ausführbaren Datei dieses Projekts eine Quelle hinzu.
add_executable (terminal_server_CL "main.cpp" "pch.h" "terminal.h" "terminal_flags.h" "cr3.h"  "pch.cpp" "cr3.cpp" "util.h" "util.cpp" "terminal_server.cpp")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET terminal_server_CL PROPERTY CXX_STANDARD 20)
endif()

# TODO: Fügen Sie bei Bedarf Tests hinzu, und installieren Sie Ziele.
