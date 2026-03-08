# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "D:/ESPIDF/Espressif/frameworks/esp-idf-v5.3/components/bootloader/subproject"
  "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader"
  "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader-prefix"
  "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader-prefix/tmp"
  "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader-prefix/src/bootloader-stamp"
  "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader-prefix/src"
  "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/desktop/DisinfectionRobot/AI_Color_Detection/AI_Color_Detection/esp32Board_wifi/build/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
