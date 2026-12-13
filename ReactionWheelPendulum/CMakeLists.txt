# 리액션 휠 진자 펌웨어 (STM32C552CET6, WeAct 코어보드)
#
#   cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake   (처음 한 번)
#   cmake --build build                  빌드
#   cmake --build build --target flash   빌드 + USB DFU 굽기 (BOOT0 누른 채 리셋 먼저)
#   cmake --build build --target sim     PC 시뮬레이션 실행
cmake_minimum_required(VERSION 3.20)
project(rwp C ASM)

# ST 드라이버/CMSIS 위치 (WeAct 예제에 들어 있는 것을 같이 씀)
set(STM32C5_SDK ${CMAKE_CURRENT_SOURCE_DIR}/../Examples/01-Blink/01-Blink_open-cmsis
    CACHE PATH "stm32c5xx_drivers, stm32c5xx_dfp, arch/cmsis 가 들어 있는 폴더")
set(HAL ${STM32C5_SDK}/stm32c5xx_drivers/hal)

add_executable(rwp
    App/main.c
    App/control.c
    App/hw.c
    App/usb_cdc.c
    # CubeMX2 가 생성한 시스템 초기화 (클럭 144 MHz 등)
    Core/mx_cortex_debug.c
    Core/mx_cortex_mpu.c
    Core/mx_cortex_nvic.c
    Core/mx_gpio_default.c
    Core/mx_icache.c
    Core/mx_rcc.c
    Core/mx_system.c
    Core/Device/startup_stm32c552xx.c
    Core/Device/system_stm32c5xx.c
    # HAL (시스템 초기화에 필요한 것만. 주변장치는 LL 로 직접 다룸)
    ${HAL}/stm32c5xx_hal.c
    ${HAL}/stm32c5xx_hal_cortex.c
    ${HAL}/stm32c5xx_hal_flash.c
    ${HAL}/stm32c5xx_hal_flash_itf.c
    ${HAL}/stm32c5xx_hal_gpio.c
    ${HAL}/stm32c5xx_hal_icache.c
    ${HAL}/stm32c5xx_hal_pwr.c
    ${HAL}/stm32c5xx_hal_rcc.c
    ${HAL}/stm32c5xx_hal_pcd.c
    ${HAL}/stm32c5xx_usb_drd_core.c
)

target_compile_definitions(rwp PRIVATE STM32C552xx _RTE_ USE_EXTERNAL_ENV)
target_compile_options(rwp PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11> -Wall -g3 -O2 -fsingle-precision-constant)
target_include_directories(rwp PRIVATE
    App
    Core
    Core/RTE
    ${STM32C5_SDK}/arch/cmsis/CMSIS/Core/Include
    ${STM32C5_SDK}/stm32c5xx_dfp/Include
    ${HAL}
    ${STM32C5_SDK}/stm32c5xx_drivers/ll
    ${STM32C5_SDK}/stm32c5xx_drivers/timebases
)

set(LINKER_SCRIPT ${STM32C5_SDK}/stm32c5xx_dfp/Source/Templates/gcc/linker/stm32c55xxe_flash.ld)
target_link_options(rwp PRIVATE -T${LINKER_SCRIPT} -Wl,-Map=rwp.map,--print-memory-usage)
target_link_libraries(rwp PRIVATE m)
set_target_properties(rwp PROPERTIES SUFFIX .elf LINK_DEPENDS ${LINKER_SCRIPT})

add_custom_command(TARGET rwp POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:rwp> rwp.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:rwp> rwp.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:rwp>)

add_custom_target(flash
    COMMAND dfu-util -a 0 -d 0483:df11 -s 0x08000000:leave -D rwp.bin || true
    DEPENDS rwp
    COMMENT "USB DFU 로 굽는 중 (BOOT0 누른 채 NRST 를 먼저 눌러 둘 것)")

# PC 시뮬레이션: 같은 control.c 를 PC 컴파일러(gcc)로 빌드해서 실행
add_custom_target(sim
    COMMAND gcc -O2 -Wall -I${CMAKE_CURRENT_SOURCE_DIR}/App -o sim_host
            ${CMAKE_CURRENT_SOURCE_DIR}/sim/sim.c ${CMAKE_CURRENT_SOURCE_DIR}/App/control.c -lm
    COMMAND ./sim_host
    COMMENT "PC 시뮬레이션 (sim/sim.c)")
