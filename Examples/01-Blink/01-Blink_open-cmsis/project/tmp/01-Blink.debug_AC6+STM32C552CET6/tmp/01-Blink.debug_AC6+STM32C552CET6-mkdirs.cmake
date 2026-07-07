# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6"
  "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/1"
  "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6"
  "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6/tmp"
  "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6/src/01-Blink.debug_AC6+STM32C552CET6-stamp"
  "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6/src"
  "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6/src/01-Blink.debug_AC6+STM32C552CET6-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6/src/01-Blink.debug_AC6+STM32C552CET6-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "H:/Work/00-Developing/WeAct-STM32C5xxCxTx_Coreboard/Examples/01-Blink/01-Blink_open-cmsis/project/tmp/01-Blink.debug_AC6+STM32C552CET6/src/01-Blink.debug_AC6+STM32C552CET6-stamp${cfgdir}") # cfgdir has leading slash
endif()
