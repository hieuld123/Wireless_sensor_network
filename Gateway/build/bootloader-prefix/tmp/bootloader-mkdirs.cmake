# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "E:/esp/Espressif/frameworks/esp-idf-v4.4.6/components/bootloader/subproject"
  "E:/esp/gatt_client/build/bootloader"
  "E:/esp/gatt_client/build/bootloader-prefix"
  "E:/esp/gatt_client/build/bootloader-prefix/tmp"
  "E:/esp/gatt_client/build/bootloader-prefix/src/bootloader-stamp"
  "E:/esp/gatt_client/build/bootloader-prefix/src"
  "E:/esp/gatt_client/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "E:/esp/gatt_client/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
