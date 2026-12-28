add_library(RuiSkills STATIC Skills.h)
set_target_properties(RuiSkills PROPERTIES LINKER_LANGUAGE CXX)
RuiConfigureTarget(RuiSkills)
target_link_libraries(RuiSkills PUBLIC RuiCore)
