# groups.cmake

# group UserCode
add_library(Group_UserCode OBJECT
  "${SOLUTION_ROOT}/project/main.c"
)
target_include_directories(Group_UserCode PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project"
)
target_compile_definitions(Group_UserCode PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Group_UserCode PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# group bsp
add_library(Group_UserCode_bsp OBJECT
  "${SOLUTION_ROOT}/project/bsp/board.c"
)
target_include_directories(Group_UserCode_bsp PUBLIC
  $<TARGET_PROPERTY:Group_UserCode,INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/bsp"
)
target_compile_definitions(Group_UserCode_bsp PUBLIC
  $<TARGET_PROPERTY:Group_UserCode,INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Group_UserCode_bsp PUBLIC
  $<TARGET_PROPERTY:Group_UserCode,INTERFACE_COMPILE_OPTIONS>
)
