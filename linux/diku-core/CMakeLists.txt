add_library(diku-core
    src/fread.cpp
    src/world.cpp
    src/are_io.cpp
    src/diku_io.cpp
    src/convert.cpp
)

target_compile_features(diku-core PUBLIC cxx_std_17)

target_include_directories(diku-core PUBLIC include)
