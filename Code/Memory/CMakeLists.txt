add_library(RuiMemory STATIC Memory.h)
set_target_properties(RuiMemory PROPERTIES LINKER_LANGUAGE CXX)
RuiConfigureTarget(RuiMemory)
target_link_libraries(RuiMemory PUBLIC RuiCore)
