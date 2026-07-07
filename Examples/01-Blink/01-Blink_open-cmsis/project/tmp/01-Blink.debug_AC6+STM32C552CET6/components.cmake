# components.cmake

# component STMicroelectronics::CMSIS:CORE@6.2.0
add_library(STMicroelectronics_CMSIS_CORE_6_2_0 INTERFACE)
target_include_directories(STMicroelectronics_CMSIS_CORE_6_2_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/arch/cmsis/CMSIS/Core/Include"
)
target_compile_definitions(STMicroelectronics_CMSIS_CORE_6_2_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 HAL:CORTEX@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_CORTEX_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal_cortex.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_CORTEX_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_CORTEX_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_CORTEX_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:Core@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_Core_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_Core_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_Core_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_Core_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:FLASH@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_FLASH_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal_flash.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_FLASH_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_FLASH_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_FLASH_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:FLASH_ITF@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_FLASH_ITF_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal_flash_itf.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_FLASH_ITF_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_FLASH_ITF_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_FLASH_ITF_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:GPIO@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_GPIO_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal_gpio.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_GPIO_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_GPIO_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_GPIO_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:ICACHE@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_ICACHE_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal_icache.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_ICACHE_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_ICACHE_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_ICACHE_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:PWR@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_PWR_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal_pwr.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_PWR_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_PWR_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_PWR_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:RCC@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_RCC_2_0_0 OBJECT
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal/stm32c5xx_hal_rcc.c"
)
target_include_directories(STMicroelectronics_Device_STM32_HAL_RCC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_RCC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32_HAL_RCC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32 HAL:timebases&SYSTICK@2.0.0
add_library(STMicroelectronics_Device_STM32_HAL_timebases_SYSTICK_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_HAL_timebases_SYSTICK_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/timebases"
)
target_compile_definitions(STMicroelectronics_Device_STM32_HAL_timebases_SYSTICK_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:BUS@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_BUS_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_BUS_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_BUS_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:Common@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_Common_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_Common_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_Common_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:EXTI@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_EXTI_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_EXTI_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_EXTI_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:FLASH@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_FLASH_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_FLASH_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_FLASH_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:GPIO@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_GPIO_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_GPIO_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_GPIO_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:ICACHE@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_ICACHE_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_ICACHE_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_ICACHE_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:PWR@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_PWR_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_PWR_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_PWR_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:RCC@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_RCC_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_RCC_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_RCC_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:SBS@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_SBS_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_SBS_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_SBS_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32 LL:UTILS@2.0.0
add_library(STMicroelectronics_Device_STM32_LL_UTILS_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32_LL_UTILS_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_drivers/ll"
)
target_compile_definitions(STMicroelectronics_Device_STM32_LL_UTILS_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Codegen:Generated Code@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Codegen_Generated_Code_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Codegen_Generated_Code_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Codegen_Generated_Code_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:CORE@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_CORE_2_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_CORE_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_CORE_2_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:CORTEX DEBUG@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_DEBUG_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/generated/hal/mx_cortex_debug.c"
)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_DEBUG_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_DEBUG_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_DEBUG_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:CORTEX MPU@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_MPU_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/generated/hal/mx_cortex_mpu.c"
)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_MPU_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_MPU_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_MPU_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:CORTEX NVIC@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_NVIC_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/generated/hal/mx_cortex_nvic.c"
)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_NVIC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_NVIC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32CubeMX2_Config_CORTEX_NVIC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:GPIO@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_GPIO_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/generated/hal/mx_gpio_default.c"
)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_GPIO_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_GPIO_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32CubeMX2_Config_GPIO_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:ICACHE@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_ICACHE_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/generated/hal/mx_icache.c"
)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_ICACHE_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_ICACHE_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32CubeMX2_Config_ICACHE_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:RCC@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_RCC_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/generated/hal/mx_rcc.c"
)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_RCC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_RCC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32CubeMX2_Config_RCC_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:STM32CubeMX2 Config:System@2.0.0
add_library(STMicroelectronics_Device_STM32CubeMX2_Config_System_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/generated/hal/mx_system.c"
)
target_include_directories(STMicroelectronics_Device_STM32CubeMX2_Config_System_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/project/generated/hal"
)
target_compile_definitions(STMicroelectronics_Device_STM32CubeMX2_Config_System_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_STM32CubeMX2_Config_System_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Device:Startup@2.0.0
add_library(STMicroelectronics_Device_Startup_2_0_0 OBJECT
  "${SOLUTION_ROOT}/project/user_modifiable/Device/STM32C552CET6/startup_stm32c552xx.c"
  "${SOLUTION_ROOT}/project/user_modifiable/Device/STM32C552CET6/system_stm32c5xx.c"
)
target_include_directories(STMicroelectronics_Device_Startup_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/stm32c5xx_dfp/Include"
)
target_compile_definitions(STMicroelectronics_Device_Startup_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(STMicroelectronics_Device_Startup_2_0_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)

# component STMicroelectronics::Utility:STM32CubeMX2 Config:syscalls@1.0.0
add_library(STMicroelectronics_Utility_STM32CubeMX2_Config_syscalls_1_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Utility_STM32CubeMX2_Config_syscalls_1_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(STMicroelectronics_Utility_STM32CubeMX2_Config_syscalls_1_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Utility:syscalls&Standalone syscalls@1.0.0
add_library(STMicroelectronics_Utility_syscalls_Standalone_syscalls_1_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Utility_syscalls_Standalone_syscalls_1_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(STMicroelectronics_Utility_syscalls_Standalone_syscalls_1_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)

# component STMicroelectronics::Utility:sysmem&Standalone sysmem@1.0.0
add_library(STMicroelectronics_Utility_sysmem_Standalone_sysmem_1_0_0 INTERFACE)
target_include_directories(STMicroelectronics_Utility_sysmem_Standalone_sysmem_1_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(STMicroelectronics_Utility_sysmem_Standalone_sysmem_1_0_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
