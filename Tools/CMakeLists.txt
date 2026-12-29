add_library(RuiTools STATIC Tools.h)
set_target_properties(RuiTools PROPERTIES LINKER_LANGUAGE CXX)
RuiConfigureTarget(RuiTools)
target_link_libraries(RuiTools PUBLIC RuiCore RuiPermissions)
