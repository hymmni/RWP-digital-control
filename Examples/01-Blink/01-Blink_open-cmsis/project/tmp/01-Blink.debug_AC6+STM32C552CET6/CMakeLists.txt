cmake_minimum_required(VERSION 3.27)

# Roots
include("../roots.cmake")

set(CONTEXT 01-Blink.debug_AC6+STM32C552CET6)
set(TARGET ${CONTEXT})
set(DNAME STM32C552CET6)
set(DPACK STMicroelectronics::stm32c5xx_dfp@2.0.0)
set(DPACK_DIR "${SOLUTION_ROOT}/stm32c5xx_dfp")
set(OUT_DIR "${SOLUTION_ROOT}/build/01-Blink.debug_AC6")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BIN_FILE "01-Blink.bin")
set(HEX_FILE "01-Blink.hex")
set(LD_SCRIPT "${SOLUTION_ROOT}/project/user_modifiable/Device/STM32C552CET6/stm32c55xxe_flash.sct")
set(LD_SCRIPT_PP ${LD_SCRIPT})

# Processor Options
set(CPU Cortex-M33)
set(FPU SP_FPU)
set(DSP DSP)
set(BYTE_ORDER Little-endian)

# Toolchain config map
set(COMPILER AC6)
include("toolchain.cmake")

# Setup project
project(${CONTEXT} LANGUAGES C)

# Enable color diagnostics
set(CMAKE_COLOR_DIAGNOSTICS ON)

# Compilation database
add_custom_target(database
  COMMAND ${CMAKE_COMMAND} -E make_directory "${OUT_DIR}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json" "${OUT_DIR}"
)
set(CMAKE_C_STANDARD_INCLUDE_DIRECTORIES ${CMAKE_C_IMPLICIT_INCLUDE_DIRECTORIES})

# Setup context
add_executable(${CONTEXT})
set_target_properties(${CONTEXT} PROPERTIES PREFIX "" SUFFIX ".axf" OUTPUT_NAME "01-Blink")
set_target_properties(${CONTEXT} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUT_DIR})
add_library(${CONTEXT}_GLOBAL INTERFACE)

# Includes
target_include_directories(${CONTEXT} PUBLIC
  "${SOLUTION_ROOT}/project/user_modifiable/_debug_AC6_STM32C552CET6"
  "${SOLUTION_ROOT}/project/generated/hal"
  "${SOLUTION_ROOT}/arch/cmsis/CMSIS/Core/Include"
  "${SOLUTION_ROOT}/stm32c5xx_dfp/Include"
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
  "${SOLUTION_ROOT}/stm32c5xx_drivers/timebases"
  "${SOLUTION_ROOT}/project"
  "${SOLUTION_ROOT}/project/bsp"
)

# Defines
target_compile_definitions(${CONTEXT} PUBLIC
  $<$<COMPILE_LANGUAGE:C,CXX>:
    STM32C552xx
    _RTE_
  >
)

# Compile options
target_compile_options(${CONTEXT} PUBLIC
  $<$<COMPILE_LANGUAGE:C>:
    "SHELL:${CC_CPU}"
    "SHELL:${CC_FLAGS}"
    "SHELL:${CC_SECURE}"
    "SHELL:${CC_BYTE_ORDER}"
    "SHELL:-g"
    "SHELL:-O0"
    "SHELL:-std=gnu11"
    "SHELL:-fno-exceptions"
    "SHELL:-fno-rtti"
    "SHELL:-funsigned-char"
    "SHELL:-Wmissing-prototypes"
  >
  $<$<COMPILE_LANGUAGE:C,CXX>:
    "SHELL:${_PI}\"${SOLUTION_ROOT}/project/user_modifiable/_debug_AC6_STM32C552CET6/Pre_Include_Global.h\""
  >
)

# Add groups and components
include("groups.cmake")
include("components.cmake")

target_link_libraries(${CONTEXT} PUBLIC
  Group_UserCode_bsp
  Group_UserCode
  STMicroelectronics_CMSIS_CORE_6_2_0
  STMicroelectronics_Device_STM32_HAL_CORTEX_2_0_0
  STMicroelectronics_Device_STM32_HAL_Core_2_0_0
  STMicroelectronics_Device_STM32_HAL_FLASH_2_0_0
  STMicroelectronics_Device_STM32_HAL_FLASH_ITF_2_0_0
  STMicroelectronics_Device_STM32_HAL_GPIO_2_0_0
  STMicroelectronics_Device_STM32_HAL_ICACHE_2_0_0
  STMicroelectronics_Device_STM32_HAL_PWR_2_0_0
  STMicroelectronics_Device_STM32_HAL_RCC_2_0_0
  STMicroelectronics_Device_STM32_HAL_timebases_SYSTICK_2_0_0
  STMicroelectronics_Device_STM32_LL_BUS_2_0_0
  STMicroelectronics_Device_STM32_LL_Common_2_0_0
  STMicroelectronics_Device_STM32_LL_EXTI_2_0_0
  STMicroelectronics_Device_STM32_LL_FLASH_2_0_0
  STMicroelectronics_Device_STM32_LL_GPIO_2_0_0
  STMicroelectronics_Device_STM32_LL_ICACHE_2_0_0
  STMicroelectronics_Device_STM32_LL_PWR_2_0_0
  STMicroelectronics_Device_STM32_LL_RCC_2_0_0
  STMicroelectronics_Device_STM32_LL_SBS_2_0_0
  STMicroelectronics_Device_STM32_LL_UTILS_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Codegen_Generated_Code_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_CORE_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_DEBUG_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_MPU_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_NVIC_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_GPIO_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_ICACHE_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_RCC_2_0_0
  STMicroelectronics_Device_STM32CubeMX2_Config_System_2_0_0
  STMicroelectronics_Device_Startup_2_0_0
  STMicroelectronics_Utility_STM32CubeMX2_Config_syscalls_1_0_0
  STMicroelectronics_Utility_syscalls_Standalone_syscalls_1_0_0
  STMicroelectronics_Utility_sysmem_Standalone_sysmem_1_0_0
)

# Linker options
target_link_options(${CONTEXT} PUBLIC
  "SHELL:${LD_CPU}"
  "SHELL:${_LS}\"${LD_SCRIPT_PP}\""
  "SHELL:${LD_SECURE}"
  "SHELL:--map"
  "SHELL:--library_type=microlib"
  "SHELL:--symbols"
  "SHELL:--show_full_path"
  "SHELL:--inline"
  "SHELL:--any_contingency"
)
set(LD_DEPS ${LD_SCRIPT})
set_target_properties(${CONTEXT} PROPERTIES LINK_DEPENDS "${LD_DEPS}")

# Bin Conversion
add_custom_command(TARGET ${CONTEXT} POST_BUILD COMMAND ${CMAKE_OBJCOPY} ${ELF2BIN})

# Hex Conversion
add_custom_command(TARGET ${CONTEXT} POST_BUILD COMMAND ${CMAKE_OBJCOPY} ${ELF2HEX})
