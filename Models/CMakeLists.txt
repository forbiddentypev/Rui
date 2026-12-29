add_library(RuiModels STATIC Models.h)
set_target_properties(RuiModels PROPERTIES LINKER_LANGUAGE CXX)
RuiConfigureTarget(RuiModels)
target_link_libraries(RuiModels PUBLIC RuiCore)
