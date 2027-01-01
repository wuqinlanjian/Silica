# Relocatable, link-only SDK. LeviLamina loads the separately installed mod.
if(NOT TARGET Silica::Silica)
    add_library(Silica::Silica SHARED IMPORTED)
    set_target_properties(Silica::Silica PROPERTIES
        IMPORTED_IMPLIB "${CMAKE_CURRENT_LIST_DIR}/lib/Silica.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_LIST_DIR}/include"
        INTERFACE_COMPILE_FEATURES cxx_std_20)
endif()
