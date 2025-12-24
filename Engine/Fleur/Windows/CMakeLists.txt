# === Windows Dependencies ===

# === Source Files ===
SET(PROJECT_HEADERS
    EventQueueWin.h
    InputWin.h
    KeyCodesWin.h
    WindowWin.h
    FileSystemPathsWin.h
    TimeWin.h
)

SET(PROJECT_SOURCES
    EventQueueWin.cpp
    InputWin.cpp
    WindowWin.cpp
    EntryPointWindows.cpp
    TimeWin.cpp
)

# cmake-lint: disable=E1126

# === Create Library ===
ADD_LIBRARY(WindowsDep STATIC ${PROJECT_SOURCES} ${PROJECT_HEADERS})

# === WindowsDep Configuration ===
TARGET_COMPILE_FEATURES(WindowsDep PUBLIC cxx_std_20)

# === Link Libraries ===
TARGET_LINK_LIBRARIES(
  WindowsDep  
  PRIVATE FleurInterface TBB::tbb
)

# === Include Directories ===
TARGET_INCLUDE_DIRECTORIES(
  WindowsDep PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

# === Target Properties ===
SET_TARGET_PROPERTIES(WindowsDep PROPERTIES FOLDER "Platform/Windows")
